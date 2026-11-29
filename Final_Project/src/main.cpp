/**
 * @file main.cpp
 * @brief Entry point: reads command-line options, then starts the menu (or the benchmark).
 *
 *   maze_runner                      interactive menu
 *   maze_runner --seed 42 --rows 15  start with a different maze
 *   maze_runner --no-color           plain text (for consoles without ANSI colors)
 *   maze_runner --benchmark          run the full benchmark and exit
 */
#include <cstdint>
#include <iostream>
#include <string>

#include "bench/Benchmark.h"
#include "ui/App.h"
#include "ui/Terminal.h"

namespace {

void printUsage() {
    std::cout << "Maze Runner - CSC 300 Data Structures final project\n\n"
                 "Usage: maze_runner [options]\n"
                 "  --rows N        maze rows, 2-25 (default 12)\n"
                 "  --cols N        maze columns, 2-40 (default 19)\n"
                 "  --seed N        random seed; the same seed always gives the same maze (default 6104)\n"
                 "  --loops P       percent of leftover walls knocked down, 0-100 (default 10)\n"
                 "  --terrain P     percent of cells that are mud or water, 0-60 (default 15)\n"
                 "  --speed N       animation: 0 instant, 1 fast, 2 normal, 3 slow (default 2)\n"
                 "  --no-color      plain ASCII output\n"
                 "  --benchmark     run the full benchmark, save benchmark_results.csv, and exit\n"
                 "  --help          show this help\n";
}

/** Reads the number after an option like --rows. Returns false if it is missing or not a number. */
bool readNumber(int argc, char** argv, int& index, long long& out) {
    if (index + 1 >= argc) return false;
    std::string text = argv[++index];
    if (text.empty() || text.size() > 12) return false;
    long long value = 0;
    for (char ch : text) {
        if (ch < '0' || ch > '9') return false;
        value = value * 10 + (ch - '0');
    }
    out = value;
    return true;
}

}  // namespace

int main(int argc, char** argv) {
    Settings settings;
    bool runBenchmark = false;

    for (int i = 1; i < argc; ++i) {
        std::string option = argv[i];
        long long value = 0;
        bool ok = true;
        if (option == "--help" || option == "-h") {
            printUsage();
            return 0;
        } else if (option == "--no-color") {
            settings.color = false;
        } else if (option == "--benchmark") {
            runBenchmark = true;
        } else if (option == "--rows") {
            ok = readNumber(argc, argv, i, value);
            settings.rows = static_cast<int>(value);
        } else if (option == "--cols") {
            ok = readNumber(argc, argv, i, value);
            settings.cols = static_cast<int>(value);
        } else if (option == "--seed") {
            ok = readNumber(argc, argv, i, value);
            settings.seed = static_cast<std::uint64_t>(value);
        } else if (option == "--loops") {
            ok = readNumber(argc, argv, i, value);
            settings.loopPercent = static_cast<int>(value);
        } else if (option == "--terrain") {
            ok = readNumber(argc, argv, i, value);
            settings.terrainPercent = static_cast<int>(value);
        } else if (option == "--speed") {
            ok = readNumber(argc, argv, i, value);
            settings.speed = static_cast<int>(value);
        } else {
            std::cerr << "Unknown option: " << option << "\n\n";
            printUsage();
            return 1;
        }
        if (!ok) {
            std::cerr << "Option " << option << " needs a whole number after it.\n";
            return 1;
        }
    }

    if (runBenchmark) {
        benchmark::Config config;
        config.quick = false;
        benchmark::runAll(std::cout, config);
        return 0;
    }

    App app(settings);
    return app.run();
}
