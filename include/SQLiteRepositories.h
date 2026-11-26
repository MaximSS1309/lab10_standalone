#pragma once

#include "Database.h"
#include "IJournalRepository.h"
#include "ITransactionRunner.h"
#include "IVoteHistoryRepository.h"
#include "IVoteRepository.h"

class SQLiteVoteRepository : public IVoteRepository
{
public:
    explicit SQLiteVoteRepository(Database& database);

    int add(const Vote& vote) override;
    std::optional<Vote> findById(int id) const override;
    std::vector<Vote> findByStatus(const std::string& status) const override;
    bool updateStatus(int id, const std::string& status) override;
    long long sumVotesByStatus(const std::string& status) const override;
    long long sumVotesByCandidateAndStatus(int candidateId,
                                           const std::string& status) const override;

private:
    Storage& storage_;
};

class SQLiteVoteHistoryRepository : public IVoteHistoryRepository
{
public:
    explicit SQLiteVoteHistoryRepository(Database& database);

    int add(const VoteStatusHistory& entry) override;
    std::vector<VoteStatusHistory> findByVoteId(int voteId) const override;

private:
    Storage& storage_;
};

class SQLiteJournalRepository : public IJournalRepository
{
public:
    explicit SQLiteJournalRepository(Database& database);

    int add(const JournalEntry& entry) override;
    std::vector<JournalEntry> findAll() const override;

private:
    Storage& storage_;
};

// Транзакції SQLite через storage.transaction() (COMMIT / ROLLBACK).
class SQLiteTransactionRunner : public ITransactionRunner
{
public:
    explicit SQLiteTransactionRunner(Database& database);

    void run(const std::function<void()>& work) override;

private:
    Storage& storage_;
};
