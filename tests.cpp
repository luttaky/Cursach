/**
 * @file tests.cpp
 * @brief Модульные тесты сервера vcalc (UnitTest++)
 */
#include <UnitTest++/UnitTest++.h>

#include <cstdio>
#include <fstream>
#include <set>
#include <string>
#include <vector>

#include "auth_manager.h"
#include "calculator.h"
#include "client_database.h"
#include "config_parser.h"
#include "errors.h"
#include "logger.h"

#define FILE_NAME "test_file.tmp"

namespace {

/// Разбор параметров командной строки из списка строк (первая строка - имя программы)
bool parseArgs(ConfigParser& parser, const std::vector<std::string>& args)
{
    std::vector<std::string> store(args);
    std::vector<char*> argv;
    for (auto& s : store)
        argv.push_back(&s[0]);
    return parser.parse(static_cast<int>(argv.size()), argv.data());
}

/// Запись содержимого во временный файл
void writeFile(const std::string& content)
{
    std::ofstream f(FILE_NAME, std::ios::binary);
    f << content;
}

/// Чтение строк из временного файла
std::vector<std::string> readLines()
{
    std::vector<std::string> lines;
    std::ifstream f(FILE_NAME);
    std::string s;
    while (std::getline(f, s))
        lines.push_back(s);
    return lines;
}

/// Базовая фикстура: удаляет временный файл после теста
struct FileCleanup {
    FileCleanup() { std::remove(FILE_NAME); }
    ~FileCleanup() { std::remove(FILE_NAME); }
};

} // namespace

// ======================= Интерфейс (ConfigParser) =======================

// сценарий тестирования справки
SUITE(HelpTest)
{
    TEST(NoParams) {
        ConfigParser p;
        CHECK(!parseArgs(p, {"test"}));
    }
    TEST(ShortHelp) {
        ConfigParser p;
        CHECK(!parseArgs(p, {"test", "-h"}));
    }
    TEST(LongHelp) {
        ConfigParser p;
        CHECK(!parseArgs(p, {"test", "--help"}));
    }
    TEST(SingleDashHelp) {
        ConfigParser p;
        CHECK(!parseArgs(p, {"test", "-help"}));
    }
    TEST(HelpAndPort) {
        ConfigParser p;
        CHECK(!parseArgs(p, {"test", "-h", "-p", "5000"}));
    }
    TEST(PortAndHelp) {
        ConfigParser p;
        CHECK(!parseArgs(p, {"test", "-p", "5000", "-h"}));
    }
    TEST(HelpTextNotEmpty) {
        CHECK(!ConfigParser::help().empty());
    }
}

// сценарий тестирования рабочих параметров
SUITE(WorkParamsTest)
{
    TEST(PortOnlyDefaults) {
        ConfigParser p;
        CHECK(parseArgs(p, {"test", "-p", "5000"}));
        CHECK_EQUAL(p.params().port, 5000);
        CHECK_EQUAL(p.params().dbFile, "/etc/vcalc.conf");
        CHECK_EQUAL(p.params().logFile, "/var/log/vcalc.log");
    }
    TEST(BaseOnlyDefaults) {
        ConfigParser p;
        CHECK(parseArgs(p, {"test", "-b", "a.txt"}));
        CHECK_EQUAL(p.params().dbFile, "a.txt");
        CHECK_EQUAL(p.params().logFile, "/var/log/vcalc.log");
        CHECK_EQUAL(p.params().port, 33333);
    }
    TEST(LogOnlyDefaults) {
        ConfigParser p;
        CHECK(parseArgs(p, {"test", "-l", "x.log"}));
        CHECK_EQUAL(p.params().logFile, "x.log");
        CHECK_EQUAL(p.params().dbFile, "/etc/vcalc.conf");
        CHECK_EQUAL(p.params().port, 33333);
    }
    TEST(AllShort) {
        ConfigParser p;
        CHECK(parseArgs(p, {"test", "-b", "a.txt", "-l", "x.log", "-p", "1234"}));
        CHECK_EQUAL(p.params().dbFile, "a.txt");
        CHECK_EQUAL(p.params().logFile, "x.log");
        CHECK_EQUAL(p.params().port, 1234);
    }
    TEST(AllLong) {
        ConfigParser p;
        CHECK(parseArgs(p, {"test", "--base", "a.txt", "--log", "x.log", "--port", "1234"}));
        CHECK_EQUAL(p.params().dbFile, "a.txt");
        CHECK_EQUAL(p.params().logFile, "x.log");
        CHECK_EQUAL(p.params().port, 1234);
    }
    TEST(Permutation) {
        ConfigParser p;
        CHECK(parseArgs(p, {"test", "-p", "1234", "-l", "x.log", "-b", "a.txt"}));
        CHECK_EQUAL(p.params().dbFile, "a.txt");
        CHECK_EQUAL(p.params().logFile, "x.log");
        CHECK_EQUAL(p.params().port, 1234);
    }
    TEST(MinPort) {
        ConfigParser p;
        CHECK(parseArgs(p, {"test", "-p", "1"}));
        CHECK_EQUAL(p.params().port, 1);
    }
    TEST(MaxPort) {
        ConfigParser p;
        CHECK(parseArgs(p, {"test", "-p", "65535"}));
        CHECK_EQUAL(p.params().port, 65535);
    }
}

// сценарий тестирования исключений интерфейса
SUITE(InterfaceExceptionTest)
{
    TEST(UnknownParam) {
        ConfigParser p;
        CHECK_THROW(parseArgs(p, {"test", "-x"}), ConfigError);
    }
    TEST(PortWithoutValue) {
        ConfigParser p;
        CHECK_THROW(parseArgs(p, {"test", "-p"}), ConfigError);
    }
    TEST(BaseWithoutValue) {
        ConfigParser p;
        CHECK_THROW(parseArgs(p, {"test", "-b"}), ConfigError);
    }
    TEST(LogWithoutValue) {
        ConfigParser p;
        CHECK_THROW(parseArgs(p, {"test", "-l"}), ConfigError);
    }
    TEST(PortNotNumber) {
        ConfigParser p;
        CHECK_THROW(parseArgs(p, {"test", "-p", "abc"}), ConfigError);
    }
    TEST(PortWithTrash) {
        ConfigParser p;
        CHECK_THROW(parseArgs(p, {"test", "-p", "123abc"}), ConfigError);
    }
    TEST(PortZero) {
        ConfigParser p;
        CHECK_THROW(parseArgs(p, {"test", "-p", "0"}), ConfigError);
    }
    TEST(PortNegative) {
        ConfigParser p;
        CHECK_THROW(parseArgs(p, {"test", "-p", "-5"}), ConfigError);
    }
    TEST(PortTooBig) {
        ConfigParser p;
        CHECK_THROW(parseArgs(p, {"test", "-p", "65536"}), ConfigError);
    }
    TEST(ErrorIsCritical) {
        ConfigParser p;
        bool critical = false;
        try {
            parseArgs(p, {"test", "-x"});
        } catch (const ServerError& e) {
            critical = e.isCritical();
        }
        CHECK(critical);
    }
}

// ======================= База клиентов (ClientDatabase) =======================

// фикстуры: файлы базы с различным содержимым
struct EmptyBase : FileCleanup {
    EmptyBase() { writeFile(""); }
};
struct ValidBase : FileCleanup {
    ValidBase() {
        writeFile("ibst128:SupErP@$$w0rd\n"
                  "valera_ivanov:ow8ahra8Uv\n"
                  "masha_medvedeva:EekohH3she\n");
    }
};
struct ColonInPasswordBase : FileCleanup {
    ColonInPasswordBase() { writeFile("user:pa:ss\n"); }
};
struct CrlfAndBlankBase : FileCleanup {
    CrlfAndBlankBase() { writeFile("a:1\r\n\r\nb:2\r\n"); }
};
struct EmptyPasswordBase : FileCleanup {
    EmptyPasswordBase() { writeFile("a:\n"); }
};
struct NoColonBase : FileCleanup {
    NoColonBase() { writeFile("a:1\njusttext\n"); }
};
struct EmptyLoginBase : FileCleanup {
    EmptyLoginBase() { writeFile(":password\n"); }
};

SUITE(ClientDatabaseTest)
{
    TEST(NoFileTest) {
        ClientDatabase db("notfound.txt");
        CHECK_THROW(db.load(), ConfigError);
    }
    TEST_FIXTURE(EmptyBase, EmptyFileTest) {
        ClientDatabase db(FILE_NAME);
        db.load();
        CHECK(!db.exists("ibst128"));
    }
    TEST_FIXTURE(ValidBase, ExistingLogins) {
        ClientDatabase db(FILE_NAME);
        db.load();
        CHECK(db.exists("ibst128"));
        CHECK(db.exists("valera_ivanov"));
        CHECK(db.exists("masha_medvedeva"));
    }
    TEST_FIXTURE(ValidBase, Passwords) {
        ClientDatabase db(FILE_NAME);
        db.load();
        CHECK_EQUAL(db.getPassword("ibst128"), "SupErP@$$w0rd");
        CHECK_EQUAL(db.getPassword("valera_ivanov"), "ow8ahra8Uv");
        CHECK_EQUAL(db.getPassword("masha_medvedeva"), "EekohH3she");
    }
    TEST_FIXTURE(ValidBase, UnknownLogin) {
        ClientDatabase db(FILE_NAME);
        db.load();
        CHECK(!db.exists("nobody"));
        CHECK_EQUAL(db.getPassword("nobody"), "");
    }
    TEST_FIXTURE(ValidBase, LoginIsCaseSensitive) {
        ClientDatabase db(FILE_NAME);
        db.load();
        CHECK(!db.exists("IBST128"));
    }
    TEST_FIXTURE(ValidBase, ReloadKeepsData) {
        ClientDatabase db(FILE_NAME);
        db.load();
        db.load();
        CHECK(db.exists("ibst128"));
    }
    TEST_FIXTURE(ColonInPasswordBase, ColonInPassword) {
        ClientDatabase db(FILE_NAME);
        db.load();
        CHECK_EQUAL(db.getPassword("user"), "pa:ss");
    }
    TEST_FIXTURE(CrlfAndBlankBase, CrlfAndBlankLines) {
        ClientDatabase db(FILE_NAME);
        db.load();
        CHECK_EQUAL(db.getPassword("a"), "1");
        CHECK_EQUAL(db.getPassword("b"), "2");
    }
    TEST_FIXTURE(EmptyPasswordBase, EmptyPassword) {
        ClientDatabase db(FILE_NAME);
        db.load();
        CHECK(db.exists("a"));
        CHECK_EQUAL(db.getPassword("a"), "");
    }
    TEST_FIXTURE(NoColonBase, LineWithoutColon) {
        ClientDatabase db(FILE_NAME);
        CHECK_THROW(db.load(), ConfigError);
    }
    TEST_FIXTURE(EmptyLoginBase, EmptyLogin) {
        ClientDatabase db(FILE_NAME);
        CHECK_THROW(db.load(), ConfigError);
    }
}

// ======================= Вычислитель (Calculator) =======================

SUITE(CalculatorTest)
{
    TEST(EmptyVector) {
        CHECK_EQUAL(Calculator::sumOfSquares({}), 0);
    }
    TEST(SingleValue) {
        CHECK_EQUAL(Calculator::sumOfSquares({5}), 25);
    }
    TEST(PositiveValues) {
        CHECK_EQUAL(Calculator::sumOfSquares({1, 2, 3}), 14);
    }
    TEST(MixedSigns) {
        CHECK_EQUAL(Calculator::sumOfSquares({-4, 5}), 41);
    }
    TEST(MaxWithoutOverflow) {
        CHECK_EQUAL(Calculator::sumOfSquares({181}), 32761);
    }
    TEST(FirstOverflow) {
        CHECK_EQUAL(Calculator::sumOfSquares({182}), 32767);
    }
    TEST(OverflowBySum) {
        CHECK_EQUAL(Calculator::sumOfSquares({200, 200}), 32767);
    }
    TEST(MaxInt16) {
        CHECK_EQUAL(Calculator::sumOfSquares({32767}), 32767);
    }
    TEST(MinInt16) {
        CHECK_EQUAL(Calculator::sumOfSquares({-32768}), 32767);
    }
    TEST(ExactlyMax) {
        CHECK_EQUAL(Calculator::sumOfSquares({181, 1, 1, 1, 1, 1, 1}), 32767);
    }
    TEST(ManyZeros) {
        CHECK_EQUAL(Calculator::sumOfSquares(std::vector<int16_t>(100000, 0)), 0);
    }
    TEST(ManyOnesNoOverflow) {
        CHECK_EQUAL(Calculator::sumOfSquares(std::vector<int16_t>(5000, 1)), 5000);
    }
    TEST(ManyOnesOverflow) {
        CHECK_EQUAL(Calculator::sumOfSquares(std::vector<int16_t>(40000, 1)), 32767);
    }
    TEST(AccumulateInParts) {
        int16_t a[] = {10, 20};
        int16_t b[] = {30, 40};
        Calculator c;
        c.add(a, 2);
        c.add(b, 2);
        CHECK_EQUAL(c.result(), 3000);
    }
    TEST(AccumulateOverflowInParts) {
        int16_t a[] = {150};
        Calculator c;
        c.add(a, 1);
        c.add(a, 1);
        CHECK_EQUAL(c.result(), 32767);
    }
}

// ======================= Журнал (Logger) =======================

SUITE(LoggerTest)
{
    TEST_FIXTURE(FileCleanup, CriticalRecord) {
        Logger log(FILE_NAME);
        log.log("disk failure", true);
        auto lines = readLines();
        CHECK_EQUAL(lines.size(), 1u);
        CHECK(lines[0].find("[CRITICAL] disk failure") != std::string::npos);
    }
    TEST_FIXTURE(FileCleanup, NonCriticalRecord) {
        Logger log(FILE_NAME);
        log.log("bad login", false);
        auto lines = readLines();
        CHECK_EQUAL(lines.size(), 1u);
        CHECK(lines[0].find("[ERROR] bad login") != std::string::npos);
    }
    TEST_FIXTURE(FileCleanup, DateAndTimeFormat) {
        Logger log(FILE_NAME);
        log.log("x", false);
        auto lines = readLines();
        CHECK_EQUAL(lines.size(), 1u);
        const std::string& s = lines[0];
        CHECK(s.size() > 19);
        CHECK(s[4] == '-' && s[7] == '-' && s[10] == ' ' && s[13] == ':' && s[16] == ':');
    }
    TEST_FIXTURE(FileCleanup, RecordsAreAppended) {
        Logger log(FILE_NAME);
        log.log("first", false);
        log.log("second", true);
        CHECK_EQUAL(readLines().size(), 2u);
    }
    TEST_FIXTURE(FileCleanup, NewlineInMessage) {
        Logger log(FILE_NAME);
        log.log("line1\nline2", false);
        CHECK_EQUAL(readLines().size(), 1u);
    }
    TEST(UnavailableLogFileDoesNotThrow) {
        Logger log("/nonexistent_dir/vcalc.log");
        bool thrown = false;
        try {
            log.log("message", false);
        } catch (...) {
            thrown = true;
        }
        CHECK(!thrown);
    }
}

// ======================= Аутентификация (AuthManager) =======================
// ---- AUTH ----
SUITE(AuthTest)
{
    TEST(SaltLength) {
        CHECK_EQUAL(AuthManager::generateSalt().size(), 16u);
    }
    TEST(SaltIsUppercaseHex) {
        for (int i = 0; i < 200; ++i) {
            std::string s = AuthManager::generateSalt();
            CHECK_EQUAL(s.size(), 16u);
            CHECK(s.find_first_not_of("0123456789ABCDEF") == std::string::npos);
        }
    }
    TEST(SaltsDiffer) {
        CHECK(AuthManager::generateSalt() != AuthManager::generateSalt());
    }
    TEST(ManySaltsUnique) {
        std::set<std::string> salts;
        for (int i = 0; i < 100; ++i)
            salts.insert(AuthManager::generateSalt());
        CHECK_EQUAL(salts.size(), 100u);
    }
    // ожидаемые значения получены командой:
    // echo -n '0123456789ABCDEF''SupErP@$$w0rd' | openssl sha224 | tr a-z A-Z
    TEST(HashFixedValue1) {
        CHECK_EQUAL(AuthManager::computeHash("0123456789ABCDEF", "SupErP@$$w0rd"),
                    "238CADB781087B14DC087EBF2CF73AE5899ABD47F73432087982E96A");
    }
    TEST(HashFixedValue2) {
        CHECK_EQUAL(AuthManager::computeHash("0000000000000000", "pass"),
                    "19C0138EA6D5B29E19BBE634E8C9ADA9F5EAFFA3499C3E68FB51382C");
    }
    TEST(HashEmptyPassword) {
        CHECK_EQUAL(AuthManager::computeHash("FFFFFFFFFFFFFFFF", ""),
                    "A592FE30A9058296D9479274A4D4CDBBA3357DC72678EC29E3BCF372");
    }
    TEST(HashLength) {
        CHECK_EQUAL(AuthManager::computeHash("0123456789ABCDEF", "x").size(), 56u);
    }
    TEST(VerifyCorrect) {
        CHECK(AuthManager::verify("0123456789ABCDEF", "SupErP@$$w0rd",
              "238CADB781087B14DC087EBF2CF73AE5899ABD47F73432087982E96A"));
    }
    TEST(VerifyLowercaseHash) {
        CHECK(AuthManager::verify("0123456789ABCDEF", "SupErP@$$w0rd",
              "238cadb781087b14dc087ebf2cf73ae5899abd47f73432087982e96a"));
    }
    TEST(VerifyWrongPassword) {
        CHECK(!AuthManager::verify("0123456789ABCDEF", "wrong",
              "238CADB781087B14DC087EBF2CF73AE5899ABD47F73432087982E96A"));
    }
    TEST(VerifyWrongSalt) {
        CHECK(!AuthManager::verify("FEDCBA9876543210", "SupErP@$$w0rd",
              "238CADB781087B14DC087EBF2CF73AE5899ABD47F73432087982E96A"));
    }
    TEST(VerifyTruncatedHash) {
        CHECK(!AuthManager::verify("0123456789ABCDEF", "SupErP@$$w0rd",
              "238CADB781087B14DC087EBF2CF73AE5899ABD47F7343208798"));
    }
    TEST(VerifyEmptyHash) {
        CHECK(!AuthManager::verify("0123456789ABCDEF", "SupErP@$$w0rd", ""));
    }
    TEST(VerifyHashWithTail) {
        CHECK(!AuthManager::verify("0123456789ABCDEF", "SupErP@$$w0rd",
              "238CADB781087B14DC087EBF2CF73AE5899ABD47F73432087982E96A00"));
    }
}
// ---- END AUTH ----

int main()
{
    return UnitTest::RunAllTests();
}
