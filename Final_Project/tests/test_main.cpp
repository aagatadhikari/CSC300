/**
 * @file test_main.cpp
 * @brief Runs every registered TEST and prints a summary. Exit code 0 = all passed.
 */
#include <exception>
#include <iomanip>
#include <iostream>

#include "TestFramework.h"
#include "core/Stopwatch.h"

namespace minitest {

namespace {

const int MAX_TESTS = 256;

TestCase* registry() {
    static TestCase tests[MAX_TESTS];
    return tests;
}

int& registeredCount() {
    static int count = 0;
    return count;
}

int g_failuresInCurrentTest = 0;

}  // namespace

void registerTest(const char* name, TestFunction function) {
    if (registeredCount() < MAX_TESTS) registry()[registeredCount()++] = TestCase{name, function};
}

void reportFailure(const char* file, int line, const std::string& message) {
    ++g_failuresInCurrentTest;
    std::cout << "      " << file << ":" << line << ": " << message << "\n";
}

}  // namespace minitest

int main() {
    using namespace minitest;
    int passed = 0;
    int failed = 0;
    Stopwatch total;

    std::cout << "Running " << registeredCount() << " tests\n\n";
    for (int i = 0; i < registeredCount(); ++i) {
        const TestCase& test = registry()[i];
        g_failuresInCurrentTest = 0;
        Stopwatch timer;
        try {
            test.function();
        } catch (const std::exception& e) {
            reportFailure(test.name, 0, std::string("unexpected exception: ") + e.what());
        }
        double ms = timer.elapsedMs();
        bool ok = g_failuresInCurrentTest == 0;
        if (ok) ++passed;
        else ++failed;
        std::cout << (ok ? "  [PASS] " : "  [FAIL] ") << std::left << std::setw(56) << test.name << std::right
                  << std::fixed << std::setprecision(1) << std::setw(8) << ms << " ms\n";
    }

    std::cout << "\n" << passed << " passed, " << failed << " failed (" << std::fixed << std::setprecision(2)
              << total.elapsedMs() / 1000.0 << " s)\n";
    return failed == 0 ? 0 : 1;
}
