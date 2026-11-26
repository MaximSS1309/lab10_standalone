#pragma once

#include <optional>
#include <vector>

#include "Candidate.h"

class ICandidateRepository
{
public:
    virtual ~ICandidateRepository() = default;

    virtual int add(const Candidate& candidate) = 0;
    virtual std::optional<Candidate> findById(int id) const = 0;
    virtual std::vector<Candidate> findAll() const = 0;
    // true — запис існував і змінений; false — запису немає.
    virtual bool update(const Candidate& candidate) = 0;
    // true — запис видалено; false — запису немає.
    virtual bool remove(int id) = 0;
};
