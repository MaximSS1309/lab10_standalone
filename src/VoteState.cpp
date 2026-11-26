#include "VoteState.h"

#include <string>

#include "Errors.h"
#include "VoteStatus.h"

namespace
{
[[noreturn]] void deny(std::string_view operation, std::string_view state,
                       std::string_view hint)
{
    throw InvalidTransitionError("Cannot " + std::string(operation) +
                                 " a vote in state '" + std::string(state) +
                                 "': " + std::string(hint));
}

// Після setState() поточний об'єкт стану знищується, тому це має бути
// останньою дією в методі (поле даних стану після цього не використовується).

class RegisteredState final : public VoteState
{
public:
    void verify(VoteContext& ctx) override;
    void count(VoteContext&) override
    {
        deny("count", name(), "the vote must be verified first");
    }
    void reject(VoteContext& ctx) override;
    std::string_view name() const override { return VoteStatus::Registered; }
};

class VerifiedState final : public VoteState
{
public:
    void verify(VoteContext&) override
    {
        deny("verify", name(), "the vote is already verified");
    }
    void count(VoteContext& ctx) override;
    void reject(VoteContext& ctx) override;
    std::string_view name() const override { return VoteStatus::Verified; }
};

class CountedState final : public VoteState
{
public:
    void verify(VoteContext&) override { deny("verify", name(), "final state"); }
    void count(VoteContext&) override  { deny("count", name(), "final state"); }
    void reject(VoteContext&) override { deny("reject", name(), "final state"); }
    std::string_view name() const override { return VoteStatus::Counted; }
};

class RejectedState final : public VoteState
{
public:
    void verify(VoteContext&) override { deny("verify", name(), "final state"); }
    void count(VoteContext&) override  { deny("count", name(), "final state"); }
    void reject(VoteContext&) override { deny("reject", name(), "final state"); }
    std::string_view name() const override { return VoteStatus::Rejected; }
};

void RegisteredState::verify(VoteContext& ctx)
{
    ctx.setState(std::make_unique<VerifiedState>());
}

void RegisteredState::reject(VoteContext& ctx)
{
    ctx.setState(std::make_unique<RejectedState>());
}

void VerifiedState::count(VoteContext& ctx)
{
    ctx.setState(std::make_unique<CountedState>());
}

void VerifiedState::reject(VoteContext& ctx)
{
    ctx.setState(std::make_unique<RejectedState>());
}
}  // namespace

std::unique_ptr<VoteState> makeVoteState(std::string_view status)
{
    if (status == VoteStatus::Registered) return std::make_unique<RegisteredState>();
    if (status == VoteStatus::Verified)   return std::make_unique<VerifiedState>();
    if (status == VoteStatus::Counted)    return std::make_unique<CountedState>();
    if (status == VoteStatus::Rejected)   return std::make_unique<RejectedState>();
    throw ValidationError("Unknown vote status: '" + std::string(status) + "'");
}

VoteContext::VoteContext(Vote vote)
    : vote_(std::move(vote)), state_(makeVoteState(vote_.status))
{
}

void VoteContext::setState(std::unique_ptr<VoteState> newState)
{
    vote_.status = std::string(newState->name());
    state_ = std::move(newState);
}
