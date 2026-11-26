#include "ShareStrategy.h"

#include "Errors.h"

void ShareStrategy::validate(const ShareInput& input)
{
    if (input.candidateVotes < 0 || input.totalVotes < 0)
        throw ValidationError("Votes count cannot be negative");
    if (input.candidateVotes > input.totalVotes)
        throw ValidationError("Candidate votes cannot exceed total votes");
}

double DirectShare::calculate(const ShareInput& input) const
{
    validate(input);
    if (input.totalVotes == 0) return 0.0;
    return static_cast<double>(input.candidateVotes) /
           static_cast<double>(input.totalVotes);
}

double RatioShare::calculate(const ShareInput& input) const
{
    validate(input);
    if (input.totalVotes == 0 || input.candidateVotes == 0) return 0.0;
    const double ratio = static_cast<double>(input.totalVotes) /
                         static_cast<double>(input.candidateVotes);
    return 1.0 / ratio;
}

double PercentShare::calculate(const ShareInput& input) const
{
    validate(input);
    if (input.totalVotes == 0) return 0.0;
    const double percent = static_cast<double>(input.candidateVotes) * 100.0 /
                           static_cast<double>(input.totalVotes);
    return percent / 100.0;
}

std::unique_ptr<ShareStrategy> makeShareStrategy(ShareMethod method)
{
    switch (method)
    {
    case ShareMethod::Direct:  return std::make_unique<DirectShare>();
    case ShareMethod::Ratio:   return std::make_unique<RatioShare>();
    case ShareMethod::Percent: return std::make_unique<PercentShare>();
    }
    throw ValidationError("Unknown share method");
}
