/**
 * @file Pathfinder.h
 * @brief The five search algorithms and the result/statistics they report.
 *
 * All five follow the same loop and differ only in the FRONTIER, the data
 * structure holding cells that were discovered but not yet expanded:
 *
 *   while the frontier is not empty:
 *       take a cell out of the frontier            <- which one? depends on the structure
 *       if it is the goal: stop
 *       put its unvisited neighbors into the frontier
 *
 *   Algorithm          Frontier                 Takes out next              Finds
 *   ----------------   ----------------------   -------------------------   ---------------------
 *   BFS                Queue                    oldest discovered cell      fewest STEPS
 *   DFS                Stack                    newest discovered cell      some route (not short)
 *   Dijkstra           Min-heap on g            cheapest cell so far        lowest COST
 *   A*                 Min-heap on g + h        best cost + estimate        lowest COST, fewer cells
 *   Greedy best-first  Min-heap on h            closest-looking cell        fast, not optimal
 *
 *   g = cost from the start so far, h = heuristic estimate of the cost left.
 *
 * Every algorithm records where each cell was reached from in a HashMap
 * (cameFrom). Following those links back from the goal, through a Stack,
 * gives the route from start to goal.
 */
#ifndef PATHFINDER_H
#define PATHFINDER_H

#include "ds/DynamicArray.h"
#include "ds/Graph.h"

class Maze;

namespace pathfinding {

enum class Algorithm { BFS, DFS, Dijkstra, AStar, Greedy };
constexpr int ALGORITHM_COUNT = 5;

Algorithm algorithmAt(int index);        // 0..4 in the order above
const char* algorithmName(Algorithm a);   // "Breadth-First Search"
const char* shortName(Algorithm a);       // "BFS"
const char* frontierName(Algorithm a);    // "Queue", "Stack" or "Min-Heap"

/** Estimates the cost still needed to reach the goal. Must never overestimate. */
class Heuristic {
public:
    virtual ~Heuristic() = default;
    virtual int estimate(int vertex) const = 0;
};

/** h = 0 everywhere. A* with this heuristic is exactly Dijkstra's algorithm. */
class ZeroHeuristic : public Heuristic {
public:
    int estimate(int) const override { return 0; }
};

/**
 * Grid distance to the goal, |row - goalRow| + |col - goalCol|, times the
 * cheapest possible step. Every move changes the row or the column by one and
 * costs at least `minStepCost`, so this never overestimates (admissible), and
 * it changes by at most one step's cost per move (consistent).
 */
class ManhattanHeuristic : public Heuristic {
public:
    ManhattanHeuristic(int cols, int goal, int minStepCost = 1);
    int estimate(int vertex) const override;

private:
    int cols_;
    int goalRow_;
    int goalCol_;
    int minStepCost_;
};

/** What happened at one step of a search (used to replay it as an animation). */
enum class EventType : unsigned char { Discover, Expand };

struct SearchEvent {
    EventType type = EventType::Discover;
    int cell = -1;
    int parent = -1;    // the cell it was reached from
    int snapshot = -1;  // index into SearchResult::snapshots, or -1
};

/** One item of a frontier as trace mode prints it. */
struct FrontierEntry {
    int cell = -1;
    int priority = -1;  // f for A*/Dijkstra, h for Greedy, -1 for BFS/DFS
};

/** The frontier's full contents right after a cell was expanded (trace mode only). */
struct Snapshot {
    int expanded = -1;  // the cell that was just expanded
    int g = 0;          // its cost from the start
    int h = -1;         // its heuristic estimate (-1 if the algorithm has none)
    DynamicArray<FrontierEntry> frontier;  // queue front->back, stack top->bottom, heap in array order
    int mapEntries = 0;                    // entries in the cameFrom hash map
};

struct SearchOptions {
    bool recordEvents = false;     // keep every Discover/Expand event for the animation
    bool recordSnapshots = false;  // also copy the frontier after each expansion (small mazes only)
};

struct SearchResult {
    Algorithm algorithm = Algorithm::BFS;
    bool found = false;
    DynamicArray<int> path;   // start ... goal, empty if no route exists
    int pathCost = 0;         // sum of the edge weights along the path
    int pathSteps = 0;        // number of moves (path length - 1)
    int nodesExpanded = 0;    // cells taken out of the frontier and expanded
    int frontierPushes = 0;   // insertions into the frontier
    int peakFrontier = 0;     // largest size the frontier reached
    double elapsedMs = 0.0;   // time spent searching
    DynamicArray<SearchEvent> events;
    DynamicArray<Snapshot> snapshots;
};

// ---- The algorithms. Each throws std::out_of_range if start or goal is not a vertex. ----

SearchResult breadthFirst(const Graph& graph, int start, int goal,
                          const SearchOptions& options = SearchOptions());
SearchResult depthFirst(const Graph& graph, int start, int goal,
                        const SearchOptions& options = SearchOptions());
SearchResult dijkstra(const Graph& graph, int start, int goal,
                      const SearchOptions& options = SearchOptions());
SearchResult aStar(const Graph& graph, int start, int goal, const Heuristic& heuristic,
                   const SearchOptions& options = SearchOptions());
SearchResult greedyBestFirst(const Graph& graph, int start, int goal, const Heuristic& heuristic,
                             const SearchOptions& options = SearchOptions());

/** Runs `algorithm` on a maze, supplying the Manhattan heuristic where one is needed. */
SearchResult solve(const Maze& maze, Algorithm algorithm, int start, int goal,
                   const SearchOptions& options = SearchOptions());

/** Same, from the maze's start to its goal. */
SearchResult solve(const Maze& maze, Algorithm algorithm,
                   const SearchOptions& options = SearchOptions());

/** Sum of the edge weights along `path`, or -1 if some step is not an edge. */
int pathCost(const Graph& graph, const DynamicArray<int>& path);

/** True if `path` runs from start to goal and every step is an edge of the graph. */
bool isValidPath(const Graph& graph, const DynamicArray<int>& path, int start, int goal);

}  // namespace pathfinding

#endif  // PATHFINDER_H
