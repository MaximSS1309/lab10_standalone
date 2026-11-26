#pragma once

#include <optional>
#include <string>
#include <vector>

#include "Vote.h"

// Доступ до сутності Vote для сценаріїв ЛР10 (стани та підрахунок).
class IVoteRepository
{
public:
    virtual ~IVoteRepository() = default;

    virtual int add(const Vote& vote) = 0;
    virtual std::optional<Vote> findById(int id) const = 0;
    virtual std::vector<Vote> findByStatus(const std::string& status) const = 0;
    // true — запис існував і стан змінено; false — запису немає.
    virtual bool updateStatus(int id, const std::string& status) = 0;
    // Сума голосів усіх записів у заданому стані.
    virtual long long sumVotesByStatus(const std::string& status) const = 0;
    // Сума голосів записів конкретного кандидата у заданому стані.
    virtual long long sumVotesByCandidateAndStatus(int candidateId,
                                                   const std::string& status) const = 0;
};
