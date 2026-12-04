/**
 * @file calculator.cpp
 * @author Шумкин К.С.
 * @version 1.0
 * @date 04.12.2026
 * @copyright ИБСТ ПГУ
 * @brief Реализация вычисления суммы квадратов
 */
#include "calculator.h"

void Calculator::add(const int16_t* data, std::size_t count)
{
    for (std::size_t i = 0; i < count; ++i)
        sum_ += static_cast<int64_t>(data[i]) * data[i];
}

int16_t Calculator::result() const
{
    if (sum_ > INT16_MAX) return INT16_MAX;   // переполнение вверх
    if (sum_ < INT16_MIN) return INT16_MIN;   // переполнение вниз
    return static_cast<int16_t>(sum_);
}

int16_t Calculator::sumOfSquares(const std::vector<int16_t>& v)
{
    Calculator c;
    c.add(v.data(), v.size());
    return c.result();
}
