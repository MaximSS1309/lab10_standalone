#pragma once

#include <vector>

#include "JournalEntry.h"

class IJournalRepository
{
public:
    virtual ~IJournalRepository() = default;

    virtual int add(const JournalEntry& entry) = 0;
    virtual std::vector<JournalEntry> findAll() const = 0;
};
