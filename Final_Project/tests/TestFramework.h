/**
 * @file TestFramework.h
 * @brief A tiny unit-test framework (no external libraries needed).
 *
 *   TEST(name) { CHECK(condition); CHECK_EQ(actual, expected); CHECK_THROWS(expr, Type); }
 *
 * Every TEST registers itself before main() runs; test_main.cpp runs them all
 * and prints PASS/FAIL for each. Tests are stored in a plain fixed-size array,
 * so even the test runner uses no standard-library containers.
 */
#ifndef TEST_FRAMEWORK_H
#define TEST_FRAMEWORK_H

#include <sstream>
#include <string>

namespace minitest {

using TestFunction = void (*)();

struct TestCase {
    const char* name;
    TestFunction function;
};

/** Adds a test to the registry (called by the TEST macro before main runs). */
void registerTest(const char* name, TestFunction function);

/** Records one failed check in the test that is currently running. */
void reportFailure(const char* file, int line, const std::string& message);

struct Registrar {
    Registrar(const char* name, TestFunction function) { registerTest(name, function); }
};

template <typename T>
std::string describe(const T& value) {
    std::ostringstream s;
    s << value;
    return s.str();
}

inline std::string describe(bool value) { return value ? "true" : "false"; }

}  // namespace minitest

#define TEST(name)                                                         \
    static void name();                                                    \
    static ::minitest::Registrar name##_registrar(#name, name);            \
    static void name()

#define CHECK(condition)                                                                  \
    do {                                                                                  \
        if (!(condition)) ::minitest::reportFailure(__FILE__, __LINE__, "CHECK(" #condition ")"); \
    } while (0)

#define CHECK_EQ(actual, expected)                                                         \
    do {                                                                                   \
        const auto checkActual_ = (actual);                                                \
        const auto checkExpected_ = (expected);                                            \
        if (!(checkActual_ == checkExpected_)) {                                           \
            ::minitest::reportFailure(__FILE__, __LINE__,                                  \
                                      "CHECK_EQ(" #actual ", " #expected "): got " +       \
                                          ::minitest::describe(checkActual_) + ", expected " + \
                                          ::minitest::describe(checkExpected_));           \
        }                                                                                  \
    } while (0)

#define CHECK_THROWS(expression, ExceptionType)                                                    \
    do {                                                                                           \
        bool threwExpected_ = false;                                                               \
        try {                                                                                      \
            (void)(expression);                                                                    \
        } catch (const ExceptionType&) {                                                           \
            threwExpected_ = true;                                                                 \
        } catch (...) {                                                                            \
        }                                                                                          \
        if (!threwExpected_)                                                                       \
            ::minitest::reportFailure(__FILE__, __LINE__, #expression " did not throw " #ExceptionType); \
    } while (0)

#endif  // TEST_FRAMEWORK_H
