/**
 * @file config_parser.h
 * @author Шумкин К.С.
 * @version 1.0
 * @date 04.12.2026
 * @copyright ИБСТ ПГУ
 * @brief Заголовочный файл модуля пользовательского интерфейса
 * @warning Это учебный пример
 */
#pragma once
#include <cstdint>
#include <string>

/**
 * @brief Параметры работы сервера
 * @details Поля инициализируются значениями по умолчанию из задания.
 */
struct Params {
    std::string dbFile  = "/etc/vcalc.conf";    ///< имя файла с базой клиентов
    std::string logFile = "/var/log/vcalc.log"; ///< имя файла журнала
    uint16_t    port    = 33333;                ///< номер порта сервера
};

/**
 * @brief Разбор параметров командной строки
 * @details Поддерживаются параметры: -b (--base) файл базы клиентов,
 * -l (--log) файл журнала, -p (--port) порт, -h (--help, -help) справка.
 * Справка выдается также при запуске без параметров.
 */
class ConfigParser {
public:
    /**
     * @brief Разобрать параметры командной строки
     * @param [in] argc количество параметров
     * @param [in] argv массив параметров; argv[0] - имя программы
     * @return true, если параметры разобраны; false, если нужно выдать справку
     * @throw ConfigError неизвестный параметр, нет значения параметра,
     * неверный номер порта (не число или не от 1 до 65535)
     */
    bool parse(int argc, char** argv);

    /**
     * @brief Разобранные параметры
     * @return параметры работы сервера
     */
    const Params& params() const { return params_; }

    /**
     * @brief Текст справки о пользовательском интерфейсе
     * @return строка со справкой
     */
    static std::string help();

private:
    Params params_; ///< параметры работы сервера
};
