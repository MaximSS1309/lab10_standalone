#pragma once

#include <functional>

// Абстракція транзакції: бізнес-логіка не залежить від sqlite_orm.
// Якщо work кидає виняток — усі зміни скасовуються (ROLLBACK), виняток
// передається далі; інакше виконується COMMIT.
class ITransactionRunner
{
public:
    virtual ~ITransactionRunner() = default;
    virtual void run(const std::function<void()>& work) = 0;
};
