# Maze Runner - build file for g++ or clang++ (macOS, Linux, or Windows with MinGW/MSYS2)
#
#   make          build the program  (./maze_runner)
#   make test     build and run the unit tests
#   make bench    run the full performance benchmark
#   make clean    delete the built programs

CXX      ?= g++
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra -pedantic
CPPFLAGS += -Isrc

# Everything except main.cpp is shared by the program and the tests.
CORE_SOURCES := $(wildcard src/ds/*.cpp src/core/*.cpp src/game/*.cpp src/ui/*.cpp src/bench/*.cpp)
HEADERS      := $(wildcard src/*/*.h tests/*.h)
TEST_SOURCES := $(wildcard tests/*.cpp)

APP   := maze_runner
TESTS := run_tests

all: $(APP)

$(APP): $(CORE_SOURCES) src/main.cpp $(HEADERS)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(CORE_SOURCES) src/main.cpp -o $@

$(TESTS): $(CORE_SOURCES) $(TEST_SOURCES) $(HEADERS)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(CORE_SOURCES) $(TEST_SOURCES) -o $@

test: $(TESTS)
	./$(TESTS)

bench: $(APP)
	./$(APP) --benchmark

clean:
	rm -f $(APP) $(TESTS) $(APP).exe $(TESTS).exe

.PHONY: all test bench clean
