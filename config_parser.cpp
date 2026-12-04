/**
 * @file config_parser.cpp
 * @author Шумкин К.С.
 * @version 1.0
 * @date 04.12.2026
 * @copyright ИБСТ ПГУ
 * @brief Реализация разбора параметров командной строки
 */
#include "config_parser.h"
#include "errors.h"

bool ConfigParser::parse(int argc, char** argv)
{
    if (argc == 1)
        return false;

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "-h" || arg == "--help" || arg == "-help")
            return false;

        if (arg == "-b" || arg == "--base" ||
            arg == "-l" || arg == "--log"  ||
            arg == "-p" || arg == "--port") {
            if (i + 1 >= argc)
                throw ConfigError("Missing value for parameter: " + arg, true);
            std::string value = argv[++i];
            if (arg == "-b" || arg == "--base") {
                params_.dbFile = value;
            } else if (arg == "-l" || arg == "--log") {
                params_.logFile = value;
            } else {
                unsigned long p = 0;
                std::size_t pos = 0;
                try {
                    p = std::stoul(value, &pos);
                } catch (const std::exception&) {
                    pos = 0;
                }
                if (pos == 0 || pos != value.size() || p < 1 || p > 65535)
                    throw ConfigError("Invalid port number: " + value, true);
                params_.port = static_cast<uint16_t>(p);
            }
        } else {
            throw ConfigError("Unknown parameter: " + arg, true);
        }
    }
    return true;
}

std::string ConfigParser::help()
{
    return
        "Usage: vcalc [options]\n"
        "  -b, --base <file>  client base file (default /etc/vcalc.conf)\n"
        "  -l, --log <file>   log file (default /var/log/vcalc.log)\n"
        "  -p, --port <port>  server port (default 33333)\n"
        "  -h, --help, -help  show this help\n"
        "Help is also shown when started without parameters.\n";
}
