#pragma once
#include <string>

// Запис журналу голосування, який формує спостерігач (ЛР10, патерн Observer).
struct JournalEntry
{
    int id = 0;
    std::string eventType;    // "VoteRegistered" / "VerificationCompleted"
    int voteId = 0;
    int candidateId = 0;
    std::string message;
    std::string createdAt;
};
