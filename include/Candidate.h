#pragma once
#include <string>

// Основна (батьківська) сутність: кандидат.
struct Candidate
{
    int id = 0;
    std::string name;
    std::string party;
    std::string region;
    std::string status;   // "registered" / "withdrawn"
};
