/**
 * @file Stopwatch.h
 * @brief Measures elapsed wall-clock time with std::chrono::steady_clock.
 */
#ifndef STOPWATCH_H
#define STOPWATCH_H

#include <chrono>

class Stopwatch {
public:
    Stopwatch() : start_(std::chrono::steady_clock::now()) {}

    void restart() { start_ = std::chrono::steady_clock::now(); }

    /** Milliseconds since construction or the last restart(). */
    double elapsedMs() const {
        std::chrono::duration<double, std::milli> d = std::chrono::steady_clock::now() - start_;
        return d.count();
    }

private:
    std::chrono::steady_clock::time_point start_;
};

#endif  // STOPWATCH_H
