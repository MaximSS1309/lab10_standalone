#pragma once

#include <cstddef>
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

#include "IJournalRepository.h"

// ---- Патерн Observer ----

enum class VotingEventType
{
    VoteRegistered,          // реєстрація голосу
    VerificationCompleted    // завершення перевірки голосу (Verified або Rejected)
};

std::string_view toString(VotingEventType type);

struct VotingEvent
{
    VotingEventType type = VotingEventType::VoteRegistered;
    int voteId = 0;
    int candidateId = 0;
    int votesCount = 0;
    std::string oldStatus;
    std::string newStatus;
    std::string occurredAt;
};

// Observer
class IVotingObserver
{
public:
    virtual ~IVotingObserver() = default;
    virtual void update(const VotingEvent& event) = 0;
};

// Subject. Зберігає слабкі посилання (weak_ptr): видавець не володіє
// підписниками і не продовжує їхній життєвий цикл.
class VotingEventPublisher
{
public:
    using ErrorHandler = std::function<void(const std::string&)>;

    // Підписка на конкретний тип події (повторна підписка ігнорується).
    void subscribe(VotingEventType type, const std::shared_ptr<IVotingObserver>& observer);
    // Підписка на всі типи подій.
    void subscribe(const std::shared_ptr<IVotingObserver>& observer);

    void unsubscribe(VotingEventType type, const std::shared_ptr<IVotingObserver>& observer);
    // Скасування підписки на всі типи подій.
    void unsubscribe(const std::shared_ptr<IVotingObserver>& observer);

    // Синхронне сповіщення. Виняток одного підписника не перериває
    // сповіщення інших: він передається в ErrorHandler (за замовчуванням — std::cerr).
    void publish(const VotingEvent& event);

    void setErrorHandler(ErrorHandler handler);

    // Кількість «живих» підписників на тип події.
    std::size_t subscriberCount(VotingEventType type) const;

private:
    std::map<VotingEventType, std::vector<std::weak_ptr<IVotingObserver>>> observers_;
    ErrorHandler errorHandler_;
};

// ConcreteObserver №1: журнал голосування. Зберігає записи в БД через Repository.
class VotingJournalObserver : public IVotingObserver
{
public:
    explicit VotingJournalObserver(IJournalRepository& journal) : journal_(journal) {}
    void update(const VotingEvent& event) override;

private:
    IJournalRepository& journal_;
};

// ConcreteObserver №2: статистика результатів (лічильники в пам'яті).
class ResultsStatisticsObserver : public IVotingObserver
{
public:
    void update(const VotingEvent& event) override;

    int registeredRecords() const { return registeredRecords_; }
    long long registeredVotes() const { return registeredVotes_; }
    int verifiedRecords() const { return verifiedRecords_; }
    int rejectedRecords() const { return rejectedRecords_; }
    long long registeredVotesFor(int candidateId) const;

private:
    int registeredRecords_ = 0;
    long long registeredVotes_ = 0;
    int verifiedRecords_ = 0;
    int rejectedRecords_ = 0;
    std::map<int, long long> byCandidate_;
};
