/**
 * @file Pathfinder.cpp
 * @brief BFS, DFS, Dijkstra, A* and Greedy best-first over our Graph.
 *
 * Complexity (V = cells, E = directed edges; in a maze E <= 4V):
 *   BFS, DFS ............ O(V + E) time
 *   Dijkstra, A* ........ O((V + E) log V) time (each relaxation is one heap push)
 *   Greedy .............. O((V + E) log V) time
 *   Memory, all five .... O(V) worst case for the hash maps and the frontier
 *
 * The hash maps hold only cells the search has actually touched, so a search
 * that finds the goal early never pays for the rest of the maze.
 */
#include "core/Pathfinder.h"

#include <stdexcept>
#include <string>
#include <utility>

#include "core/Maze.h"
#include "core/Stopwatch.h"
#include "ds/HashMap.h"
#include "ds/MinHeap.h"
#include "ds/Queue.h"
#include "ds/Stack.h"

namespace pathfinding {

// ----------------------------------------------------------------------------
// Names and the heuristic
// ----------------------------------------------------------------------------

Algorithm algorithmAt(int index) {
    switch (index) {
        case 0: return Algorithm::BFS;
        case 1: return Algorithm::DFS;
        case 2: return Algorithm::Dijkstra;
        case 3: return Algorithm::AStar;
        case 4: return Algorithm::Greedy;
        default: throw std::out_of_range("algorithmAt: index must be 0-4");
    }
}

const char* algorithmName(Algorithm a) {
    switch (a) {
        case Algorithm::BFS: return "Breadth-First Search";
        case Algorithm::DFS: return "Depth-First Search";
        case Algorithm::Dijkstra: return "Dijkstra";
        case Algorithm::AStar: return "A*";
        case Algorithm::Greedy: return "Greedy Best-First";
    }
    return "?";
}

const char* shortName(Algorithm a) {
    switch (a) {
        case Algorithm::BFS: return "BFS";
        case Algorithm::DFS: return "DFS";
        case Algorithm::Dijkstra: return "Dijkstra";
        case Algorithm::AStar: return "A*";
        case Algorithm::Greedy: return "Greedy";
    }
    return "?";
}

const char* frontierName(Algorithm a) {
    switch (a) {
        case Algorithm::BFS: return "Queue";
        case Algorithm::DFS: return "Stack";
        default: return "Min-Heap";
    }
}

ManhattanHeuristic::ManhattanHeuristic(int cols, int goal, int minStepCost)
    : cols_(cols), goalRow_(goal / cols), goalCol_(goal % cols), minStepCost_(minStepCost) {
    if (cols < 1) throw std::invalid_argument("ManhattanHeuristic: cols must be positive");
}

int ManhattanHeuristic::estimate(int vertex) const {
    int dRow = vertex / cols_ - goalRow_;
    int dCol = vertex % cols_ - goalCol_;
    if (dRow < 0) dRow = -dRow;
    if (dCol < 0) dCol = -dCol;
    return (dRow + dCol) * minStepCost_;
}

// ----------------------------------------------------------------------------
// Shared helpers
// ----------------------------------------------------------------------------
namespace {

/** One entry of the Dijkstra / A* / Greedy min-heap. */
struct HeapEntry {
    int priority = 0;  // what the heap orders by: g (Dijkstra), g + h (A*), h (Greedy)
    int h = 0;         // estimate left; breaks ties toward cells nearer the goal
    int g = 0;         // cost from the start when this entry was pushed
    int cell = -1;

    bool operator<(const HeapEntry& other) const {
        if (priority != other.priority) return priority < other.priority;
        if (h != other.h) return h < other.h;
        return cell < other.cell;  // last tie-break keeps every run identical
    }
};

/** A DFS stack entry: the cell to visit and where we came from. */
struct PendingCell {
    int cell = -1;
    int parent = -1;
};

/**
 * Records animation events and trace snapshots, but only when asked to,
 * so the benchmark measures the search and nothing else.
 */
class Recorder {
public:
    Recorder(SearchResult& result, const SearchOptions& options)
        : result_(result), events_(options.recordEvents),
          snapshots_(options.recordEvents && options.recordSnapshots), lastExpand_(-1) {}

    bool recording() const { return events_; }
    bool wantsSnapshot() const { return snapshots_; }

    void discovered(int cell, int parent) {
        if (events_) result_.events.push_back(SearchEvent{EventType::Discover, cell, parent, -1});
    }

    void expanded(int cell, int parent) {
        if (!events_) return;
        result_.events.push_back(SearchEvent{EventType::Expand, cell, parent, -1});
        lastExpand_ = static_cast<int>(result_.events.size()) - 1;
    }

    /** Stores a snapshot and links it to the most recent Expand event. */
    void attach(Snapshot&& snapshot) {
        result_.snapshots.push_back(std::move(snapshot));
        if (lastExpand_ >= 0) {
            result_.events[static_cast<std::size_t>(lastExpand_)].snapshot =
                static_cast<int>(result_.snapshots.size()) - 1;
        }
    }

private:
    SearchResult& result_;
    bool events_;
    bool snapshots_;
    int lastExpand_;
};

// Copy a frontier's contents in the order its data structure would hand them out.
void copyFrontier(const Queue<int>& queue, DynamicArray<FrontierEntry>& out) {
    for (std::size_t i = 0; i < queue.size(); ++i) out.push_back(FrontierEntry{queue.peekAt(i), -1});
}
void copyFrontier(const Stack<PendingCell>& stack, DynamicArray<FrontierEntry>& out) {
    for (std::size_t i = 0; i < stack.size(); ++i) out.push_back(FrontierEntry{stack.peekAt(i).cell, -1});
}
void copyFrontier(const MinHeap<HeapEntry>& heap, DynamicArray<FrontierEntry>& out) {
    for (std::size_t i = 0; i < heap.size(); ++i) {
        out.push_back(FrontierEntry{heap.at(i).cell, heap.at(i).priority});
    }
}

template <typename Frontier>
void takeSnapshot(Recorder& recorder, int expanded, int g, int h, const Frontier& frontier,
                  const HashMap<int, int>& cameFrom) {
    if (!recorder.wantsSnapshot()) return;
    Snapshot snapshot;
    snapshot.expanded = expanded;
    snapshot.g = g;
    snapshot.h = h;
    copyFrontier(frontier, snapshot.frontier);
    snapshot.mapEntries = static_cast<int>(cameFrom.size());
    recorder.attach(std::move(snapshot));
}

void checkEndpoints(const Graph& graph, int start, int goal) {
    if (start < 0 || start >= graph.vertexCount() || goal < 0 || goal >= graph.vertexCount()) {
        throw std::out_of_range("search: start or goal is not a vertex of the graph");
    }
}

void notePeak(SearchResult& result, std::size_t frontierSize) {
    if (static_cast<int>(frontierSize) > result.peakFrontier) {
        result.peakFrontier = static_cast<int>(frontierSize);
    }
}

/**
 * Rebuilds the route by following parent links from the goal back to the
 * start. The links point backwards, so each cell is pushed on a Stack and
 * popping them yields start -> goal. O(path length).
 */
void buildPath(const Graph& graph, const HashMap<int, int>& cameFrom, int start, int goal,
               SearchResult& result) {
    Stack<int> backwards;
    for (int cell = goal; cell != start; cell = *cameFrom.find(cell)) backwards.push(cell);
    backwards.push(start);

    result.path.reserve(backwards.size());
    while (!backwards.empty()) result.path.push_back(backwards.pop());
    result.pathSteps = static_cast<int>(result.path.size()) - 1;
    result.pathCost = pathCost(graph, result.path);
}

/**
 * Dijkstra and A* share this code. The heap is ordered by g + h; with the
 * zero heuristic that is just g, which is Dijkstra.
 *
 * "Lazy deletion": when we find a cheaper route to a cell already in the
 * heap, we do not search the heap for its old entry (that would be O(n)).
 * We push a new, cheaper entry and remember the new cost in costSoFar. When
 * the old entry eventually reaches the top, its g is larger than costSoFar,
 * so we recognize it as stale and skip it.
 */
SearchResult bestCostFirst(const Graph& graph, int start, int goal, const Heuristic& heuristic,
                           Algorithm label, const SearchOptions& options) {
    checkEndpoints(graph, start, goal);
    SearchResult result;
    result.algorithm = label;
    Recorder recorder(result, options);
    Stopwatch timer;

    HashMap<int, int> cameFrom;   // cell -> parent on the cheapest route found so far
    HashMap<int, int> costSoFar;  // cell -> g, the cheapest known cost from the start
    MinHeap<HeapEntry> open;      // the frontier, cheapest g + h on top

    int startH = heuristic.estimate(start);
    cameFrom.put(start, start);
    costSoFar.put(start, 0);
    open.push(HeapEntry{startH, startH, 0, start});
    result.frontierPushes = 1;
    recorder.discovered(start, start);

    while (!open.empty()) {
        notePeak(result, open.size());
        HeapEntry current = open.pop();
        if (current.g > *costSoFar.find(current.cell)) continue;  // stale entry: skip it

        ++result.nodesExpanded;
        if (recorder.recording()) recorder.expanded(current.cell, *cameFrom.find(current.cell));

        if (current.cell == goal) {
            result.found = true;
            takeSnapshot(recorder, current.cell, current.g, current.h, open, cameFrom);
            break;
        }

        for (const Edge& edge : graph.neighbors(current.cell)) {
            int newCost = current.g + edge.weight;
            int* knownCost = costSoFar.find(edge.to);
            if (knownCost == nullptr || newCost < *knownCost) {  // first route, or a cheaper one
                if (knownCost != nullptr) *knownCost = newCost;
                else costSoFar.put(edge.to, newCost);
                cameFrom.put(edge.to, current.cell);
                int h = heuristic.estimate(edge.to);
                open.push(HeapEntry{newCost + h, h, newCost, edge.to});
                ++result.frontierPushes;
                recorder.discovered(edge.to, current.cell);
            }
        }
        takeSnapshot(recorder, current.cell, current.g, current.h, open, cameFrom);
    }

    if (result.found) buildPath(graph, cameFrom, start, goal, result);
    result.elapsedMs = timer.elapsedMs();
    return result;
}

}  // namespace

// ----------------------------------------------------------------------------
// Breadth-first search: Queue
// ----------------------------------------------------------------------------
SearchResult breadthFirst(const Graph& graph, int start, int goal, const SearchOptions& options) {
    checkEndpoints(graph, start, goal);
    SearchResult result;
    result.algorithm = Algorithm::BFS;
    Recorder recorder(result, options);
    Stopwatch timer;

    HashMap<int, int> cameFrom;  // every DISCOVERED cell -> the cell it was reached from
    Queue<int> frontier;         // discovered but not yet expanded, oldest at the front

    cameFrom.put(start, start);
    frontier.enqueue(start);
    result.frontierPushes = 1;
    recorder.discovered(start, start);

    while (!frontier.empty()) {
        notePeak(result, frontier.size());
        int current = frontier.dequeue();
        ++result.nodesExpanded;
        if (recorder.recording()) recorder.expanded(current, *cameFrom.find(current));

        if (current == goal) {
            result.found = true;
            takeSnapshot(recorder, current, 0, -1, frontier, cameFrom);
            break;
        }

        for (const Edge& edge : graph.neighbors(current)) {
            // Mark a cell when it is DISCOVERED, so it enters the queue only once.
            if (cameFrom.insertIfAbsent(edge.to, current)) {
                frontier.enqueue(edge.to);
                ++result.frontierPushes;
                recorder.discovered(edge.to, current);
            }
        }
        takeSnapshot(recorder, current, 0, -1, frontier, cameFrom);
    }

    if (result.found) buildPath(graph, cameFrom, start, goal, result);
    result.elapsedMs = timer.elapsedMs();
    return result;
}

// ----------------------------------------------------------------------------
// Depth-first search: Stack
// ----------------------------------------------------------------------------
SearchResult depthFirst(const Graph& graph, int start, int goal, const SearchOptions& options) {
    checkEndpoints(graph, start, goal);
    SearchResult result;
    result.algorithm = Algorithm::DFS;
    Recorder recorder(result, options);
    Stopwatch timer;

    HashMap<int, int> cameFrom;     // every EXPANDED cell -> the cell it was reached from
    Stack<PendingCell> frontier;    // newest discovery on top

    frontier.push(PendingCell{start, start});
    result.frontierPushes = 1;
    recorder.discovered(start, start);

    while (!frontier.empty()) {
        notePeak(result, frontier.size());
        PendingCell next = frontier.pop();
        // A cell can be pushed several times (once per neighbor that saw it).
        // Only the first pop counts; later copies are skipped here.
        if (!cameFrom.insertIfAbsent(next.cell, next.parent)) continue;

        ++result.nodesExpanded;
        recorder.expanded(next.cell, next.parent);

        if (next.cell == goal) {
            result.found = true;
            takeSnapshot(recorder, next.cell, 0, -1, frontier, cameFrom);
            break;
        }

        // Push neighbors in reverse so the FIRST neighbor ends up on top and is explored first.
        const DynamicArray<Edge>& edges = graph.neighbors(next.cell);
        for (std::size_t i = edges.size(); i-- > 0;) {
            int neighbor = edges[i].to;
            if (!cameFrom.contains(neighbor)) {
                frontier.push(PendingCell{neighbor, next.cell});
                ++result.frontierPushes;
                recorder.discovered(neighbor, next.cell);
            }
        }
        takeSnapshot(recorder, next.cell, 0, -1, frontier, cameFrom);
    }

    if (result.found) buildPath(graph, cameFrom, start, goal, result);
    result.elapsedMs = timer.elapsedMs();
    return result;
}

// ----------------------------------------------------------------------------
// Dijkstra and A*: Min-Heap
// ----------------------------------------------------------------------------
SearchResult dijkstra(const Graph& graph, int start, int goal, const SearchOptions& options) {
    ZeroHeuristic none;  // Dijkstra = A* that never guesses
    return bestCostFirst(graph, start, goal, none, Algorithm::Dijkstra, options);
}

SearchResult aStar(const Graph& graph, int start, int goal, const Heuristic& heuristic,
                   const SearchOptions& options) {
    return bestCostFirst(graph, start, goal, heuristic, Algorithm::AStar, options);
}

// ----------------------------------------------------------------------------
// Greedy best-first: Min-Heap ordered by the estimate alone
// ----------------------------------------------------------------------------
SearchResult greedyBestFirst(const Graph& graph, int start, int goal, const Heuristic& heuristic,
                             const SearchOptions& options) {
    checkEndpoints(graph, start, goal);
    SearchResult result;
    result.algorithm = Algorithm::Greedy;
    Recorder recorder(result, options);
    Stopwatch timer;

    HashMap<int, int> cameFrom;  // every discovered cell -> where it was first reached from
    MinHeap<HeapEntry> open;     // ordered by h only: "which cell LOOKS closest?"

    int startH = heuristic.estimate(start);
    cameFrom.put(start, start);
    open.push(HeapEntry{startH, startH, 0, start});
    result.frontierPushes = 1;
    recorder.discovered(start, start);

    while (!open.empty()) {
        notePeak(result, open.size());
        HeapEntry current = open.pop();
        ++result.nodesExpanded;
        if (recorder.recording()) recorder.expanded(current.cell, *cameFrom.find(current.cell));

        if (current.cell == goal) {
            result.found = true;
            takeSnapshot(recorder, current.cell, current.g, current.h, open, cameFrom);
            break;
        }

        for (const Edge& edge : graph.neighbors(current.cell)) {
            // Each cell enters the heap once, the first time it is seen. Costs are ignored,
            // which is why Greedy is fast but can return an expensive route.
            if (cameFrom.insertIfAbsent(edge.to, current.cell)) {
                int h = heuristic.estimate(edge.to);
                open.push(HeapEntry{h, h, current.g + edge.weight, edge.to});
                ++result.frontierPushes;
                recorder.discovered(edge.to, current.cell);
            }
        }
        takeSnapshot(recorder, current.cell, current.g, current.h, open, cameFrom);
    }

    if (result.found) buildPath(graph, cameFrom, start, goal, result);
    result.elapsedMs = timer.elapsedMs();
    return result;
}

// ----------------------------------------------------------------------------
// Convenience wrappers and path checks
// ----------------------------------------------------------------------------
SearchResult solve(const Maze& maze, Algorithm algorithm, int start, int goal,
                   const SearchOptions& options) {
    ManhattanHeuristic manhattan(maze.cols(), goal, terrainCost(Terrain::Ground));
    switch (algorithm) {
        case Algorithm::BFS: return breadthFirst(maze.graph(), start, goal, options);
        case Algorithm::DFS: return depthFirst(maze.graph(), start, goal, options);
        case Algorithm::Dijkstra: return dijkstra(maze.graph(), start, goal, options);
        case Algorithm::AStar: return aStar(maze.graph(), start, goal, manhattan, options);
        case Algorithm::Greedy: return greedyBestFirst(maze.graph(), start, goal, manhattan, options);
    }
    throw std::invalid_argument("solve: unknown algorithm");
}

SearchResult solve(const Maze& maze, Algorithm algorithm, const SearchOptions& options) {
    return solve(maze, algorithm, maze.start(), maze.goal(), options);
}

int pathCost(const Graph& graph, const DynamicArray<int>& path) {
    for (int cell : path) {
        if (cell < 0 || cell >= graph.vertexCount()) return -1;  // not even a vertex
    }
    int total = 0;
    for (std::size_t i = 1; i < path.size(); ++i) {
        int weight = graph.edgeWeight(path[i - 1], path[i]);
        if (weight < 0) return -1;
        total += weight;
    }
    return total;
}

bool isValidPath(const Graph& graph, const DynamicArray<int>& path, int start, int goal) {
    if (path.empty() || path[0] != start || path.back() != goal) return false;
    return pathCost(graph, path) >= 0;
}

}  // namespace pathfinding
