/**
 * @file server.cpp
 * @author Шумкин К.С.
 * @version 1.0
 * @date 04.12.2026
 * @copyright ИБСТ ПГУ
 * @brief Реализация TCP-сервера
 */
#include "server.h"
#include "auth_manager.h"
#include "calculator.h"
#include "errors.h"

#include <algorithm>
#include <arpa/inet.h>
#include <cerrno>
#include <cstdint>
#include <cstring>
#include <memory>
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>
#include <vector>

namespace {
constexpr std::size_t MAX_TEXT = 256; ///< максимальная длина текстового сообщения
constexpr uint32_t    CHUNK    = 4096; ///< размер блока при приеме значений вектора
constexpr int         TIMEOUT  = 180;  ///< таймаут приема и передачи, секунды

/// @brief Закрывает сокет при выходе из области видимости
struct SocketGuard {
    int fd; ///< дескриптор сокета
    /// @brief Конструктор
    /// @param [in] f дескриптор сокета
    explicit SocketGuard(int f) : fd(f) {}
    /// @brief Деструктор: закрывает сокет
    ~SocketGuard() { if (fd >= 0) close(fd); }
    SocketGuard(const SocketGuard&) = delete;            ///< копирование запрещено
    SocketGuard& operator=(const SocketGuard&) = delete; ///< присваивание запрещено
};
}

volatile std::sig_atomic_t Server::stopRequested_ = 0;

Server::Server(const Params& params, const Logger& logger)
    : params_(params), logger_(logger), db_(params.dbFile)
{
    db_.load();                                    // чтение базы при старте
}

Server::~Server()
{
    if (listenSock_ >= 0) close(listenSock_);
}

void Server::createSocket()
{
    listenSock_ = socket(AF_INET, SOCK_STREAM, 0);
    if (listenSock_ == -1)
        throw NetworkError(std::string("socket failed: ") + std::strerror(errno), true);

    int yes = 1;
    setsockopt(listenSock_, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof yes);

    std::unique_ptr<sockaddr_in> addr(new sockaddr_in);
    std::memset(addr.get(), 0, sizeof(sockaddr_in));
    addr->sin_family      = AF_INET;
    addr->sin_port        = htons(params_.port);
    addr->sin_addr.s_addr = htonl(INADDR_ANY);

    if (bind(listenSock_, reinterpret_cast<sockaddr*>(addr.get()), sizeof(sockaddr_in)) == -1)
        throw NetworkError("bind failed on port " + std::to_string(params_.port) +
                           ": " + std::strerror(errno), true);
    if (listen(listenSock_, 16) == -1)
        throw NetworkError(std::string("listen failed: ") + std::strerror(errno), true);
}

void Server::run()
{
    createSocket();

    while (!stopRequested_) {
        sockaddr_in cli{};
        socklen_t len = sizeof cli;
        int sock = accept(listenSock_, reinterpret_cast<sockaddr*>(&cli), &len);
        if (sock == -1) {
            if (errno == EINTR)
                continue;
            logger_.log(std::string("accept failed: ") + std::strerror(errno), false);
            usleep(100000);                        // не крутимся вхолостую при сбоях
            continue;
        }

        SocketGuard guard(sock);
        std::string ip = inet_ntoa(cli.sin_addr);
        try {
            handleClient(sock);
        } catch (const ServerError& e) {           // ошибка сеанса: журнал и следующий клиент
            logger_.log(std::string(e.what()) + " (client " + ip + ")", e.isCritical());
        } catch (const std::exception& e) {
            logger_.log(std::string("Unexpected error: ") + e.what() +
                        " (client " + ip + ")", false);
        }
    }
}

void Server::handleClient(int sock)
{
    timeval tv{TIMEOUT, 0};
    setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof tv);
    setsockopt(sock, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof tv);

    authenticate(sock);
    processVectors(sock);
}

void Server::authenticate(int sock)
{
    std::string login = recvText(sock, MAX_TEXT);              // шаг 2
    if (login.empty() || !db_.exists(login)) {
        sendAll(sock, "ERR", 3);                               // шаг 3б
        throw AuthError("Unknown login: '" + login + "'");
    }

    std::string salt = AuthManager::generateSalt();
    sendAll(sock, salt.data(), salt.size());                   // шаг 3а

    std::string hash = recvText(sock, MAX_TEXT);               // шаг 4
    if (!AuthManager::verify(salt, db_.getPassword(login), hash)) {
        sendAll(sock, "ERR", 3);                               // шаг 5б
        throw AuthError("Authentication failed, login: '" + login + "'");
    }
    sendAll(sock, "OK", 2);                                    // шаг 5а
}

void Server::processVectors(int sock)
{
    uint32_t count = 0;
    recvAll(sock, &count, sizeof count);                       // шаг 6

    std::vector<int16_t> chunk(CHUNK);
    std::vector<int16_t> results;

    for (uint32_t i = 0; i < count; ++i) {
        uint32_t size = 0;
        recvAll(sock, &size, sizeof size);                     // шаг 7

        Calculator calc;
        uint32_t left = size;
        while (left > 0) {                                     // шаг 8 (блоками, без выделения size значений)
            uint32_t part = std::min(left, CHUNK);
            recvAll(sock, chunk.data(), part * sizeof(int16_t));
            calc.add(chunk.data(), part);
            left -= part;
        }

        int16_t r = calc.result();
        if (REPLY_PER_VECTOR)
            sendAll(sock, &r, sizeof r);                       // шаг 9
        else
            results.push_back(r);
    }

    if (!REPLY_PER_VECTOR) {
        uint32_t n = static_cast<uint32_t>(results.size());
        sendAll(sock, &n, sizeof n);
        if (n > 0)
            sendAll(sock, results.data(), n * sizeof(int16_t));
    }
}

void Server::sendAll(int sock, const void* data, std::size_t size)
{
    const char* p = static_cast<const char*>(data);
    while (size > 0) {
        ssize_t rc = send(sock, p, size, MSG_NOSIGNAL);
        if (rc < 0) {
            if (errno == EINTR) continue;
            throw NetworkError(std::string("send failed: ") + std::strerror(errno));
        }
        p += rc;
        size -= static_cast<std::size_t>(rc);
    }
}

void Server::recvAll(int sock, void* data, std::size_t size)
{
    char* p = static_cast<char*>(data);
    while (size > 0) {
        ssize_t rc = recv(sock, p, size, 0);
        if (rc == 0)
            throw NetworkError("connection closed by client");
        if (rc < 0) {
            if (errno == EINTR) continue;
            throw NetworkError(std::string("recv failed: ") + std::strerror(errno));
        }
        p += rc;
        size -= static_cast<std::size_t>(rc);
    }
}

std::string Server::recvText(int sock, std::size_t maxLen)
{
    std::vector<char> buf(maxLen);
    ssize_t rc;
    do {
        rc = recv(sock, buf.data(), buf.size(), 0);
    } while (rc < 0 && errno == EINTR);
    if (rc == 0)
        throw NetworkError("connection closed by client");
    if (rc < 0)
        throw NetworkError(std::string("recv failed: ") + std::strerror(errno));

    std::string s(buf.data(), static_cast<std::size_t>(rc));
    const char* ws = " \t\r\n\0";
    std::size_t b = s.find_first_not_of(ws, 0, 5);
    if (b == std::string::npos) return std::string();
    std::size_t e = s.find_last_not_of(ws, std::string::npos, 5);
    return s.substr(b, e - b + 1);
}
