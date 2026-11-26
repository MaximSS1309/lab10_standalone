// Інтеграційні тести: SQLite (:memory:) + sqlite_orm + репозиторії + транзакції.
#include <gtest/gtest.h>

#include <memory>

#include "Database.h"
#include "Errors.h"
#include "SQLiteCandidateRepository.h"
#include "SQLiteRepositories.h"
#include "VoteWorkflowService.h"
#include "VotingFacade.h"

namespace
{
// Декоратор: імітує збій запису в історію, щоб перевірити ROLLBACK.
class FailingHistory : public IVoteHistoryRepository
{
public:
    explicit FailingHistory(IVoteHistoryRepository& inner) : inner_(inner) {}
    int add(const VoteStatusHistory& e) override
    {
        if (fail) throw std::runtime_error("history write failed");
        return inner_.add(e);
    }
    std::vector<VoteStatusHistory> findByVoteId(int id) const override
    {
        return inner_.findByVoteId(id);
    }
    bool fail = false;

private:
    IVoteHistoryRepository& inner_;
};

Vote makeVote(int candidateId, int count)
{
    Vote v;
    v.candidateId = candidateId;
    v.precinct = "P-01";
    v.castDate = "2026-11-01";
    v.channel = "paper";
    v.votesCount = count;
    return v;
}
}  // namespace

TEST(IntegrationTest, StateChangeAndHistoryArePersisted)
{
    Database db(":memory:");
    VotingFacade facade(db);
    const int cid = facade.candidates().add({0, "Anna", "Green", "Kyiv", "registered"});

    const int id = facade.registerVote(makeVote(cid, 100));
    facade.verifyVote(id);
    facade.countVote(id);

    SQLiteVoteRepository votes(db);
    EXPECT_EQ(votes.findById(id)->status, "counted");

    const auto history = facade.historyOf(id);
    ASSERT_EQ(history.size(), 3u);
    EXPECT_EQ(history[0].toStatus, "registered");
    EXPECT_EQ(history[1].fromStatus, "registered");
    EXPECT_EQ(history[1].toStatus, "verified");
    EXPECT_EQ(history[2].toStatus, "counted");
}

TEST(IntegrationTest, FailedHistoryWriteRollsBackStatusChange)
{
    Database db(":memory:");
    SQLiteCandidateRepository candidates(db);
    SQLiteVoteRepository votes(db);
    SQLiteVoteHistoryRepository realHistory(db);
    FailingHistory history(realHistory);
    SQLiteTransactionRunner tx(db);
    VotingEventPublisher publisher;
    VoteWorkflowService service(candidates, votes, history, tx, publisher);

    auto observer = std::make_shared<ResultsStatisticsObserver>();
    publisher.subscribe(observer);

    const int cid = candidates.add({0, "Anna", "Green", "Kyiv", "registered"});
    const int id = service.registerVote(makeVote(cid, 100));

    history.fail = true;
    EXPECT_THROW(service.verifyVote(id), std::runtime_error);
    history.fail = false;

    // Стан не змінився, історія містить лише первинний запис, події немає.
    EXPECT_EQ(votes.findById(id)->status, "registered");
    EXPECT_EQ(realHistory.findByVoteId(id).size(), 1u);
    EXPECT_EQ(observer->verifiedRecords(), 0);

    // Після усунення збою перехід виконується успішно.
    EXPECT_NO_THROW(service.verifyVote(id));
    EXPECT_EQ(votes.findById(id)->status, "verified");
    EXPECT_EQ(realHistory.findByVoteId(id).size(), 2u);
}

TEST(IntegrationTest, FailedRegistrationLeavesNoVote)
{
    Database db(":memory:");
    SQLiteCandidateRepository candidates(db);
    SQLiteVoteRepository votes(db);
    SQLiteVoteHistoryRepository realHistory(db);
    FailingHistory history(realHistory);
    SQLiteTransactionRunner tx(db);
    VotingEventPublisher publisher;
    VoteWorkflowService service(candidates, votes, history, tx, publisher);

    const int cid = candidates.add({0, "Anna", "Green", "Kyiv", "registered"});
    history.fail = true;
    EXPECT_THROW(service.registerVote(makeVote(cid, 50)), std::runtime_error);
    EXPECT_TRUE(votes.findByStatus("registered").empty());   // вставка Vote скасована
}

TEST(IntegrationTest, InvalidTransitionIsNotPersisted)
{
    Database db(":memory:");
    VotingFacade facade(db);
    const int cid = facade.candidates().add({0, "Anna", "Green", "Kyiv", "registered"});
    const int id = facade.registerVote(makeVote(cid, 10));

    EXPECT_THROW(facade.countVote(id), InvalidTransitionError);
    EXPECT_EQ(facade.historyOf(id).size(), 1u);
}

TEST(IntegrationTest, JournalObserverStoresEventsAndCanBeDetached)
{
    Database db(":memory:");
    VotingFacade facade(db);
    const int cid = facade.candidates().add({0, "Anna", "Green", "Kyiv", "registered"});

    auto journal = std::make_shared<VotingJournalObserver>(facade.journalRepository());
    facade.events().subscribe(journal);

    const int a = facade.registerVote(makeVote(cid, 10));
    facade.verifyVote(a);
    EXPECT_EQ(facade.journal().size(), 2u);

    facade.events().unsubscribe(journal);
    const int b = facade.registerVote(makeVote(cid, 20));
    facade.rejectVote(b, "duplicate");
    EXPECT_EQ(facade.journal().size(), 2u);   // нових записів немає

    const auto rows = facade.journal();
    EXPECT_EQ(rows[0].eventType, "VoteRegistered");
    EXPECT_EQ(rows[1].eventType, "VerificationCompleted");
}

TEST(IntegrationTest, SharesUseOnlyCountedVotesAndSwitchStrategy)
{
    Database db(":memory:");
    VotingFacade facade(db);
    const int anna = facade.candidates().add({0, "Anna", "Green", "Kyiv", "registered"});
    const int taras = facade.candidates().add({0, "Taras", "Civic", "Lviv", "registered"});

    const int a = facade.registerVote(makeVote(anna, 300));
    const int t = facade.registerVote(makeVote(taras, 100));
    const int pending = facade.registerVote(makeVote(taras, 5000));   // не врахований
    const int rejected = facade.registerVote(makeVote(anna, 7000));
    for (int id : {a, t}) { facade.verifyVote(id); facade.countVote(id); }
    facade.rejectVote(rejected, "invalid");
    (void)pending;

    for (auto method : {ShareMethod::Direct, ShareMethod::Ratio, ShareMethod::Percent})
    {
        facade.setShareMethod(method);
        const auto shares = facade.shares();
        ASSERT_EQ(shares.size(), 2u);
        EXPECT_EQ(shares[0].countedVotes, 300);
        EXPECT_NEAR(shares[0].share, 0.75, 1e-12);
        EXPECT_NEAR(shares[1].share, 0.25, 1e-12);
    }
}

TEST(IntegrationTest, ForeignKeyRejectsHistoryForMissingVote)
{
    Database db(":memory:");
    SQLiteVoteHistoryRepository history(db);
    VoteStatusHistory h;
    h.voteId = 999;
    h.toStatus = "registered";
    h.changedAt = "2026-11-01T00:00:00Z";
    h.reason = "x";
    EXPECT_ANY_THROW(history.add(h));
}
