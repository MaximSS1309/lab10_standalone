#pragma once

#include <memory>
#include <string>
#include <vector>

#include "ICandidateRepository.h"
#include "IVoteRepository.h"
#include "ShareStrategy.h"

struct CandidateShare
{
    int candidateId = 0;
    std::string name;
    long long countedVotes = 0;
    double share = 0.0;    // частка [0; 1]
};

// Context патерну Strategy. Дані беруться через Repository, стратегія лише
// виконує обчислення. До результатів входять тільки записи у стані Counted.
class ResultsService
{
public:
    ResultsService(ICandidateRepository& candidates,
                   IVoteRepository& votes,
                   std::unique_ptr<ShareStrategy> strategy);

    void setStrategy(std::unique_ptr<ShareStrategy> strategy);
    std::string strategyName() const;

    double candidateShare(int candidateId) const;
    std::vector<CandidateShare> allShares() const;

private:
    ICandidateRepository& candidates_;
    IVoteRepository& votes_;
    std::unique_ptr<ShareStrategy> strategy_;
};
