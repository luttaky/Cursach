/**
 * @file logger.h
 * @author Шумкин К.С.
 * @version 1.0
 * @date 04.12.2026
 * @copyright ИБСТ ПГУ
 * @brief Заголовочный файл модуля журнала работы сервера
 * @warning Это учебный пример
 */
#pragma once
#include <string>

/**
 * @brief Запись сообщений об ошибках в файл журнала
 * @details Запись журнала занимает одну строку и содержит дату и время ошибки,
 * критичность (CRITICAL или ERROR) и параметры ошибки. Записи добавляются
 * в конец файла. Если файл журнала недоступен, запись дублируется в stderr.
 */
class Logger {
public:
    /**
     * @brief Конструктор
     * @param [in] fileName имя файла журнала
     */
    explicit Logger(const std::string& fileName);

    /**
     * @brief Записать ошибку в журнал
     * @param [in] message описание ошибки с параметрами; символы перевода
     * строки заменяются пробелами
     * @param [in] critical критичность ошибки
     */
    void log(const std::string& message, bool critical) const;

private:
    std::string fileName_; ///< имя файла журнала
};
