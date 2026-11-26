#pragma once
#include <string_view>

// Допустимі значення поля Vote::status (стани патерну State).
namespace VoteStatus
{
inline constexpr std::string_view Registered = "registered";  // Зареєстрований
inline constexpr std::string_view Verified   = "verified";    // Перевірений
inline constexpr std::string_view Counted    = "counted";     // Врахований
inline constexpr std::string_view Rejected   = "rejected";    // Відхилений
}
