/**
 * @file client_database.cpp
 * @author Шумкин К.С.
 * @version 1.0
 * @date 04.12.2026
 * @copyright ИБСТ ПГУ
 * @brief Реализация базы клиентов
 */
#include "client_database.h"
#include "errors.h"
#include <fstream>

ClientDatabase::ClientDatabase(const std::string& fileName) : fileName_(fileName) {}

void ClientDatabase::load()
{
    std::ifstream f(fileName_);
    if (!f.is_open())
        throw ConfigError("Cannot open client base file: " + fileName_, true);

    users_.clear();
    std::string line;
    int number = 0;
    while (std::getline(f, line)) {
        ++number;
        if (!line.empty() && line.back() == '\r')
            line.pop_back();
        if (line.empty())
            continue;
        std::size_t pos = line.find(':');
        if (pos == std::string::npos || pos == 0)
            throw ConfigError("Bad line " + std::to_string(number) +
                              " in client base file: " + fileName_, true);
        users_[line.substr(0, pos)] = line.substr(pos + 1);
    }
}

bool ClientDatabase::exists(const std::string& login) const
{
    return users_.count(login) != 0;
}

std::string ClientDatabase::getPassword(const std::string& login) const
{
    auto it = users_.find(login);
    return it == users_.end() ? std::string() : it->second;
}
