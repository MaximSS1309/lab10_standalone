#include "PatternsDemo.h"

#include <filesystem>
#include <iomanip>
#include <iostream>
#include <memory>

#include "Database.h"
#include "Errors.h"
#include "VotingFacade.h"

namespace
{
Vote makeVote(int candidateId, const char* precinct, const char* date,
              const char* channel, int count)
{
    Vote v;
    v.candidateId = candidateId;
    v.precinct = precinct;
    v.castDate = date;
    v.channel = channel;
    v.votesCount = count;
    return v;
}

void printHistory(const VotingFacade& facade, int voteId)
{
    std::cout << "  History of vote #" << voteId << ":\n";
    for (const auto& h : facade.historyOf(voteId))
    {
        std::cout << "    " << (h.fromStatus.empty() ? "(none)" : h.fromStatus)
                  << " -> " << h.toStatus << "  [" << h.reason << "]\n";
    }
}

void printShares(VotingFacade& facade, ShareMethod method)
{
    facade.setShareMethod(method);
    std::cout << "  Strategy: " << facade.shareMethodName() << '\n';
    for (const auto& row : facade.shares())
    {
        std::cout << "    " << std::left << std::setw(16) << row.name
                  << std::right << std::setw(6) << row.countedVotes << " votes  "
                  << std::fixed << std::setprecision(4) << row.share << '\n';
    }
}
}  // namespace

void runPatternsDemo()
{
    const std::string file = "voting_patterns.db";
    std::filesystem::remove(file);

    Database db(file);
    VotingFacade facade(db);

    std::cout << "\n=== Lab 10: behavioural patterns ===\n";

    const int anna  = facade.candidates().add({0, "Anna Kovalenko", "Green Union", "Kyiv", "registered"});
    const int taras = facade.candidates().add({0, "Taras Bondar", "Civic Forum", "Lviv", "registered"});
    const int petro = facade.candidates().add({0, "Petro Melnyk", "Free Way", "Odesa", "registered"});

    // ---- Observer: двоє незалежних підписників ----
    auto journal = std::make_shared<VotingJournalObserver>(facade.journalRepository());
    auto stats = std::make_shared<ResultsStatisticsObserver>();
    facade.events().subscribe(journal);
    facade.events().subscribe(stats);

    std::cout << "\n[Observer + State] registering and processing votes\n";
    const int v1 = facade.registerVote(makeVote(anna, "P-01", "2026-11-01", "paper", 400));
    const int v2 = facade.registerVote(makeVote(taras, "P-01", "2026-11-01", "paper", 250));
    const int v3 = facade.registerVote(makeVote(petro, "P-02", "2026-11-01", "electronic", 150));
    const int v4 = facade.registerVote(makeVote(anna, "P-02", "2026-11-01", "electronic", 200));

    facade.verifyVote(v1);
    facade.countVote(v1);
    facade.verifyVote(v2);
    facade.countVote(v2);
    facade.rejectVote(v3, "Protocol signed incorrectly");

    // Недопустимий перехід: count() для запису в стані registered
    try
    {
        facade.countVote(v4);
    }
    catch (const InvalidTransitionError& ex)
    {
        std::cout << "  Rejected transition: " << ex.what() << '\n';
    }

    // Відключення підписника: статистика більше не отримує події
    facade.events().unsubscribe(stats);
    facade.verifyVote(v4);
    facade.countVote(v4);

    printHistory(facade, v1);
    printHistory(facade, v3);
    printHistory(facade, v4);

    std::cout << "\n[Observer] statistics subscriber (unsubscribed before vote #" << v4 << " verification)\n"
              << "  registered records: " << stats->registeredRecords()
              << ", votes: " << stats->registeredVotes()
              << ", verified: " << stats->verifiedRecords()
              << ", rejected: " << stats->rejectedRecords() << '\n';

    std::cout << "\n[Observer] journal subscriber (stored in DB)\n";
    for (const auto& e : facade.journal())
        std::cout << "  #" << e.id << " " << e.eventType << ": " << e.message << '\n';

    // ---- Strategy: заміна алгоритму під час виконання ----
    std::cout << "\n[Strategy] share of counted votes\n";
    printShares(facade, ShareMethod::Direct);
    printShares(facade, ShareMethod::Ratio);
    printShares(facade, ShareMethod::Percent);
}
