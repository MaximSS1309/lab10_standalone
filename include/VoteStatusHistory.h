#pragma once
#include <string>

// Історія переходів між станами запису Vote (ЛР10, патерн State).
struct VoteStatusHistory
{
    int id = 0;
    int voteId = 0;           // зовнішній ключ -> Vote.id
    std::string fromStatus;   // порожній рядок для первинної реєстрації
    std::string toStatus;
    std::string changedAt;    // ISO-8601, UTC
    std::string reason;
};
