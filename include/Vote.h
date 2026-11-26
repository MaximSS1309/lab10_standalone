#pragma once
#include <string>

// Залежна (дочірня) сутність: запис обліку голосів за кандидата.
// Спрощена навчальна модель: один запис = голоси, зафіксовані на дільниці
// за певний день певним способом. Виборці не ідентифікуються.
struct Vote
{
    int id = 0;
    int candidateId = 0;      // зовнішній ключ -> Candidate.id
    std::string precinct;     // дільниця
    std::string castDate;     // YYYY-MM-DD
    std::string channel;      // "paper" / "electronic"
    int votesCount = 0;       // числове поле для агрегатів
    // ЛР10: поточний стан запису (патерн State). Поле додане В КІНЕЦЬ,
    // щоб наявна агрегатна ініціалізація Vote{...} із ЛР8 лишалась коректною.
    std::string status = "registered";
};
