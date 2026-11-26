#pragma once

#include <stdexcept>
#include <string>
#include <sqlite_orm/sqlite_orm.h>

#include "Candidate.h"
#include "JournalEntry.h"
#include "Vote.h"
#include "VoteStatusHistory.h"

// ORM-відображення сутностей на таблиці SQLite.
// ЛР10: додано стовпець Vote.status та таблиці VoteStatusHistory, VotingJournal.
inline auto createStorage(const std::string& filename)
{
    using namespace sqlite_orm;
    return make_storage(
        filename,
        make_table(
            "Candidate",
            make_column("id", &Candidate::id, primary_key().autoincrement()),
            make_column("name", &Candidate::name, not_null()),
            make_column("party", &Candidate::party, not_null()),
            make_column("region", &Candidate::region, not_null()),
            make_column("status", &Candidate::status, not_null())
        ),
        make_table(
            "Vote",
            make_column("id", &Vote::id, primary_key().autoincrement()),
            make_column("candidateId", &Vote::candidateId, not_null()),
            make_column("precinct", &Vote::precinct, not_null()),
            make_column("castDate", &Vote::castDate, not_null()),
            make_column("channel", &Vote::channel, not_null()),
            make_column("votesCount", &Vote::votesCount, not_null()),
            // DEFAULT дозволяє sync_schema() додати стовпець до вже існуючої БД
            make_column("status", &Vote::status, not_null(), default_value("registered")),
            foreign_key(&Vote::candidateId).references(&Candidate::id)
        ),
        make_table(
            "VoteStatusHistory",
            make_column("id", &VoteStatusHistory::id, primary_key().autoincrement()),
            make_column("voteId", &VoteStatusHistory::voteId, not_null()),
            make_column("fromStatus", &VoteStatusHistory::fromStatus, not_null()),
            make_column("toStatus", &VoteStatusHistory::toStatus, not_null()),
            make_column("changedAt", &VoteStatusHistory::changedAt, not_null()),
            make_column("reason", &VoteStatusHistory::reason, not_null()),
            foreign_key(&VoteStatusHistory::voteId).references(&Vote::id)
        ),
        make_table(
            "VotingJournal",
            make_column("id", &JournalEntry::id, primary_key().autoincrement()),
            make_column("eventType", &JournalEntry::eventType, not_null()),
            make_column("voteId", &JournalEntry::voteId, not_null()),
            make_column("candidateId", &JournalEntry::candidateId, not_null()),
            make_column("message", &JournalEntry::message, not_null()),
            make_column("createdAt", &JournalEntry::createdAt, not_null())
        )
    );
}

using Storage = decltype(createStorage(std::string{}));

// Єдине місце, де відкривається з'єднання, вмикаються зовнішні ключі
// та синхронізується схема. Репозиторії працюють із цим самим сховищем.
class Database
{
public:
    explicit Database(const std::string& filename)
        : storage_(createStorage(filename))
    {
        storage_.on_open = [](sqlite3* db)
        {
            if (sqlite3_exec(db, "PRAGMA foreign_keys = ON;",
                             nullptr, nullptr, nullptr) != SQLITE_OK)
            {
                throw std::runtime_error("Cannot enable foreign keys");
            }
        };
        storage_.open_forever();   // утримуємо з'єднання, щоб PRAGMA діяв
        storage_.sync_schema();
    }

    Database(const Database&) = delete;
    Database& operator=(const Database&) = delete;

    Storage& storage() { return storage_; }

private:
    Storage storage_;
};
