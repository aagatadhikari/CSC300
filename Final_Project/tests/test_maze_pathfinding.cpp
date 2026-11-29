/**
 * @file test_maze_pathfinding.cpp
 * @brief Maze generation and the five search algorithms: normal cases, edge cases,
 *        and cross-checks between algorithms on many random mazes.
 */
#include <stdexcept>

#include "TestFramework.h"
#include "core/Maze.h"
#include "core/Pathfinder.h"
#include "ds/Queue.h"

using namespace pathfinding;

namespace {

/** Counts the cells reachable from `start` with our own BFS (independent of Pathfinder). */
int reachableCells(const Maze& maze, int start) {
    DynamicArray<unsigned char> seen(static_cast<std::size_t>(maze.cellCount()), 0);
    Queue<int> queue;
    queue.enqueue(start);
    seen[static_cast<std::size_t>(start)] = 1;
    int count = 0;
    while (!queue.empty()) {
        int cell = queue.dequeue();
        ++count;
        for (const Edge& e : maze.graph().neighbors(cell)) {
            if (!seen[static_cast<std::size_t>(e.to)]) {
                seen[static_cast<std::size_t>(e.to)] = 1;
                queue.enqueue(e.to);
            }
        }
    }
    return count;
}

MazeOptions options(int rows, int cols, std::uint64_t seed, double loops, double terrain) {
    MazeOptions o;
    o.rows = rows;
    o.cols = cols;
    o.seed = seed;
    o.loopFraction = loops;
    o.terrainFraction = terrain;
    return o;
}

/**
 * A 2 x 3 ring with two routes from cell 0 to cell 2:
 *
 *     0 - 1 - 2      short route 0-1-2: 2 steps
 *     |       |      long route  0-3-4-5-2: 4 steps
 *     3 - 4 - 5
 */
Maze twoRoutes() {
    Maze maze(2, 3);
    maze.carvePassage(0, 1);
    maze.carvePassage(1, 2);
    maze.carvePassage(0, 3);
    maze.carvePassage(3, 4);
    maze.carvePassage(4, 5);
    maze.carvePassage(5, 2);
    return maze;
}

}  // namespace

// ===========================================================================
// Maze generation
// ===========================================================================

TEST(maze_perfectMazeIsASpanningTree) {
    Maze maze = Maze::generate(options(20, 30, 11, 0.0, 0.0));
    CHECK_EQ(maze.passageCount(), maze.cellCount() - 1);         // a tree has V - 1 edges
    CHECK_EQ(reachableCells(maze, maze.start()), maze.cellCount());  // ...and is connected
}

TEST(maze_sameSeedSameMaze_differentSeedDifferentMaze) {
    Maze a = Maze::generate(options(15, 15, 2026, 0.1, 0.15));
    Maze b = Maze::generate(options(15, 15, 2026, 0.1, 0.15));
    Maze c = Maze::generate(options(15, 15, 2027, 0.1, 0.15));
    bool identical = a.passageCount() == b.passageCount();
    bool differs = a.passageCount() != c.passageCount();
    for (int cell = 0; cell < a.cellCount(); ++cell) {
        if (a.terrain(cell) != b.terrain(cell)) identical = false;
        if (a.terrain(cell) != c.terrain(cell)) differs = true;
        int right = a.neighborCell(cell, 0, 1);
        if (right != -1) {
            if (a.hasPassage(cell, right) != b.hasPassage(cell, right)) identical = false;
            if (a.hasPassage(cell, right) != c.hasPassage(cell, right)) differs = true;
        }
    }
    CHECK(identical);
    CHECK(differs);
}

TEST(maze_loopsAddPassagesAndFullLoopsOpenEveryWall) {
    Maze tree = Maze::generate(options(10, 10, 5, 0.0, 0.0));
    Maze loopy = Maze::generate(options(10, 10, 5, 0.3, 0.0));
    Maze open = Maze::generate(options(10, 10, 5, 1.0, 0.0));
    CHECK(loopy.passageCount() > tree.passageCount());
    CHECK_EQ(open.passageCount(), 10 * 9 + 9 * 10);  // every interior wall removed
}

TEST(maze_tinyAndThinMazes) {
    Maze single = Maze::generate(options(1, 1, 1, 0.5, 0.5));
    CHECK_EQ(single.cellCount(), 1);
    CHECK_EQ(single.passageCount(), 0);
    CHECK_EQ(single.start(), single.goal());

    Maze corridor = Maze::generate(options(1, 10, 1, 0.5, 0.0));
    CHECK_EQ(corridor.passageCount(), 9);  // the only possible maze is a straight line
    Maze column = Maze::generate(options(10, 1, 1, 0.0, 0.0));
    CHECK_EQ(column.passageCount(), 9);
}

TEST(maze_terrainSetsEdgeWeights) {
    Maze maze = Maze::generate(options(12, 12, 3, 0.2, 0.4));
    CHECK(maze.terrain(maze.start()) == Terrain::Ground);
    CHECK(maze.terrain(maze.goal()) == Terrain::Ground);
    bool weightsMatch = true;
    for (int cell = 0; cell < maze.cellCount(); ++cell) {
        for (const Edge& e : maze.graph().neighbors(cell)) {
            if (e.weight != terrainCost(maze.terrain(e.to))) weightsMatch = false;  // cost of ENTERING e.to
        }
    }
    CHECK(weightsMatch);

    // Changing a cell's terrain updates every edge that enters it.
    Maze small = twoRoutes();
    small.setTerrain(4, Terrain::Water);
    CHECK_EQ(small.graph().edgeWeight(3, 4), 10);
    CHECK_EQ(small.graph().edgeWeight(5, 4), 10);
    CHECK_EQ(small.graph().edgeWeight(4, 3), 1);  // leaving the water is cheap
}

TEST(maze_rejectsBadSizesAndBadCarving) {
    CHECK_THROWS(Maze(0, 5), std::invalid_argument);
    CHECK_THROWS(Maze(5, -1), std::invalid_argument);
    CHECK_THROWS(Maze(Maze::MAX_SIDE + 1, 2), std::invalid_argument);
    Maze maze(3, 3);
    CHECK_THROWS(maze.carvePassage(0, 2), std::invalid_argument);  // not neighbors
    CHECK_THROWS(maze.carvePassage(0, 4), std::invalid_argument);  // diagonal
    CHECK_THROWS(maze.terrain(9), std::out_of_range);
    CHECK(maze.carvePassage(0, 1));
    CHECK(!maze.carvePassage(1, 0));  // already open
    CHECK_EQ(maze.neighborCell(0, -1, 0), -1);  // off the top edge
}

TEST(maze_largeMazeGeneratesWithoutRecursion) {
    // 700 x 700 = 490,000 cells. The recursive generator crashed at 600 x 600.
    Maze maze = Maze::generate(options(700, 700, 8, 0.0, 0.0));
    CHECK_EQ(maze.passageCount(), maze.cellCount() - 1);
}

// ===========================================================================
// Search algorithms: edge cases
// ===========================================================================

TEST(search_startEqualsGoal) {
    Maze maze = Maze::generate(options(5, 5, 4, 0.1, 0.1));
    for (int a = 0; a < ALGORITHM_COUNT; ++a) {
        SearchResult r = solve(maze, algorithmAt(a), 7, 7);
        CHECK(r.found);
        CHECK_EQ(r.path.size(), 1u);
        CHECK_EQ(r.pathCost, 0);
        CHECK_EQ(r.pathSteps, 0);
        CHECK_EQ(r.nodesExpanded, 1);
    }
}

TEST(search_unreachableGoal) {
    // Two separate corridors: {0,1,2} and {3,4,5} with no passage between them.
    Maze maze(2, 3);
    maze.carvePassage(0, 1);
    maze.carvePassage(1, 2);
    maze.carvePassage(3, 4);
    maze.carvePassage(4, 5);
    for (int a = 0; a < ALGORITHM_COUNT; ++a) {
        SearchResult r = solve(maze, algorithmAt(a), 0, 5);
        CHECK(!r.found);
        CHECK(r.path.empty());
        CHECK_EQ(r.nodesExpanded, 3);  // explored its whole component, then gave up
    }
}

TEST(search_invalidEndpointsThrow) {
    Maze maze(3, 3);
    CHECK_THROWS(breadthFirst(maze.graph(), -1, 4), std::out_of_range);
    CHECK_THROWS(depthFirst(maze.graph(), 0, 9), std::out_of_range);
    CHECK_THROWS(dijkstra(maze.graph(), 10, 0), std::out_of_range);
    CHECK_THROWS(solve(maze, Algorithm::AStar, 0, 99), std::out_of_range);
}

TEST(search_bfsMinimizesStepsDijkstraMinimizesCost) {
    // Make the short route expensive: cell 1 is water, so 0-1-2 costs 10 + 1 = 11,
    // while the long dry route 0-3-4-5-2 costs 4.
    Maze maze = twoRoutes();
    maze.setTerrain(1, Terrain::Water);

    SearchResult bfs = solve(maze, Algorithm::BFS, 0, 2);
    SearchResult dij = solve(maze, Algorithm::Dijkstra, 0, 2);
    SearchResult astar = solve(maze, Algorithm::AStar, 0, 2);
    CHECK_EQ(bfs.pathSteps, 2);   // fewest steps...
    CHECK_EQ(bfs.pathCost, 11);   // ...but expensive
    CHECK_EQ(dij.pathSteps, 4);   // more steps...
    CHECK_EQ(dij.pathCost, 4);    // ...but cheapest
    CHECK_EQ(astar.pathCost, 4);
    CHECK(isValidPath(maze.graph(), dij.path, 0, 2));
    CHECK_EQ(dij.path[1], 3);

    // Dry the water out again: now the short route is also the cheapest (cost 2).
    maze.setTerrain(1, Terrain::Ground);
    SearchResult dry = solve(maze, Algorithm::Dijkstra, 0, 2);
    CHECK_EQ(dry.pathCost, 2);
    CHECK_EQ(dry.pathSteps, 2);
}

// ===========================================================================
// Search algorithms: cross-checks on many random mazes
// ===========================================================================

TEST(search_dijkstraAndAStarAgreeOnOptimalCost) {
    int mazes = 0;
    bool costsAgree = true;
    bool aStarNeverWorse = true;
    bool pathsValid = true;
    for (std::uint64_t seed = 1; seed <= 60; ++seed) {
        Maze maze = Maze::generate(options(15, 20, seed, 0.15, 0.25));
        SearchResult dij = solve(maze, Algorithm::Dijkstra);
        SearchResult astar = solve(maze, Algorithm::AStar);
        if (dij.pathCost != astar.pathCost) costsAgree = false;
        if (astar.nodesExpanded > dij.nodesExpanded) aStarNeverWorse = false;
        if (!isValidPath(maze.graph(), dij.path, maze.start(), maze.goal())) pathsValid = false;
        if (!isValidPath(maze.graph(), astar.path, maze.start(), maze.goal())) pathsValid = false;
        ++mazes;
    }
    CHECK_EQ(mazes, 60);
    CHECK(costsAgree);
    CHECK(aStarNeverWorse);
    CHECK(pathsValid);
}

TEST(search_bfsFewestSteps_dijkstraLowestCost) {
    bool ok = true;
    for (std::uint64_t seed = 100; seed < 140; ++seed) {
        Maze maze = Maze::generate(options(12, 18, seed, 0.2, 0.2));
        SearchResult bfs = solve(maze, Algorithm::BFS);
        SearchResult dfs = solve(maze, Algorithm::DFS);
        SearchResult dij = solve(maze, Algorithm::Dijkstra);
        SearchResult greedy = solve(maze, Algorithm::Greedy);
        // BFS: fewest steps of all. Dijkstra: lowest cost of all.
        if (bfs.pathSteps > dfs.pathSteps || bfs.pathSteps > dij.pathSteps || bfs.pathSteps > greedy.pathSteps) ok = false;
        if (dij.pathCost > bfs.pathCost || dij.pathCost > dfs.pathCost || dij.pathCost > greedy.pathCost) ok = false;
        if (!isValidPath(maze.graph(), dfs.path, maze.start(), maze.goal())) ok = false;
        if (!isValidPath(maze.graph(), greedy.path, maze.start(), maze.goal())) ok = false;
    }
    CHECK(ok);
}

TEST(search_aStarShinesOnOpenGround) {
    // With no walls, the Manhattan estimate is nearly exact, so A* expands far fewer cells.
    Maze field = Maze::generate(options(60, 60, 9, 1.0, 0.0));
    SearchResult dij = solve(field, Algorithm::Dijkstra);
    SearchResult astar = solve(field, Algorithm::AStar);
    CHECK_EQ(astar.pathCost, dij.pathCost);
    CHECK_EQ(astar.pathCost, 118);  // (60 - 1) + (60 - 1) steps of cost 1
    CHECK(astar.nodesExpanded * 10 < dij.nodesExpanded);
}

TEST(search_perfectMazeHasExactlyOneRoute) {
    // A perfect maze is a tree: there is exactly one simple route, so all five return it.
    Maze maze = Maze::generate(options(15, 15, 21, 0.0, 0.2));
    SearchResult reference = solve(maze, Algorithm::BFS);
    for (int a = 0; a < ALGORITHM_COUNT; ++a) {
        SearchResult r = solve(maze, algorithmAt(a));
        CHECK_EQ(r.pathSteps, reference.pathSteps);
        CHECK_EQ(r.pathCost, reference.pathCost);
    }
}

// ===========================================================================
// Recording for the animation and trace mode
// ===========================================================================

TEST(search_eventsMatchStatistics) {
    Maze maze = Maze::generate(options(10, 10, 6, 0.1, 0.1));
    SearchOptions record;
    record.recordEvents = true;
    for (int a = 0; a < ALGORITHM_COUNT; ++a) {
        SearchResult r = solve(maze, algorithmAt(a), record);
        int expands = 0;
        int discovers = 0;
        for (const SearchEvent& e : r.events) {
            if (e.type == EventType::Expand) ++expands;
            else ++discovers;
        }
        CHECK_EQ(expands, r.nodesExpanded);
        CHECK_EQ(discovers, r.frontierPushes);
        CHECK(r.events[0].type == EventType::Discover);
        CHECK_EQ(r.events[0].cell, maze.start());
        CHECK(r.snapshots.empty());  // snapshots were not requested
    }
    SearchResult quiet = solve(maze, Algorithm::BFS);
    CHECK(quiet.events.empty());  // nothing recorded unless asked
}

TEST(search_snapshotsCaptureTheFrontier) {
    Maze maze = Maze::generate(options(5, 7, 6104, 0.1, 0.15));
    SearchOptions record;
    record.recordEvents = true;
    record.recordSnapshots = true;

    SearchResult bfs = solve(maze, Algorithm::BFS, record);
    CHECK_EQ(static_cast<int>(bfs.snapshots.size()), bfs.nodesExpanded);
    const Snapshot& first = bfs.snapshots[0];
    CHECK_EQ(first.expanded, maze.start());
    CHECK_EQ(static_cast<int>(first.frontier.size()), maze.graph().degree(maze.start()));

    SearchResult astar = solve(maze, Algorithm::AStar, record);
    bool heapOrdered = true;  // index 0 of every heap snapshot holds the smallest priority
    for (const Snapshot& s : astar.snapshots) {
        for (const FrontierEntry& e : s.frontier) {
            if (e.priority < s.frontier[0].priority) heapOrdered = false;
        }
    }
    CHECK(heapOrdered);
}
