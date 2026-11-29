/**
 * @file Random.h
 * @brief Small deterministic random number generator (SplitMix64).
 *
 * Why not std::mt19937 + std::uniform_int_distribution? The C++ standard does
 * not pin down how the distribution classes turn raw bits into numbers, so
 * the same seed can give different mazes with g++, clang and Visual Studio.
 * Our own generator guarantees that "seed 2026" is the same maze on every
 * machine, which the tests and the demo rely on.
 */
#ifndef RANDOM_H
#define RANDOM_H

#include <cstdint>

class Random {
public:
    explicit Random(std::uint64_t seed) : state_(seed) {}

    /** Next 64 random bits (SplitMix64). */
    std::uint64_t next() {
        std::uint64_t z = (state_ += 0x9E3779B97F4A7C15ULL);
        z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
        z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
        return z ^ (z >> 31);
    }

    /** Uniform integer in [0, bound). `bound` must be positive. */
    int nextInt(int bound) {
        return static_cast<int>(next() % static_cast<std::uint64_t>(bound));
    }

    /** Uniform double in [0, 1), built from the top 53 bits. */
    double nextDouble() {
        return static_cast<double>(next() >> 11) * (1.0 / 9007199254740992.0);
    }

private:
    std::uint64_t state_;
};

#endif  // RANDOM_H
