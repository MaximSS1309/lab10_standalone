#pragma once

#include <vector>

#include "VoteStatusHistory.h"

class IVoteHistoryRepository
{
public:
    virtual ~IVoteHistoryRepository() = default;

    virtual int add(const VoteStatusHistory& entry) = 0;
    // Історія переходів запису у хронологічному порядку.
    virtual std::vector<VoteStatusHistory> findByVoteId(int voteId) const = 0;
};
