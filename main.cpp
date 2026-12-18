/**
 * @file main.cpp
 * @author Шумкин К.С.
 * @version 1.0
 * @date 04.12.2026
 * @copyright ИБСТ ПГУ
 * @brief Точка входа сервера vcalc
 */
#include <csignal>
#include <iostream>
#include "config_parser.h"
#include "errors.h"
#include "logger.h"
#include "server.h"

/// @brief Обработчик сигналов SIGINT и SIGTERM: запрашивает остановку сервера
static void onSignal(int) { Server::requestStop(); }

/**
 * @brief Главная функция
 * @param [in] argc количество параметров командной строки
 * @param [in] argv параметры командной строки
 * @return 0 при нормальном завершении, 1 при ошибке параметров или запуска, 2 при прочих ошибках
 */
int main(int argc, char** argv)
{
    try {
        ConfigParser cfg;
        if (!cfg.parse(argc, argv)) {
            std::cout << ConfigParser::help();
            return 0;
        }

        struct sigaction sa{};
        sa.sa_handler = onSignal;                  // без SA_RESTART: accept прерывается
        sigaction(SIGINT, &sa, nullptr);
        sigaction(SIGTERM, &sa, nullptr);

        Logger logger(cfg.params().logFile);
        try {
            Server server(cfg.params(), logger);
            server.run();
        } catch (const ServerError& e) {           // критические ошибки запуска
            logger.log(e.what(), e.isCritical());
            std::cerr << "error: " << e.what() << std::endl;
            return 1;
        }
    } catch (const ServerError& e) {               // ошибки параметров
        std::cerr << "error: " << e.what() << "\nUse -h for help" << std::endl;
        return 1;
    } catch (const std::exception& e) {
        std::cerr << "error: " << e.what() << std::endl;
        return 2;
    }
    return 0;
}
