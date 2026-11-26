#pragma once

#include <memory>
#include <string>
#include <vector>

#include "Database.h"
#include "ResultsService.h"
#include "SQLiteCandidateRepository.h"
#include "SQLiteRepositories.h"
#include "VoteWorkflowService.h"

// Додатковий патерн: Facade (структурний).
// Збирає репозиторії SQLite, транзакції, видавця подій, сервіс станів та
// сервіс результатів у єдину просту точку входу. Клієнтський код (консоль,
// майбутній UI) не знає про конкретні репозиторії та порядок їх з'єднання.
class VotingFacade
{
public:
    explicit VotingFacade(Database& database);

    VotingFacade(const VotingFacade&) = delete;
    VotingFacade& operator=(const VotingFacade&) = delete;

    // Життєвий цикл запису Vote (State + Repository + транзакція + Observer)
    int registerVote(const Vote& vote);
    void verifyVote(int voteId, const std::string& reason = {});
    void countVote(int voteId, const std::string& reason = {});
    void rejectVote(int voteId, const std::string& reason = {});
    std::vector<VoteStatusHistory> historyOf(int voteId) const;

    // Показник «частка голосів» (Strategy)
    void setShareMethod(ShareMethod method);
    std::string shareMethodName() const;
    std::vector<CandidateShare> shares() const;

    // Підписка/відписка (Observer)
    VotingEventPublisher& events() { return publisher_; }
    std::vector<JournalEntry> journal() const;
    IJournalRepository& journalRepository() { return journal_; }

    // Доступ до репозиторію кандидатів (CRUD із ЛР8)
    ICandidateRepository& candidates() { return candidates_; }

private:
    SQLiteCandidateRepository candidates_;
    SQLiteVoteRepository votes_;
    SQLiteVoteHistoryRepository history_;
    SQLiteJournalRepository journal_;
    SQLiteTransactionRunner transactions_;
    VotingEventPublisher publisher_;
    VoteWorkflowService workflow_;
    ResultsService results_;
};
