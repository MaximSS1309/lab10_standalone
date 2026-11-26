#include "SQLiteRepositories.h"

#include <cmath>

// ---------------- SQLiteVoteRepository ----------------

SQLiteVoteRepository::SQLiteVoteRepository(Database& database)
    : storage_(database.storage())
{
}

int SQLiteVoteRepository::add(const Vote& vote)
{
    return storage_.insert(vote);
}

std::optional<Vote> SQLiteVoteRepository::findById(int id) const
{
    return storage_.get_optional<Vote>(id);
}

std::vector<Vote> SQLiteVoteRepository::findByStatus(const std::string& status) const
{
    using namespace sqlite_orm;
    return storage_.get_all<Vote>(where(c(&Vote::status) == status),
                                  order_by(&Vote::id));
}

bool SQLiteVoteRepository::updateStatus(int id, const std::string& status)
{
    auto vote = storage_.get_optional<Vote>(id);
    if (!vote) return false;
    vote->status = status;
    storage_.update(*vote);
    return true;
}

long long SQLiteVoteRepository::sumVotesByStatus(const std::string& status) const
{
    using namespace sqlite_orm;
    return std::llround(storage_.total(&Vote::votesCount,
                                       where(c(&Vote::status) == status)));
}

long long SQLiteVoteRepository::sumVotesByCandidateAndStatus(
    int candidateId, const std::string& status) const
{
    using namespace sqlite_orm;
    return std::llround(storage_.total(
        &Vote::votesCount,
        where(c(&Vote::status) == status && c(&Vote::candidateId) == candidateId)));
}

// ---------------- SQLiteVoteHistoryRepository ----------------

SQLiteVoteHistoryRepository::SQLiteVoteHistoryRepository(Database& database)
    : storage_(database.storage())
{
}

int SQLiteVoteHistoryRepository::add(const VoteStatusHistory& entry)
{
    return storage_.insert(entry);
}

std::vector<VoteStatusHistory> SQLiteVoteHistoryRepository::findByVoteId(int voteId) const
{
    using namespace sqlite_orm;
    return storage_.get_all<VoteStatusHistory>(
        where(c(&VoteStatusHistory::voteId) == voteId),
        order_by(&VoteStatusHistory::id));
}

// ---------------- SQLiteJournalRepository ----------------

SQLiteJournalRepository::SQLiteJournalRepository(Database& database)
    : storage_(database.storage())
{
}

int SQLiteJournalRepository::add(const JournalEntry& entry)
{
    return storage_.insert(entry);
}

std::vector<JournalEntry> SQLiteJournalRepository::findAll() const
{
    using namespace sqlite_orm;
    return storage_.get_all<JournalEntry>(order_by(&JournalEntry::id));
}

// ---------------- SQLiteTransactionRunner ----------------

SQLiteTransactionRunner::SQLiteTransactionRunner(Database& database)
    : storage_(database.storage())
{
}

void SQLiteTransactionRunner::run(const std::function<void()>& work)
{
    // true -> COMMIT; виняток всередині -> ROLLBACK і повторне кидання.
    storage_.transaction([&]
    {
        work();
        return true;
    });
}
