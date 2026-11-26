#pragma once

#include <memory>
#include <string>

// Вхідні дані показника «частка голосів кандидата».
struct ShareInput
{
    long long candidateVotes = 0;  // голоси кандидата (враховані)
    long long totalVotes = 0;      // усі враховані голоси
};

// Патерн Strategy: спільний інтерфейс алгоритмів обчислення частки.
// Результат — частка в діапазоні [0; 1]. Якщо totalVotes == 0, частка 0.
// Некоректні дані (від'ємні значення, candidateVotes > totalVotes)
// спричиняють ValidationError.
class ShareStrategy
{
public:
    virtual ~ShareStrategy() = default;

    virtual double calculate(const ShareInput& input) const = 0;
    virtual std::string name() const = 0;

protected:
    static void validate(const ShareInput& input);
};

// Прямий розрахунок: candidate / total.
class DirectShare : public ShareStrategy
{
public:
    double calculate(const ShareInput& input) const override;
    std::string name() const override { return "Direct (candidate / total)"; }
};

// Через відношення до загальної кількості: r = total / candidate, частка = 1 / r.
class RatioShare : public ShareStrategy
{
public:
    double calculate(const ShareInput& input) const override;
    std::string name() const override { return "Ratio (1 / (total / candidate))"; }
};

// Спочатку у відсотках (candidate * 100 / total), потім переведення у частку.
class PercentShare : public ShareStrategy
{
public:
    double calculate(const ShareInput& input) const override;
    std::string name() const override { return "Percent (percent / 100)"; }
};

// Вибір алгоритму під час виконання програми.
enum class ShareMethod { Direct, Ratio, Percent };

std::unique_ptr<ShareStrategy> makeShareStrategy(ShareMethod method);
