#include "VotingEvents.h"

#include <algorithm>
#include <exception>
#include <iostream>

#include "VoteStatus.h"

std::string_view toString(VotingEventType type)
{
    switch (type)
    {
    case VotingEventType::VoteRegistered:       return "VoteRegistered";
    case VotingEventType::VerificationCompleted: return "VerificationCompleted";
    }
    return "Unknown";
}

namespace
{
constexpr VotingEventType kAllTypes[] = {
    VotingEventType::VoteRegistered,
    VotingEventType::VerificationCompleted
};
}

void VotingEventPublisher::subscribe(VotingEventType type,
                                     const std::shared_ptr<IVotingObserver>& observer)
{
    if (!observer) return;
    auto& list = observers_[type];
    std::erase_if(list, [](const std::weak_ptr<IVotingObserver>& item)
                  { return item.expired(); });
    const bool exists = std::any_of(list.begin(), list.end(),
        [&](const std::weak_ptr<IVotingObserver>& item)
        { return item.lock() == observer; });
    if (!exists) list.push_back(observer);
}

void VotingEventPublisher::subscribe(const std::shared_ptr<IVotingObserver>& observer)
{
    for (auto type : kAllTypes) subscribe(type, observer);
}

void VotingEventPublisher::unsubscribe(VotingEventType type,
                                       const std::shared_ptr<IVotingObserver>& observer)
{
    auto it = observers_.find(type);
    if (it == observers_.end()) return;
    std::erase_if(it->second, [&](const std::weak_ptr<IVotingObserver>& item)
    {
        auto ptr = item.lock();
        return !ptr || ptr == observer;
    });
}

void VotingEventPublisher::unsubscribe(const std::shared_ptr<IVotingObserver>& observer)
{
    for (auto type : kAllTypes) unsubscribe(type, observer);
}

void VotingEventPublisher::setErrorHandler(ErrorHandler handler)
{
    errorHandler_ = std::move(handler);
}

std::size_t VotingEventPublisher::subscriberCount(VotingEventType type) const
{
    auto it = observers_.find(type);
    if (it == observers_.end()) return 0;
    return static_cast<std::size_t>(std::count_if(it->second.begin(), it->second.end(),
        [](const std::weak_ptr<IVotingObserver>& item) { return !item.expired(); }));
}

void VotingEventPublisher::publish(const VotingEvent& event)
{
    auto it = observers_.find(event.type);
    if (it == observers_.end()) return;

    // Знімок живих підписників: підписник може змінювати підписки під час update().
    std::erase_if(it->second, [](const std::weak_ptr<IVotingObserver>& item)
                  { return item.expired(); });
    std::vector<std::shared_ptr<IVotingObserver>> snapshot;
    for (const auto& item : it->second)
        if (auto observer = item.lock()) snapshot.push_back(std::move(observer));

    auto report = [this](const std::string& message)
    {
        if (errorHandler_) errorHandler_(message);
        else std::cerr << "[observer error] " << message << '\n';
    };

    for (const auto& observer : snapshot)
    {
        try
        {
            observer->update(event);
        }
        catch (const std::exception& ex)
        {
            report(ex.what());
        }
        catch (...)
        {
            report("unknown error");
        }
    }
}

void VotingJournalObserver::update(const VotingEvent& event)
{
    JournalEntry entry;
    entry.eventType = std::string(toString(event.type));
    entry.voteId = event.voteId;
    entry.candidateId = event.candidateId;
    entry.createdAt = event.occurredAt;

    if (event.type == VotingEventType::VoteRegistered)
    {
        entry.message = "Vote #" + std::to_string(event.voteId) +
                        " registered for candidate #" + std::to_string(event.candidateId) +
                        " (" + std::to_string(event.votesCount) + " votes)";
    }
    else
    {
        entry.message = "Vote #" + std::to_string(event.voteId) +
                        " verification completed: " + event.oldStatus +
                        " -> " + event.newStatus;
    }
    journal_.add(entry);
}

void ResultsStatisticsObserver::update(const VotingEvent& event)
{
    if (event.type == VotingEventType::VoteRegistered)
    {
        ++registeredRecords_;
        registeredVotes_ += event.votesCount;
        byCandidate_[event.candidateId] += event.votesCount;
    }
    else if (event.newStatus == VoteStatus::Verified)
    {
        ++verifiedRecords_;
    }
    else if (event.newStatus == VoteStatus::Rejected)
    {
        ++rejectedRecords_;
    }
}

long long ResultsStatisticsObserver::registeredVotesFor(int candidateId) const
{
    auto it = byCandidate_.find(candidateId);
    return it == byCandidate_.end() ? 0 : it->second;
}
