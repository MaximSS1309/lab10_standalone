#pragma once

#include <memory>
#include <string_view>

#include "Vote.h"

class VoteContext;

// Патерн State: інтерфейс стану запису Vote.
// Допустимі переходи:
//   Registered --verify--> Verified --count--> Counted
//   Registered / Verified --reject--> Rejected
// Counted та Rejected — кінцеві стани. Недопустима операція кидає
// InvalidTransitionError і не змінює стан.
class VoteState
{
public:
    virtual ~VoteState() = default;

    virtual void verify(VoteContext& context) = 0;
    virtual void count(VoteContext& context) = 0;
    virtual void reject(VoteContext& context) = 0;
    virtual std::string_view name() const = 0;
};

// Створює об'єкт стану за значенням поля Vote::status
// (ValidationError для невідомого значення).
std::unique_ptr<VoteState> makeVoteState(std::string_view status);

// Context: запис Vote + поточний стан. Працює лише в пам'яті; збереження
// (Repository + транзакція) виконує VoteWorkflowService.
class VoteContext
{
public:
    explicit VoteContext(Vote vote);

    void verify() { state_->verify(*this); }
    void count()  { state_->count(*this); }
    void reject() { state_->reject(*this); }

    // Викликається конкретними станами під час переходу.
    void setState(std::unique_ptr<VoteState> newState);

    const Vote& vote() const { return vote_; }
    std::string_view stateName() const { return state_->name(); }

private:
    Vote vote_;
    std::unique_ptr<VoteState> state_;
};
