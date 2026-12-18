# Сборка сервера vcalc и модульных тестов
# Требуются: g++ (C++17), libcrypto++-dev, libunittest++-dev (для тестов)

CXX      = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -O2

COMMON   = config_parser.cpp logger.cpp client_database.cpp auth_manager.cpp calculator.cpp

all: vcalc

vcalc: main.cpp server.cpp $(COMMON)
	$(CXX) $(CXXFLAGS) -o $@ main.cpp server.cpp $(COMMON) -lcryptopp

tests: tests.cpp $(COMMON)
	$(CXX) $(CXXFLAGS) -o $@ tests.cpp $(COMMON) -lUnitTest++ -lcryptopp

check: tests
	./tests

doc:
	doxygen Doxyfile

clean:
	rm -f vcalc tests test_file.tmp
	rm -rf doc

.PHONY: all check doc clean
