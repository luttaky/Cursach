/**
 * @file auth_manager.cpp
 * @author Шумкин К.С.
 * @version 1.0
 * @date 04.12.2026
 * @copyright ИБСТ ПГУ
 * @brief Реализация подсистемы аутентификации на библиотеке Crypto++
 */
#include "auth_manager.h"
#include <cctype>
#include <cstdint>
#include <cstdio>
#include <cryptopp/filters.h>
#include <cryptopp/hex.h>
#include <cryptopp/osrng.h>
#include <cryptopp/sha.h>

namespace CPP = CryptoPP;

std::string AuthManager::generateSalt()
{
    static CPP::AutoSeededRandomPool prng;
    uint64_t value = 0;
    prng.GenerateBlock(reinterpret_cast<CPP::byte*>(&value), sizeof value);

    char buf[17];
    std::snprintf(buf, sizeof buf, "%016llX", static_cast<unsigned long long>(value));
    return std::string(buf);
}

std::string AuthManager::computeHash(const std::string& salt, const std::string& password)
{
    CPP::SHA224 sha;
    std::string result;
    CPP::StringSource(salt + password, true,
        new CPP::HashFilter(sha,
            new CPP::HexEncoder(
                new CPP::StringSink(result))));
    return result;
}

bool AuthManager::verify(const std::string& salt, const std::string& password,
                         const std::string& hash)
{
    std::string expected = computeHash(salt, password);
    std::string received = hash;
    for (char& c : received)
        c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));

    if (expected.size() != received.size())
        return false;
    unsigned char diff = 0;
    for (std::size_t i = 0; i < expected.size(); ++i)
        diff |= static_cast<unsigned char>(expected[i] ^ received[i]);
    return diff == 0;
}
