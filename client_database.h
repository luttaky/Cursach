/**
 * @file client_database.h
 * @author Шумкин К.С.
 * @version 1.0
 * @date 04.12.2026
 * @copyright ИБСТ ПГУ
 * @brief Заголовочный файл модуля базы клиентов
 * @warning Это учебный пример
 */
#pragma once
#include <map>
#include <string>

/**
 * @brief База клиентов в текстовом файле
 * @details Каждая строка файла содержит пару «идентификатор:пароль».
 * Идентификатор не может быть пустым; пароль может содержать двоеточия
 * и быть пустым. Пустые строки пропускаются. Идентификаторы различаются
 * по регистру.
 */
class ClientDatabase {
public:
    /**
     * @brief Конструктор
     * @param [in] fileName имя файла базы клиентов
     */
    explicit ClientDatabase(const std::string& fileName);

    /**
     * @brief Загрузить базу из файла
     * @throw ConfigError файл не открывается или строка имеет неверный формат
     */
    void load();

    /**
     * @brief Проверить наличие клиента в базе
     * @param [in] login идентификатор клиента
     * @return true, если идентификатор есть в базе
     */
    bool exists(const std::string& login) const;

    /**
     * @brief Получить пароль клиента
     * @param [in] login идентификатор клиента
     * @return пароль; пустая строка, если клиента нет в базе
     */
    std::string getPassword(const std::string& login) const;

private:
    std::string fileName_;                      ///< имя файла базы клиентов
    std::map<std::string, std::string> users_;  ///< пары «идентификатор - пароль»
};
