#include "VotingFacade.h"

VotingFacade::VotingFacade(Database& database)
    : candidates_(database),
      votes_(database),
      history_(database),
      journal_(database),
      transactions_(database),
      publisher_(),
      workflow_(candidates_, votes_, history_, transactions_, publisher_),
      results_(candidates_, votes_, makeShareStrategy(ShareMethod::Direct))
{
}

int VotingFacade::registerVote(const Vote& vote) { return workflow_.registerVote(vote); }
void VotingFacade::verifyVote(int id, const std::string& r) { workflow_.verifyVote(id, r); }
void VotingFacade::countVote(int id, const std::string& r) { workflow_.countVote(id, r); }
void VotingFacade::rejectVote(int id, const std::string& r) { workflow_.rejectVote(id, r); }

std::vector<VoteStatusHistory> VotingFacade::historyOf(int voteId) const
{
    return history_.findByVoteId(voteId);
}

void VotingFacade::setShareMethod(ShareMethod method)
{
    results_.setStrategy(makeShareStrategy(method));
}

std::string VotingFacade::shareMethodName() const { return results_.strategyName(); }
std::vector<CandidateShare> VotingFacade::shares() const { return results_.allShares(); }
std::vector<JournalEntry> VotingFacade::journal() const { return journal_.findAll(); }
