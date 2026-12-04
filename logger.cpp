/**
 * @file logger.cpp
 * @author Шумкин К.С.
 * @version 1.0
 * @date 04.12.2026
 * @copyright ИБСТ ПГУ
 * @brief Реализация журнала работы сервера
 */
#include "logger.h"
#include <ctime>
#include <fstream>
#include <iostream>

Logger::Logger(const std::string& fileName) : fileName_(fileName) {}

void Logger::log(const std::string& message, bool critical) const
{
    std::string text = message;
    for (char& c : text)                       // запись журнала - одна строка
        if (c == '\n' || c == '\r') c = ' ';

    std::time_t now = std::time(nullptr);
    std::tm tmv{};
    localtime_r(&now, &tmv);
    char ts[32];
    std::strftime(ts, sizeof ts, "%Y-%m-%d %H:%M:%S", &tmv);

    std::string line = std::string(ts) + " [" +
                       (critical ? "CRITICAL" : "ERROR") + "] " + text;

    std::ofstream f(fileName_, std::ios::app);
    if (f)
        f << line << std::endl;
    else                                       // журнал недоступен - дублируем в stderr
        std::cerr << "log file unavailable (" << fileName_ << "): " << line << std::endl;
}
