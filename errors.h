/**
 * @file errors.h
 * @author Шумкин К.С.
 * @version 1.0
 * @date 04.12.2026
 * @copyright ИБСТ ПГУ
 * @brief Иерархия исключений сервера
 * @warning Это учебный пример
 */
#pragma once
#include <stdexcept>
#include <string>

/**
 * @brief Базовый класс ошибок сервера
 * @details Хранит признак критичности ошибки. Критические ошибки
 * записываются в журнал с пометкой CRITICAL, остальные - с пометкой ERROR.
 * Некритические ошибки не должны приводить к аварийному завершению сервера.
 */
class ServerError : public std::runtime_error {
public:
    /**
     * @brief Конструктор
     * @param [in] msg текст ошибки (включая параметры, приведшие к ошибке)
     * @param [in] critical true, если ошибка критическая
     */
    explicit ServerError(const std::string& msg, bool critical = false)
        : std::runtime_error(msg), critical_(critical) {}

    /**
     * @brief Критичность ошибки
     * @return true, если ошибка критическая
     */
    bool isCritical() const noexcept { return critical_; }

private:
    bool critical_; ///< признак критичности ошибки
};

/// @brief Ошибка аутентификации (неизвестный логин, неверный хеш)
class AuthError : public ServerError { public: using ServerError::ServerError; };

/// @brief Сетевая ошибка (создание сокета, прием и передача данных)
class NetworkError : public ServerError { public: using ServerError::ServerError; };

/// @brief Ошибка конфигурации (параметры командной строки, файл базы клиентов)
class ConfigError : public ServerError { public: using ServerError::ServerError; };

/// @brief Ошибка вычислений
class CalcError : public ServerError { public: using ServerError::ServerError; };
