#pragma once

#include <functional>
#include <string>

#include "ICandidateRepository.h"
#include "ITransactionRunner.h"
#include "IVoteHistoryRepository.h"
#include "IVoteRepository.h"
#include "VoteState.h"
#include "VotingEvents.h"

// Бізнес-логіка життєвого циклу запису Vote.
// Поєднує State (правила переходів), Repository (збереження), транзакцію
// (атомарність «зміна стану + запис історії») та Observer (сповіщення
// ПІСЛЯ успішного COMMIT).
class VoteWorkflowService
{
public:
    VoteWorkflowService(ICandidateRepository& candidates,
                        IVoteRepository& votes,
                        IVoteHistoryRepository& history,
                        ITransactionRunner& transactions,
                        VotingEventPublisher& publisher);

    // Реєструє запис у стані Registered. Повертає id.
    int registerVote(Vote vote);

    void verifyVote(int voteId, const std::string& reason = {});
    void countVote(int voteId, const std::string& reason = {});
    void rejectVote(int voteId, const std::string& reason = {});

private:
    void applyTransition(int voteId,
                         const std::function<void(VoteContext&)>& operation,
                         const std::string& reason);

    ICandidateRepository& candidates_;
    IVoteRepository& votes_;
    IVoteHistoryRepository& history_;
    ITransactionRunner& transactions_;
    VotingEventPublisher& publisher_;
};
