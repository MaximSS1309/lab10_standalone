#pragma once

#include "Database.h"
#include "ICandidateRepository.h"

class SQLiteCandidateRepository : public ICandidateRepository
{
public:
    explicit SQLiteCandidateRepository(Database& database);

    int add(const Candidate& candidate) override;
    std::optional<Candidate> findById(int id) const override;
    std::vector<Candidate> findAll() const override;
    bool update(const Candidate& candidate) override;
    bool remove(int id) override;

private:
    Storage& storage_;
};
