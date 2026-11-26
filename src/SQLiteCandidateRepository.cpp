#include "SQLiteCandidateRepository.h"

SQLiteCandidateRepository::SQLiteCandidateRepository(Database& database)
    : storage_(database.storage())
{
}

int SQLiteCandidateRepository::add(const Candidate& candidate)
{
    return storage_.insert(candidate);   // id генерує AUTOINCREMENT
}

std::optional<Candidate> SQLiteCandidateRepository::findById(int id) const
{
    return storage_.get_optional<Candidate>(id);
}

std::vector<Candidate> SQLiteCandidateRepository::findAll() const
{
    using namespace sqlite_orm;
    return storage_.get_all<Candidate>(order_by(&Candidate::id));
}

bool SQLiteCandidateRepository::update(const Candidate& candidate)
{
    if (!storage_.get_optional<Candidate>(candidate.id)) return false;
    storage_.update(candidate);
    return true;
}

bool SQLiteCandidateRepository::remove(int id)
{
    if (!storage_.get_optional<Candidate>(id)) return false;
    storage_.remove<Candidate>(id);
    return true;
}
