/**
 * @file Benchmark.cpp
 * @brief The four experiments described in Benchmark.h.
 *
 * Timing notes: each data-structure measurement is repeated and the fastest
 * run is kept (the minimum is the least disturbed by other programs). A
 * running checksum of every value read back is printed at the end so the
 * compiler cannot optimize the measured work away.
 */
#include "bench/Benchmark.h"

#include <cstdint>
#include <fstream>
#include <initializer_list>
#include <iomanip>
#include <sstream>

#include "core/Maze.h"
#include "core/Pathfinder.h"
#include "core/Random.h"
#include "core/Stopwatch.h"
#include "ds/DynamicArray.h"
#include "ds/HashMap.h"
#include "ds/MinHeap.h"
#include "ds/Queue.h"
#include "ds/Stack.h"

namespace benchmark {

namespace {

using pathfinding::Algorithm;
using pathfinding::SearchResult;

std::uint64_t g_checksum = 0;  // keeps measured results "used"

/** One CSV row. Columns that do not apply to an experiment are left empty. */
struct CsvRow {
    std::string experiment, variant, name;
    long long n = 0;
    double timeMs = -1, nsPerOp = -1, expanded = -1, pathCost = -1, pathSteps = -1, peakFrontier = -1;
    long long longestChain = -1;
};

std::string field(double value, int decimals) {
    if (value < 0) return "";
    std::ostringstream s;
    s << std::fixed << std::setprecision(decimals) << value;
    return s.str();
}

void writeCsvRow(std::ofstream& csv, const CsvRow& r) {
    if (!csv) return;
    csv << r.experiment << ',' << r.variant << ',' << r.n << ',' << r.name << ','
        << field(r.timeMs, 4) << ',' << field(r.nsPerOp, 2) << ',' << field(r.expanded, 1) << ','
        << field(r.pathCost, 1) << ',' << field(r.pathSteps, 1) << ',' << field(r.peakFrontier, 1) << ','
        << (r.longestChain < 0 ? std::string() : std::to_string(r.longestChain)) << '\n';
}

// ---------------------------------------------------------------------------
// Experiments 1 and 2: the five algorithms on growing grids
// ---------------------------------------------------------------------------

void searchExperiment(std::ostream& out, std::ofstream& csv, const char* name, const char* variant,
                      double loopFraction, const DynamicArray<int>& sides, int seedsPerSize) {
    out << "\n" << name << "\n";
    out << "  Average of " << seedsPerSize << " random grids per size. 'Expanded' = cells taken out of\n"
        << "  the frontier; cost = total terrain cost of the route found.\n\n";
    out << "  " << std::left << std::setw(11) << "Size" << std::setw(10) << "Algorithm" << std::right
        << std::setw(11) << "Time (ms)" << std::setw(12) << "Expanded" << std::setw(9) << "% cells"
        << std::setw(11) << "Path cost" << std::setw(8) << "Steps" << std::setw(12) << "Peak front."
        << "\n";

    for (int side : sides) {
        // Average over several mazes of the same size.
        double time[pathfinding::ALGORITHM_COUNT] = {0, 0, 0, 0, 0};
        double expanded[pathfinding::ALGORITHM_COUNT] = {0, 0, 0, 0, 0};
        double cost[pathfinding::ALGORITHM_COUNT] = {0, 0, 0, 0, 0};
        double steps[pathfinding::ALGORITHM_COUNT] = {0, 0, 0, 0, 0};
        double peak[pathfinding::ALGORITHM_COUNT] = {0, 0, 0, 0, 0};

        for (int s = 0; s < seedsPerSize; ++s) {
            MazeOptions options;
            options.rows = side;
            options.cols = side;
            options.seed = 1000 + static_cast<std::uint64_t>(s);
            options.loopFraction = loopFraction;
            options.terrainFraction = 0.15;
            Maze maze = Maze::generate(options);
            for (int a = 0; a < pathfinding::ALGORITHM_COUNT; ++a) {
                SearchResult r = pathfinding::solve(maze, pathfinding::algorithmAt(a));
                time[a] += r.elapsedMs;
                expanded[a] += r.nodesExpanded;
                cost[a] += r.pathCost;
                steps[a] += r.pathSteps;
                peak[a] += r.peakFrontier;
                g_checksum += static_cast<std::uint64_t>(r.pathCost);
            }
        }

        std::string sizeLabel = std::to_string(side) + "x" + std::to_string(side);
        double cells = static_cast<double>(side) * side;
        for (int a = 0; a < pathfinding::ALGORITHM_COUNT; ++a) {
            Algorithm algorithm = pathfinding::algorithmAt(a);
            double k = seedsPerSize;
            out << "  " << std::left << std::setw(11) << (a == 0 ? sizeLabel : "") << std::setw(10)
                << pathfinding::shortName(algorithm) << std::right << std::fixed << std::setprecision(3)
                << std::setw(11) << time[a] / k << std::setprecision(0) << std::setw(12) << expanded[a] / k
                << std::setw(8) << std::setprecision(1) << 100.0 * expanded[a] / k / cells << "%"
                << std::setprecision(0) << std::setw(11) << cost[a] / k << std::setw(8) << steps[a] / k
                << std::setw(12) << peak[a] / k << "\n";

            CsvRow row;
            row.experiment = "search";
            row.variant = variant;
            row.n = static_cast<long long>(cells);
            row.name = pathfinding::shortName(algorithm);
            row.timeMs = time[a] / k;
            row.expanded = expanded[a] / k;
            row.pathCost = cost[a] / k;
            row.pathSteps = steps[a] / k;
            row.peakFrontier = peak[a] / k;
            writeCsvRow(csv, row);
        }
        out << "\n";
    }
}

// ---------------------------------------------------------------------------
// Experiment 3: time per operation for each data structure
// ---------------------------------------------------------------------------

/** Runs `work` `repeats` times and returns the fastest time in milliseconds. */
template <typename Work>
double fastestOf(int repeats, Work work) {
    double best = -1;
    for (int i = 0; i < repeats; ++i) {
        Stopwatch timer;
        work();
        double ms = timer.elapsedMs();
        if (best < 0 || ms < best) best = ms;
    }
    return best;
}

void structureExperiment(std::ostream& out, std::ofstream& csv, const DynamicArray<int>& sizes) {
    out << "\nEXPERIMENT 3: time per operation as n grows (nanoseconds; fastest of 3 runs)\n";
    out << "  O(1) operations should stay roughly flat; the heap's O(log n) should creep up.\n\n";
    out << "  " << std::left << std::setw(36) << "Operation (n of each)";
    for (int n : sizes) out << std::right << std::setw(12) << ("n=" + std::to_string(n));
    out << "\n";

    struct Row {
        const char* label;
        const char* key;
        int opsPerElement;  // operations performed per element (e.g. push AND pop = 2)
    };
    const Row rows[5] = {
        {"DynamicArray push_back", "DynamicArray push_back", 1},
        {"Stack push + pop", "Stack push+pop", 2},
        {"Queue enqueue + dequeue", "Queue enqueue+dequeue", 2},
        {"MinHeap push + pop (random keys)", "MinHeap push+pop", 2},
        {"HashMap put + find (random keys)", "HashMap put+find", 2},
    };

    for (int which = 0; which < 5; ++which) {
        out << "  " << std::left << std::setw(36) << rows[which].label;
        for (int n : sizes) {
            // Random keys are generated before timing starts.
            DynamicArray<int> keys(static_cast<std::size_t>(n));
            Random rng(42);
            for (int i = 0; i < n; ++i) keys[static_cast<std::size_t>(i)] = static_cast<int>(rng.next() >> 33);

            double ms = fastestOf(3, [&]() {
                switch (which) {
                    case 0: {
                        DynamicArray<int> a;
                        for (int i = 0; i < n; ++i) a.push_back(i);
                        g_checksum += a.back();
                        break;
                    }
                    case 1: {
                        Stack<int> s;
                        for (int i = 0; i < n; ++i) s.push(i);
                        while (!s.empty()) g_checksum += static_cast<std::uint64_t>(s.pop());
                        break;
                    }
                    case 2: {
                        Queue<int> q;
                        for (int i = 0; i < n; ++i) q.enqueue(i);
                        while (!q.empty()) g_checksum += static_cast<std::uint64_t>(q.dequeue());
                        break;
                    }
                    case 3: {
                        MinHeap<int> h;
                        for (int i = 0; i < n; ++i) h.push(keys[static_cast<std::size_t>(i)]);
                        while (!h.empty()) g_checksum += static_cast<std::uint64_t>(h.pop());
                        break;
                    }
                    default: {
                        HashMap<int, int> m;
                        for (int i = 0; i < n; ++i) m.put(keys[static_cast<std::size_t>(i)], i);
                        for (int i = 0; i < n; ++i) {
                            const int* v = m.find(keys[static_cast<std::size_t>(i)]);
                            if (v != nullptr) g_checksum += static_cast<std::uint64_t>(*v);
                        }
                        break;
                    }
                }
            });
            double nsPerOp = ms * 1e6 / (static_cast<double>(n) * rows[which].opsPerElement);
            out << std::right << std::fixed << std::setprecision(1) << std::setw(12) << nsPerOp;

            CsvRow row;
            row.experiment = "structures";
            row.variant = "time per op";
            row.n = n;
            row.name = rows[which].key;
            row.timeMs = ms;
            row.nsPerOp = nsPerOp;
            writeCsvRow(csv, row);
        }
        out << "\n";
    }
}

// ---------------------------------------------------------------------------
// Experiment 4: hash table under attack
// ---------------------------------------------------------------------------

template <typename Hasher>
void attackRun(int n, double& ms, std::size_t& longestChain) {
    ms = fastestOf(2, [&]() {
        HashMap<int, int, Hasher> map;
        // i * 65536: the low 16 bits of every key are zero. With hash(k) = k and a
        // power-of-two table of up to 65,536 buckets, every key lands in bucket 0.
        for (int i = 0; i < n; ++i) map.put(i << 16, i);
        for (int i = 0; i < n; ++i) {
            const int* v = map.find(i << 16);
            if (v != nullptr) g_checksum += static_cast<std::uint64_t>(*v);
        }
        longestChain = map.longestChain();
    });
}

void attackExperiment(std::ostream& out, std::ofstream& csv, const DynamicArray<int>& sizes) {
    out << "\nEXPERIMENT 4: hash map under attack (keys 0, 65536, 131072, ... all share their low bits)\n";
    out << "  Inserting n keys and then finding each one.\n\n";
    out << "  " << std::left << std::setw(8) << "n" << std::right << std::setw(20) << "Mixing hash (ms)"
        << std::setw(15) << "longest chain" << std::setw(22) << "Identity hash (ms)" << std::setw(15)
        << "longest chain" << std::setw(11) << "slowdown" << "\n";

    for (int n : sizes) {
        double goodMs = 0, badMs = 0;
        std::size_t goodChain = 0, badChain = 0;
        attackRun<Hash<int>>(n, goodMs, goodChain);
        attackRun<IdentityHash>(n, badMs, badChain);
        out << "  " << std::left << std::setw(8) << n << std::right << std::fixed << std::setprecision(3)
            << std::setw(20) << goodMs << std::setw(15) << goodChain << std::setw(22) << badMs
            << std::setw(15) << badChain << std::setprecision(0) << std::setw(10)
            << (goodMs > 0 ? badMs / goodMs : 0) << "x\n";

        CsvRow good;
        good.experiment = "hash attack";
        good.variant = "mixing hash";
        good.n = n;
        good.name = "Hash<int>";
        good.timeMs = goodMs;
        good.longestChain = static_cast<long long>(goodChain);
        writeCsvRow(csv, good);

        CsvRow bad = good;
        bad.variant = "identity hash";
        bad.name = "IdentityHash";
        bad.timeMs = badMs;
        bad.longestChain = static_cast<long long>(badChain);
        writeCsvRow(csv, bad);
    }
    out << "\n  With the identity hash every key sits in one chain, so each insert walks the\n"
           "  whole chain (it must check for a duplicate): O(n) per operation, O(n^2) in total.\n"
           "  Doubling n roughly quadruples the time. The mixing hash keeps chains short.\n";
}

// ---------------------------------------------------------------------------
// Experiment 5: the alternative we did not choose, a flat array for cameFrom
// ---------------------------------------------------------------------------

/** Walks the parent links back from the goal (what buildPath does, minus the stack). */
int routeLength(const DynamicArray<int>& cameFrom, int start, int goal) {
    if (cameFrom[static_cast<std::size_t>(goal)] == -1) return -1;
    int steps = 0;
    for (int cell = goal; cell != start; cell = cameFrom[static_cast<std::size_t>(cell)]) ++steps;
    return steps;
}

/** BFS exactly like pathfinding::breadthFirst, but cameFrom is an array with one slot per cell. */
int bfsWithArray(const Graph& graph, int start, int goal) {
    DynamicArray<int> cameFrom(static_cast<std::size_t>(graph.vertexCount()), -1);  // O(V) before we even start
    Queue<int> frontier;
    cameFrom[static_cast<std::size_t>(start)] = start;
    frontier.enqueue(start);
    while (!frontier.empty()) {
        int current = frontier.dequeue();
        if (current == goal) break;
        for (const Edge& edge : graph.neighbors(current)) {
            if (cameFrom[static_cast<std::size_t>(edge.to)] == -1) {
                cameFrom[static_cast<std::size_t>(edge.to)] = current;
                frontier.enqueue(edge.to);
            }
        }
    }
    return routeLength(cameFrom, start, goal);
}

/** Greedy best-first like pathfinding::greedyBestFirst, but with the array. */
int greedyWithArray(const Graph& graph, int start, int goal, const pathfinding::Heuristic& heuristic) {
    struct Entry {
        int h;
        int cell;
        bool operator<(const Entry& other) const { return h != other.h ? h < other.h : cell < other.cell; }
    };
    DynamicArray<int> cameFrom(static_cast<std::size_t>(graph.vertexCount()), -1);
    MinHeap<Entry> open;
    cameFrom[static_cast<std::size_t>(start)] = start;
    open.push(Entry{heuristic.estimate(start), start});
    while (!open.empty()) {
        Entry current = open.pop();
        if (current.cell == goal) break;
        for (const Edge& edge : graph.neighbors(current.cell)) {
            if (cameFrom[static_cast<std::size_t>(edge.to)] == -1) {
                cameFrom[static_cast<std::size_t>(edge.to)] = current.cell;
                open.push(Entry{heuristic.estimate(edge.to), edge.to});
            }
        }
    }
    return routeLength(cameFrom, start, goal);
}

void bookkeepingExperiment(std::ostream& out, std::ofstream& csv, const DynamicArray<int>& sides) {
    out << "\nEXPERIMENT 5: hash map vs. flat array for the cameFrom bookkeeping (mazes, fastest of 3)\n";
    out << "  The alternative to our hash map is an array with one slot per cell. 'Cells stored' is\n"
           "  how many entries the hash map ends up holding; the array always holds every cell.\n\n";
    out << "  " << std::left << std::setw(11) << "Size" << std::setw(9) << "Search" << std::right << std::setw(14)
        << "Cells stored" << std::setw(15) << "Hash map (ms)" << std::setw(13) << "Array (ms)" << std::setw(15)
        << "hash / array" << "\n";

    for (int side : sides) {
        MazeOptions options;
        options.rows = side;
        options.cols = side;
        options.seed = 1000;
        Maze maze = Maze::generate(options);
        pathfinding::ManhattanHeuristic manhattan(maze.cols(), maze.goal());
        const Graph& graph = maze.graph();

        for (int which = 0; which < 2; ++which) {
            bool isBfs = which == 0;
            int stored = 0;
            int hashSteps = 0;
            int arraySteps = 0;
            double hashMs = fastestOf(3, [&]() {
                SearchResult r = isBfs ? pathfinding::breadthFirst(graph, maze.start(), maze.goal())
                                       : pathfinding::greedyBestFirst(graph, maze.start(), maze.goal(), manhattan);
                stored = r.frontierPushes;  // every discovered cell got one cameFrom entry
                hashSteps = r.pathSteps;
            });
            double arrayMs = fastestOf(3, [&]() {
                arraySteps = isBfs ? bfsWithArray(graph, maze.start(), maze.goal())
                                   : greedyWithArray(graph, maze.start(), maze.goal(), manhattan);
            });
            g_checksum += static_cast<std::uint64_t>(hashSteps + arraySteps);

            std::string sizeLabel = std::to_string(side) + "x" + std::to_string(side);
            out << "  " << std::left << std::setw(11) << (isBfs ? sizeLabel : "") << std::setw(9)
                << (isBfs ? "BFS" : "Greedy") << std::right << std::setw(14) << stored << std::fixed
                << std::setprecision(3) << std::setw(15) << hashMs << std::setw(13) << arrayMs
                << std::setprecision(1) << std::setw(14) << (arrayMs > 0 ? hashMs / arrayMs : 0) << "x"
                << (hashSteps == arraySteps ? "" : "  (routes differ!)") << "\n";

            CsvRow row;
            row.experiment = "bookkeeping";
            row.n = static_cast<long long>(side) * side;
            row.name = isBfs ? "BFS" : "Greedy";
            row.variant = "hash map";
            row.timeMs = hashMs;
            row.expanded = stored;
            writeCsvRow(csv, row);
            row.variant = "array";
            row.timeMs = arrayMs;
            row.expanded = static_cast<double>(side) * side;
            writeCsvRow(csv, row);
        }
    }
    out << "\n  The array wins on raw speed: no hashing, and its slots sit next to each other in\n"
           "  memory. Its cost is fixed, though: one slot for EVERY cell, allocated and cleared\n"
           "  before each search, even when Greedy only touches a few percent of the maze.\n";
}

DynamicArray<int> listOf(std::initializer_list<int> values) {
    DynamicArray<int> list;
    for (int v : values) list.push_back(v);
    return list;
}

}  // namespace

void runAll(std::ostream& out, const Config& config) {
    std::ofstream csv(config.csvPath);
    if (csv) {
        csv << "experiment,variant,n,name,time_ms,ns_per_op,nodes_expanded,path_cost,path_steps,"
               "peak_frontier,longest_chain\n";
    }

    Stopwatch total;
    DynamicArray<int> mazeSides = config.quick ? listOf({25, 50, 100, 200}) : listOf({25, 50, 100, 200, 400});
    DynamicArray<int> structureSizes =
        config.quick ? listOf({1000, 10000, 100000}) : listOf({1000, 10000, 100000, 1000000});
    DynamicArray<int> attackSizes = config.quick ? listOf({1000, 2000, 4000}) : listOf({2000, 4000, 8000, 16000});
    int seeds = config.quick ? 2 : 3;

    out << "MAZE RUNNER BENCHMARK (" << (config.quick ? "quick" : "full") << " run)\n";
    searchExperiment(out, csv, "EXPERIMENT 1: mazes (10% extra loops, 15% mud/water)", "maze", 0.10, mazeSides, seeds);
    searchExperiment(out, csv, "EXPERIMENT 2: open fields (every wall removed, 15% mud/water)", "open field", 1.0,
                     mazeSides, seeds);
    structureExperiment(out, csv, structureSizes);
    attackExperiment(out, csv, attackSizes);
    bookkeepingExperiment(out, csv, config.quick ? listOf({100, 200}) : listOf({100, 200, 400, 800}));

    out << "\nFinished in " << std::fixed << std::setprecision(1) << total.elapsedMs() / 1000.0 << " s"
        << " (checksum " << g_checksum % 1000003 << ")";
    if (csv) out << ". Results saved to " << config.csvPath;
    out << "\n";
}

}  // namespace benchmark
