// Модульні тести патернів State, Strategy, Observer на in-memory фейках
// (без БД). Атомарність і робота з SQLite — у test_integration.cpp.
#include <gtest/gtest.h>

#include <map>
#include <memory>

#include "Errors.h"
#include "ICandidateRepository.h"
#include "ITransactionRunner.h"
#include "IVoteHistoryRepository.h"
#include "IVoteRepository.h"
#include "ResultsService.h"
#include "ShareStrategy.h"
#include "VoteState.h"
#include "VoteStatus.h"
#include "VoteWorkflowService.h"
#include "VotingEvents.h"

namespace
{
// ---------- фейкові репозиторії ----------
class FakeCandidates : public ICandidateRepository
{
public:
    int add(const Candidate& c) override
    {
        Candidate copy = c;
        copy.id = ++next_;
        items_[copy.id] = copy;
        return copy.id;
    }
    std::optional<Candidate> findById(int id) const override
    {
        auto it = items_.find(id);
        if (it == items_.end()) return std::nullopt;
        return it->second;
    }
    std::vector<Candidate> findAll() const override
    {
        std::vector<Candidate> r;
        for (auto& [id, c] : items_) r.push_back(c);
        return r;
    }
    bool update(const Candidate& c) override { items_[c.id] = c; return true; }
    bool remove(int id) override { return items_.erase(id) > 0; }

private:
    int next_ = 0;
    std::map<int, Candidate> items_;
};

class FakeVotes : public IVoteRepository
{
public:
    int add(const Vote& v) override
    {
        Vote copy = v;
        copy.id = ++next_;
        items_[copy.id] = copy;
        return copy.id;
    }
    std::optional<Vote> findById(int id) const override
    {
        auto it = items_.find(id);
        if (it == items_.end()) return std::nullopt;
        return it->second;
    }
    std::vector<Vote> findByStatus(const std::string& s) const override
    {
        std::vector<Vote> r;
        for (auto& [id, v] : items_) if (v.status == s) r.push_back(v);
        return r;
    }
    bool updateStatus(int id, const std::string& s) override
    {
        auto it = items_.find(id);
        if (it == items_.end()) return false;
        it->second.status = s;
        return true;
    }
    long long sumVotesByStatus(const std::string& s) const override
    {
        long long sum = 0;
        for (auto& [id, v] : items_) if (v.status == s) sum += v.votesCount;
        return sum;
    }
    long long sumVotesByCandidateAndStatus(int cid, const std::string& s) const override
    {
        long long sum = 0;
        for (auto& [id, v] : items_)
            if (v.status == s && v.candidateId == cid) sum += v.votesCount;
        return sum;
    }

private:
    int next_ = 0;
    std::map<int, Vote> items_;
};

class FakeHistory : public IVoteHistoryRepository
{
public:
    int add(const VoteStatusHistory& e) override
    {
        VoteStatusHistory copy = e;
        copy.id = static_cast<int>(items_.size()) + 1;
        items_.push_back(copy);
        return copy.id;
    }
    std::vector<VoteStatusHistory> findByVoteId(int voteId) const override
    {
        std::vector<VoteStatusHistory> r;
        for (auto& e : items_) if (e.voteId == voteId) r.push_back(e);
        return r;
    }

private:
    std::vector<VoteStatusHistory> items_;
};

class PassThroughTx : public ITransactionRunner
{
public:
    void run(const std::function<void()>& work) override { work(); }
};

// ---------- запис подій ----------
class RecordingObserver : public IVotingObserver
{
public:
    void update(const VotingEvent& e) override { events.push_back(e); }
    std::vector<VotingEvent> events;
};

class ThrowingObserver : public IVotingObserver
{
public:
    void update(const VotingEvent&) override { throw std::runtime_error("boom"); }
};

struct Env
{
    FakeCandidates candidates;
    FakeVotes votes;
    FakeHistory history;
    PassThroughTx tx;
    VotingEventPublisher publisher;
    VoteWorkflowService service{candidates, votes, history, tx, publisher};
    int candidateId = 0;

    Env()
    {
        candidateId = candidates.add({0, "Anna", "Green", "Kyiv", "registered"});
    }

    Vote makeVote(int count = 100) const
    {
        Vote v;
        v.candidateId = candidateId;
        v.precinct = "P-01";
        v.castDate = "2026-11-01";
        v.channel = "paper";
        v.votesCount = count;
        return v;
    }
};
}  // namespace

// =============== State ===============

TEST(StateTest, MainPathRegisteredVerifiedCounted)
{
    Vote v;
    VoteContext ctx(v);
    EXPECT_EQ(ctx.stateName(), VoteStatus::Registered);
    ctx.verify();
    EXPECT_EQ(ctx.stateName(), VoteStatus::Verified);
    ctx.count();
    EXPECT_EQ(ctx.stateName(), VoteStatus::Counted);
    EXPECT_EQ(ctx.vote().status, "counted");
}

TEST(StateTest, RejectFromRegisteredAndFromVerified)
{
    Vote v;
    VoteContext a(v);
    a.reject();
    EXPECT_EQ(a.stateName(), VoteStatus::Rejected);

    VoteContext b(v);
    b.verify();
    b.reject();
    EXPECT_EQ(b.stateName(), VoteStatus::Rejected);
}

TEST(StateTest, CountFromRegisteredIsForbiddenAndKeepsState)
{
    Vote v;
    VoteContext ctx(v);
    EXPECT_THROW(ctx.count(), InvalidTransitionError);
    EXPECT_EQ(ctx.stateName(), VoteStatus::Registered);
}

TEST(StateTest, VerifyTwiceIsForbidden)
{
    Vote v;
    VoteContext ctx(v);
    ctx.verify();
    EXPECT_THROW(ctx.verify(), InvalidTransitionError);
    EXPECT_EQ(ctx.stateName(), VoteStatus::Verified);
}

TEST(StateTest, FinalStatesAllowNoOperations)
{
    for (auto status : {VoteStatus::Counted, VoteStatus::Rejected})
    {
        Vote v;
        v.status = std::string(status);
        VoteContext ctx(v);
        EXPECT_THROW(ctx.verify(), InvalidTransitionError);
        EXPECT_THROW(ctx.count(), InvalidTransitionError);
        EXPECT_THROW(ctx.reject(), InvalidTransitionError);
        EXPECT_EQ(ctx.stateName(), status);
    }
}

TEST(StateTest, UnknownStatusIsRejectedByFactory)
{
    EXPECT_THROW(makeVoteState("archived"), ValidationError);
}

// =============== Strategy ===============

TEST(StrategyTest, AllAlgorithmsGiveSameShare)
{
    const ShareInput in{250, 1000};
    EXPECT_NEAR(DirectShare().calculate(in), 0.25, 1e-12);
    EXPECT_NEAR(RatioShare().calculate(in), 0.25, 1e-12);
    EXPECT_NEAR(PercentShare().calculate(in), 0.25, 1e-12);
}

TEST(StrategyTest, ZeroTotalGivesZero)
{
    const ShareInput in{0, 0};
    EXPECT_EQ(DirectShare().calculate(in), 0.0);
    EXPECT_EQ(RatioShare().calculate(in), 0.0);
    EXPECT_EQ(PercentShare().calculate(in), 0.0);
}

TEST(StrategyTest, ZeroCandidateVotesGivesZero)
{
    const ShareInput in{0, 500};
    EXPECT_EQ(RatioShare().calculate(in), 0.0);
    EXPECT_EQ(DirectShare().calculate(in), 0.0);
}

TEST(StrategyTest, InvalidInputThrows)
{
    EXPECT_THROW(DirectShare().calculate({600, 500}), ValidationError);
    EXPECT_THROW(RatioShare().calculate({-1, 500}), ValidationError);
    EXPECT_THROW(PercentShare().calculate({1, -5}), ValidationError);
}

TEST(StrategyTest, FactoryCreatesDifferentStrategies)
{
    const auto direct = makeShareStrategy(ShareMethod::Direct);
    const auto ratio = makeShareStrategy(ShareMethod::Ratio);
    const auto percent = makeShareStrategy(ShareMethod::Percent);
    EXPECT_NE(direct->name(), ratio->name());
    EXPECT_NE(ratio->name(), percent->name());
}

TEST(StrategyTest, ResultsServiceSwitchesStrategyAtRuntime)
{
    Env env;
    const int second = env.candidates.add({0, "Taras", "Civic", "Lviv", "registered"});
    Vote v1 = env.makeVote(300);
    Vote v2 = env.makeVote(100);
    v2.candidateId = second;
    const int id1 = env.service.registerVote(v1);
    const int id2 = env.service.registerVote(v2);
    for (int id : {id1, id2})
    {
        env.service.verifyVote(id);
        env.service.countVote(id);
    }
    // зареєстрований, але не врахований запис не повинен впливати на частку
    env.service.registerVote(env.makeVote(9999));

    ResultsService results(env.candidates, env.votes, makeShareStrategy(ShareMethod::Direct));
    const std::string first = results.strategyName();
    EXPECT_NEAR(results.candidateShare(env.candidateId), 0.75, 1e-12);

    results.setStrategy(makeShareStrategy(ShareMethod::Percent));
    EXPECT_NE(results.strategyName(), first);
    EXPECT_NEAR(results.candidateShare(env.candidateId), 0.75, 1e-12);
    EXPECT_NEAR(results.candidateShare(second), 0.25, 1e-12);

    EXPECT_THROW(results.candidateShare(777), NotFoundError);
    EXPECT_THROW(results.setStrategy(nullptr), ValidationError);
}

// =============== Observer ===============

TEST(ObserverTest, AllSubscribersReceiveEvent)
{
    VotingEventPublisher pub;
    auto a = std::make_shared<RecordingObserver>();
    auto b = std::make_shared<RecordingObserver>();
    pub.subscribe(a);
    pub.subscribe(b);

    VotingEvent e;
    e.type = VotingEventType::VoteRegistered;
    pub.publish(e);

    EXPECT_EQ(a->events.size(), 1u);
    EXPECT_EQ(b->events.size(), 1u);
}

TEST(ObserverTest, UnsubscribedObserverStopsReceiving)
{
    VotingEventPublisher pub;
    auto a = std::make_shared<RecordingObserver>();
    auto b = std::make_shared<RecordingObserver>();
    pub.subscribe(a);
    pub.subscribe(b);

    VotingEvent e;
    pub.publish(e);
    pub.unsubscribe(b);
    pub.publish(e);

    EXPECT_EQ(a->events.size(), 2u);
    EXPECT_EQ(b->events.size(), 1u);
}

TEST(ObserverTest, SubscriptionPerEventType)
{
    VotingEventPublisher pub;
    auto a = std::make_shared<RecordingObserver>();
    pub.subscribe(VotingEventType::VerificationCompleted, a);

    VotingEvent reg;
    reg.type = VotingEventType::VoteRegistered;
    VotingEvent ver;
    ver.type = VotingEventType::VerificationCompleted;
    pub.publish(reg);
    pub.publish(ver);

    ASSERT_EQ(a->events.size(), 1u);
    EXPECT_EQ(a->events[0].type, VotingEventType::VerificationCompleted);
}

TEST(ObserverTest, DuplicateSubscriptionDeliversOnce)
{
    VotingEventPublisher pub;
    auto a = std::make_shared<RecordingObserver>();
    pub.subscribe(a);
    pub.subscribe(a);
    pub.publish(VotingEvent{});
    EXPECT_EQ(a->events.size(), 1u);
}

TEST(ObserverTest, DestroyedObserverIsSkippedSafely)
{
    VotingEventPublisher pub;
    auto keep = std::make_shared<RecordingObserver>();
    {
        auto temp = std::make_shared<RecordingObserver>();
        pub.subscribe(temp);
        pub.subscribe(keep);
        EXPECT_EQ(pub.subscriberCount(VotingEventType::VoteRegistered), 2u);
    }
    EXPECT_NO_THROW(pub.publish(VotingEvent{}));
    EXPECT_EQ(keep->events.size(), 1u);
    EXPECT_EQ(pub.subscriberCount(VotingEventType::VoteRegistered), 1u);
}

TEST(ObserverTest, FailingObserverDoesNotBlockOthers)
{
    VotingEventPublisher pub;
    int errors = 0;
    pub.setErrorHandler([&](const std::string&) { ++errors; });

    auto bad = std::make_shared<ThrowingObserver>();
    auto good = std::make_shared<RecordingObserver>();
    pub.subscribe(bad);
    pub.subscribe(good);

    EXPECT_NO_THROW(pub.publish(VotingEvent{}));
    EXPECT_EQ(errors, 1);
    EXPECT_EQ(good->events.size(), 1u);
}

TEST(ObserverTest, StatisticsObserverCountsEvents)
{
    ResultsStatisticsObserver stats;
    VotingEvent reg;
    reg.type = VotingEventType::VoteRegistered;
    reg.candidateId = 5;
    reg.votesCount = 40;
    stats.update(reg);
    stats.update(reg);

    VotingEvent ok;
    ok.type = VotingEventType::VerificationCompleted;
    ok.newStatus = "verified";
    VotingEvent bad = ok;
    bad.newStatus = "rejected";
    stats.update(ok);
    stats.update(bad);

    EXPECT_EQ(stats.registeredRecords(), 2);
    EXPECT_EQ(stats.registeredVotes(), 80);
    EXPECT_EQ(stats.registeredVotesFor(5), 80);
    EXPECT_EQ(stats.registeredVotesFor(6), 0);
    EXPECT_EQ(stats.verifiedRecords(), 1);
    EXPECT_EQ(stats.rejectedRecords(), 1);
}

// =============== Workflow (State + Observer + Repository) ===============

TEST(WorkflowTest, RegisterWritesHistoryAndPublishesEvent)
{
    Env env;
    auto obs = std::make_shared<RecordingObserver>();
    env.publisher.subscribe(obs);

    const int id = env.service.registerVote(env.makeVote(120));

    EXPECT_EQ(env.votes.findById(id)->status, "registered");
    auto h = env.history.findByVoteId(id);
    ASSERT_EQ(h.size(), 1u);
    EXPECT_EQ(h[0].fromStatus, "");
    EXPECT_EQ(h[0].toStatus, "registered");
    ASSERT_EQ(obs->events.size(), 1u);
    EXPECT_EQ(obs->events[0].type, VotingEventType::VoteRegistered);
    EXPECT_EQ(obs->events[0].votesCount, 120);
}

TEST(WorkflowTest, InvalidRegistrationIsRejected)
{
    Env env;
    auto obs = std::make_shared<RecordingObserver>();
    env.publisher.subscribe(obs);

    Vote zero = env.makeVote(0);
    EXPECT_THROW(env.service.registerVote(zero), ValidationError);
    Vote unknown = env.makeVote(10);
    unknown.candidateId = 999;
    EXPECT_THROW(env.service.registerVote(unknown), NotFoundError);
    EXPECT_TRUE(obs->events.empty());
}

TEST(WorkflowTest, WithdrawnCandidateCannotReceiveVotes)
{
    Env env;
    const int cid = env.candidates.add({0, "Out", "None", "X", "withdrawn"});
    Vote v = env.makeVote(10);
    v.candidateId = cid;
    EXPECT_THROW(env.service.registerVote(v), ValidationError);
}

TEST(WorkflowTest, VerificationPublishesCompletionEvent)
{
    Env env;
    auto obs = std::make_shared<RecordingObserver>();
    env.publisher.subscribe(VotingEventType::VerificationCompleted, obs);

    const int a = env.service.registerVote(env.makeVote());
    const int b = env.service.registerVote(env.makeVote());
    env.service.verifyVote(a);
    env.service.rejectVote(b, "bad protocol");

    ASSERT_EQ(obs->events.size(), 2u);
    EXPECT_EQ(obs->events[0].oldStatus, "registered");
    EXPECT_EQ(obs->events[0].newStatus, "verified");
    EXPECT_EQ(obs->events[1].newStatus, "rejected");
    EXPECT_EQ(env.history.findByVoteId(b).back().reason, "bad protocol");
}

TEST(WorkflowTest, CountingDoesNotPublishVerificationEvent)
{
    Env env;
    const int id = env.service.registerVote(env.makeVote());
    env.service.verifyVote(id);
    auto obs = std::make_shared<RecordingObserver>();
    env.publisher.subscribe(obs);
    env.service.countVote(id);
    EXPECT_TRUE(obs->events.empty());
    EXPECT_EQ(env.votes.findById(id)->status, "counted");
}

TEST(WorkflowTest, InvalidTransitionChangesNothing)
{
    Env env;
    auto obs = std::make_shared<RecordingObserver>();
    const int id = env.service.registerVote(env.makeVote());
    env.publisher.subscribe(obs);

    EXPECT_THROW(env.service.countVote(id), InvalidTransitionError);

    EXPECT_EQ(env.votes.findById(id)->status, "registered");
    EXPECT_EQ(env.history.findByVoteId(id).size(), 1u);   // лише первинна реєстрація
    EXPECT_TRUE(obs->events.empty());
}

TEST(WorkflowTest, UnknownVoteThrowsNotFound)
{
    Env env;
    EXPECT_THROW(env.service.verifyVote(12345), NotFoundError);
}
