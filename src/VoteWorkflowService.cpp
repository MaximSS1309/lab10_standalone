#include "VoteWorkflowService.h"

#include <optional>

#include "Errors.h"
#include "TimeUtil.h"
#include "VoteStatus.h"

VoteWorkflowService::VoteWorkflowService(ICandidateRepository& candidates,
                                         IVoteRepository& votes,
                                         IVoteHistoryRepository& history,
                                         ITransactionRunner& transactions,
                                         VotingEventPublisher& publisher)
    : candidates_(candidates), votes_(votes), history_(history),
      transactions_(transactions), publisher_(publisher)
{
}

int VoteWorkflowService::registerVote(Vote vote)
{
    if (vote.votesCount <= 0)
        throw ValidationError("votesCount must be positive");

    const auto candidate = candidates_.findById(vote.candidateId);
    if (!candidate)
        throw NotFoundError("Candidate #" + std::to_string(vote.candidateId) + " not found");
    if (candidate->status == "withdrawn")
        throw ValidationError("Candidate #" + std::to_string(vote.candidateId) +
                              " has withdrawn");

    vote.id = 0;
    vote.status = std::string(VoteStatus::Registered);
    const std::string now = nowIso();

    int id = 0;
    transactions_.run([&]
    {
        id = votes_.add(vote);
        VoteStatusHistory entry;
        entry.voteId = id;
        entry.fromStatus = "";
        entry.toStatus = vote.status;
        entry.changedAt = now;
        entry.reason = "Vote registered";
        history_.add(entry);
    });

    VotingEvent event;
    event.type = VotingEventType::VoteRegistered;
    event.voteId = id;
    event.candidateId = vote.candidateId;
    event.votesCount = vote.votesCount;
    event.newStatus = vote.status;
    event.occurredAt = now;
    publisher_.publish(event);   // лише після успішного COMMIT
    return id;
}

void VoteWorkflowService::verifyVote(int voteId, const std::string& reason)
{
    applyTransition(voteId, [](VoteContext& ctx) { ctx.verify(); },
                    reason.empty() ? "Vote verified" : reason);
}

void VoteWorkflowService::countVote(int voteId, const std::string& reason)
{
    applyTransition(voteId, [](VoteContext& ctx) { ctx.count(); },
                    reason.empty() ? "Vote counted" : reason);
}

void VoteWorkflowService::rejectVote(int voteId, const std::string& reason)
{
    applyTransition(voteId, [](VoteContext& ctx) { ctx.reject(); },
                    reason.empty() ? "Vote rejected" : reason);
}

void VoteWorkflowService::applyTransition(
    int voteId,
    const std::function<void(VoteContext&)>& operation,
    const std::string& reason)
{
    std::optional<VotingEvent> event;
    const std::string now = nowIso();

    // Зміна стану і запис в історію — одна транзакція. Будь-який виняток
    // (недопустимий перехід, помилка БД) скасовує обидві операції.
    transactions_.run([&]
    {
        const auto stored = votes_.findById(voteId);
        if (!stored)
            throw NotFoundError("Vote #" + std::to_string(voteId) + " not found");

        VoteContext context(*stored);
        const std::string from = stored->status;
        operation(context);                         // State: перевірка переходу
        const std::string to(context.stateName());

        if (!votes_.updateStatus(voteId, to))
            throw NotFoundError("Vote #" + std::to_string(voteId) + " not found");

        VoteStatusHistory entry;
        entry.voteId = voteId;
        entry.fromStatus = from;
        entry.toStatus = to;
        entry.changedAt = now;
        entry.reason = reason;
        history_.add(entry);

        if (from == VoteStatus::Registered &&
            (to == VoteStatus::Verified || to == VoteStatus::Rejected))
        {
            VotingEvent e;
            e.type = VotingEventType::VerificationCompleted;
            e.voteId = voteId;
            e.candidateId = stored->candidateId;
            e.votesCount = stored->votesCount;
            e.oldStatus = from;
            e.newStatus = to;
            e.occurredAt = now;
            event = std::move(e);
        }
    });

    if (event) publisher_.publish(*event);   // після COMMIT
}
