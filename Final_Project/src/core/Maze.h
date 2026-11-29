/**
 * @file Maze.h
 * @brief A rectangular maze: a grid of cells whose open passages form a Graph.
 *
 * Cells are numbered row by row:  id = row * cols + col.
 *
 *     col:  0   1   2
 *   row 0 [ 0 | 1 | 2 ]
 *   row 1 [ 3 | 4 | 5 ]      cell 4 = (row 1, col 1)
 *
 * Every pair of neighboring cells starts separated by a wall. carvePassage()
 * removes a wall by adding a pair of edges to the graph. Each cell also has a
 * terrain type that sets the cost of stepping INTO it.
 *
 * GENERATION (Maze::generate)
 *   1. Paint terrain: a share of the cells become mud (cost 5) or water (10).
 *   2. Carve a "perfect" maze with an iterative depth-first backtracker that
 *      keeps its path on our Stack. A perfect maze is a spanning tree of the
 *      grid: every cell is reachable and there is exactly one route between
 *      any two cells (V - 1 passages).
 *   3. Knock down a share of the remaining walls to create loops, so there
 *      are several routes and the algorithms can disagree.
 */
#ifndef MAZE_H
#define MAZE_H

#include <cstdint>

#include "core/Random.h"
#include "ds/DynamicArray.h"
#include "ds/Graph.h"

/** What a cell is made of. The cost is paid when stepping INTO the cell. */
enum class Terrain : unsigned char { Ground, Mud, Water };

int terrainCost(Terrain terrain);          // Ground 1, Mud 5, Water 10
const char* terrainName(Terrain terrain);  // "ground", "mud", "water"

/** The four grid directions in a fixed order: up, right, down, left. */
inline constexpr int DIRECTION_ROW[4] = {-1, 0, 1, 0};
inline constexpr int DIRECTION_COL[4] = {0, 1, 0, -1};

/** Settings for Maze::generate. */
struct MazeOptions {
    int rows = 12;
    int cols = 19;
    std::uint64_t seed = 2026;
    double loopFraction = 0.10;     // chance that each remaining interior wall is knocked down
    double terrainFraction = 0.15;  // share of cells that become mud or water
};

class Maze {
public:
    static constexpr int MAX_SIDE = 2000;  // keeps cell ids well inside int range

    /** A grid with every wall standing and all ground. Start = top-left, goal = bottom-right. */
    Maze(int rows, int cols);

    /** Builds a random maze. The same options always produce the same maze. */
    static Maze generate(const MazeOptions& options);

    int rows() const { return rows_; }
    int cols() const { return cols_; }
    int cellCount() const { return rows_ * cols_; }
    std::uint64_t seed() const { return seed_; }
    int start() const { return start_; }
    int goal() const { return goal_; }

    int cellId(int row, int col) const { return row * cols_ + col; }
    int rowOf(int cell) const { return cell / cols_; }
    int colOf(int cell) const { return cell % cols_; }
    bool inBounds(int row, int col) const { return row >= 0 && row < rows_ && col >= 0 && col < cols_; }

    /** The cell one step from `cell` in direction (dRow, dCol), or -1 if that is off the grid. */
    int neighborCell(int cell, int dRow, int dCol) const;

    /** True if a and b share a side (are up/down/left/right of each other). */
    bool areAdjacent(int a, int b) const;

    /** True if there is no wall between adjacent cells a and b. */
    bool hasPassage(int a, int b) const;

    /**
     * Removes the wall between adjacent cells a and b. Returns false if it was
     * already open. Throws std::invalid_argument if a and b are not adjacent.
     */
    bool carvePassage(int a, int b);

    /** Number of open passages (each passage = 2 directed graph edges). */
    int passageCount() const { return static_cast<int>(graph_.edgeCount() / 2); }

    Terrain terrain(int cell) const;

    /** Changes a cell's terrain and updates the weight of every edge that enters it. */
    void setTerrain(int cell, Terrain terrain);

    /** The passages as a graph. The search algorithms only ever see this. */
    const Graph& graph() const { return graph_; }

private:
    void checkCell(int cell) const;
    void carveSpanningTree(Random& rng);
    void addLoops(Random& rng, double fraction);

    int rows_;
    int cols_;
    std::uint64_t seed_;
    int start_;
    int goal_;
    Graph graph_;                     // vertices = cells, edges = passages
    DynamicArray<Terrain> terrain_;   // terrain_[cell]
};

#endif  // MAZE_H
