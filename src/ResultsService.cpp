#include "ResultsService.h"

#include "Errors.h"
#include "VoteStatus.h"

ResultsService::ResultsService(ICandidateRepository& candidates,
                               IVoteRepository& votes,
                               std::unique_ptr<ShareStrategy> strategy)
    : candidates_(candidates), votes_(votes), strategy_(std::move(strategy))
{
    if (!strategy_) throw ValidationError("Strategy must not be null");
}

void ResultsService::setStrategy(std::unique_ptr<ShareStrategy> strategy)
{
    if (!strategy) throw ValidationError("Strategy must not be null");
    strategy_ = std::move(strategy);
}

std::string ResultsService::strategyName() const
{
    return strategy_->name();
}

double ResultsService::candidateShare(int candidateId) const
{
    if (!candidates_.findById(candidateId))
        throw NotFoundError("Candidate #" + std::to_string(candidateId) + " not found");

    const std::string counted(VoteStatus::Counted);
    ShareInput input;
    input.candidateVotes = votes_.sumVotesByCandidateAndStatus(candidateId, counted);
    input.totalVotes = votes_.sumVotesByStatus(counted);
    return strategy_->calculate(input);
}

std::vector<CandidateShare> ResultsService::allShares() const
{
    const std::string counted(VoteStatus::Counted);
    const long long total = votes_.sumVotesByStatus(counted);

    std::vector<CandidateShare> result;
    for (const auto& candidate : candidates_.findAll())
    {
        CandidateShare row;
        row.candidateId = candidate.id;
        row.name = candidate.name;
        row.countedVotes = votes_.sumVotesByCandidateAndStatus(candidate.id, counted);
        row.share = strategy_->calculate(ShareInput{row.countedVotes, total});
        result.push_back(std::move(row));
    }
    return result;
}
