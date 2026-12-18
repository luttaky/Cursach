/**
 * @file server.h
 * @author Шумкин К.С.
 * @version 1.0
 * @date 04.12.2026
 * @copyright ИБСТ ПГУ
 * @brief Заголовочный файл модуля сервера
 * @warning Это учебный пример
 */
#pragma once
#include <csignal>
#include <string>
#include "client_database.h"
#include "config_parser.h"
#include "logger.h"

/**
 * @brief Режим передачи результатов клиенту
 * @details true - результат отправляется после каждого вектора (шаг 9 протокола);
 * false - после всех векторов: количество результатов (uint32_t), затем результаты.
 */
constexpr bool REPLY_PER_VECTOR = true;

/**
 * @brief Однопоточный TCP-сервер вычисления суммы квадратов
 * @details Клиенты обслуживаются по очереди. Для каждого клиента выполняются
 * идентификация, аутентификация (соль формирует сервер, хеш SHA-224), прием
 * векторов типа int16_t в двоичном формате и передача результатов. Ошибки
 * сеанса записываются в журнал и не приводят к завершению сервера.
 */
class Server {
public:
    /**
     * @brief Конструктор: загружает базу клиентов
     * @param [in] params параметры работы сервера
     * @param [in] logger журнал, в который записываются ошибки
     * @throw ConfigError не удалось загрузить базу клиентов
     */
    Server(const Params& params, const Logger& logger);

    /// @brief Деструктор: закрывает слушающий сокет
    ~Server();

    /// @brief Копирование запрещено
    Server(const Server&) = delete;
    /// @brief Присваивание запрещено
    Server& operator=(const Server&) = delete;

    /**
     * @brief Основной цикл: принимать клиентов по очереди
     * @details Работает до получения запроса на остановку.
     * @throw NetworkError не удалось создать сокет, привязать адрес или начать прослушивание
     */
    void run();

    /// @brief Запросить остановку сервера (вызывается из обработчика сигнала)
    static void requestStop() { stopRequested_ = 1; }

private:
    /// @brief Создать слушающий сокет, привязать адрес, начать прослушивание
    /// @throw NetworkError ошибка сетевых функций
    void createSocket();

    /// @brief Обслужить одного клиента
    /// @param [in] sock сокет соединения с клиентом
    /// @throw ServerError ошибка аутентификации или обмена данными
    void handleClient(int sock);

    /// @brief Выполнить идентификацию и аутентификацию клиента
    /// @param [in] sock сокет соединения с клиентом
    /// @throw AuthError неизвестный логин или неверный хеш (клиенту передается ERR)
    /// @throw NetworkError ошибка обмена данными
    void authenticate(int sock);

    /// @brief Принять векторы, вычислить суммы квадратов и передать результаты
    /// @param [in] sock сокет соединения с клиентом
    /// @throw NetworkError ошибка обмена данными
    void processVectors(int sock);

    /// @brief Передать все данные, повторяя send до полной отправки
    /// @param [in] sock сокет
    /// @param [in] data указатель на данные
    /// @param [in] size размер данных в байтах
    /// @throw NetworkError ошибка передачи
    static void sendAll(int sock, const void* data, std::size_t size);

    /// @brief Принять ровно size байт, повторяя recv до получения всех данных
    /// @param [in] sock сокет
    /// @param [out] data буфер для принимаемых данных
    /// @param [in] size количество байт
    /// @throw NetworkError ошибка приема или закрытие соединения клиентом
    static void recvAll(int sock, void* data, std::size_t size);

    /// @brief Принять текстовое сообщение (идентификатор или хеш)
    /// @param [in] sock сокет
    /// @param [in] maxLen максимальная длина сообщения
    /// @return сообщение без пробельных символов по краям
    /// @throw NetworkError ошибка приема или закрытие соединения клиентом
    static std::string recvText(int sock, std::size_t maxLen);

    Params params_;                  ///< параметры работы сервера
    const Logger& logger_;           ///< журнал ошибок
    ClientDatabase db_;              ///< база клиентов
    int listenSock_ = -1;            ///< слушающий сокет (-1, если не создан)
    static volatile std::sig_atomic_t stopRequested_; ///< признак запроса на остановку
};
