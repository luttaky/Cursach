/**
 * @file auth_manager.h
 * @author Шумкин К.С.
 * @version 1.0
 * @date 04.12.2026
 * @copyright ИБСТ ПГУ
 * @brief Заголовочный файл модуля аутентификации
 * @warning Это учебный пример; используется библиотека Crypto++
 */
#pragma once
#include <string>

/**
 * @brief Подсистема аутентификации
 * @details Соль формирует сервер. Хеш вычисляется функцией SHA-224
 * от строки «SALT16 || PASSWORD» и представляется в шестнадцатеричном
 * формате заглавными буквами (56 символов).
 */
class AuthManager {
public:
    /**
     * @brief Сформировать соль
     * @return строка SALT16: 64-битное случайное число в виде 16 шестнадцатеричных
     * цифр, дополненное слева нулями
     */
    static std::string generateSalt();

    /**
     * @brief Вычислить хеш SHA-224 от соли и пароля
     * @param [in] salt соль в виде строки SALT16
     * @param [in] password пароль клиента
     * @return хеш в шестнадцатеричном формате (заглавные буквы)
     */
    static std::string computeHash(const std::string& salt, const std::string& password);

    /**
     * @brief Проверить хеш, полученный от клиента
     * @details Регистр шестнадцатеричных цифр полученного хеша не учитывается.
     * Сравнение выполняется за время, не зависящее от места первого расхождения.
     * @param [in] salt соль, переданная клиенту
     * @param [in] password пароль клиента из базы
     * @param [in] hash хеш, полученный от клиента
     * @return true, если хеши совпали
     */
    static bool verify(const std::string& salt, const std::string& password,
                       const std::string& hash);
};
