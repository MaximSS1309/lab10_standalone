#pragma once
#include <stdexcept>

// Недопустимий перехід між станами (порушення правил предметної області).
class InvalidTransitionError : public std::logic_error
{
public:
    using std::logic_error::logic_error;
};

// Сутність не знайдена.
class NotFoundError : public std::runtime_error
{
public:
    using std::runtime_error::runtime_error;
};

// Некоректні вхідні дані.
class ValidationError : public std::invalid_argument
{
public:
    using std::invalid_argument::invalid_argument;
};
