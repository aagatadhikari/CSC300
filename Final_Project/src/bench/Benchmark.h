/**
 * @file Benchmark.h
 * @brief Performance experiments: how running time grows with input size.
 *
 *  1. Mazes:        every algorithm on mazes from 25 x 25 up to 400 x 400
 *  2. Open fields:  the same with every wall removed, where A*'s estimate shines
 *  3. Structures:   time per operation of each data structure as n grows
 *  4. Under attack: our hash map fed keys that all collide under a weak hash
 *
 * Results are printed as tables and saved as CSV for charts.
 */
#ifndef BENCHMARK_H
#define BENCHMARK_H

#include <ostream>
#include <string>

namespace benchmark {

struct Config {
    bool quick = true;  // smaller sizes so the in-app run takes a few seconds
    std::string csvPath = "benchmark_results.csv";
};

/** Runs every experiment, writing tables to `out` and rows to config.csvPath. */
void runAll(std::ostream& out, const Config& config);

}  // namespace benchmark

#endif  // BENCHMARK_H
