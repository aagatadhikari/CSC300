/**
 * @file Maze.cpp
 * @brief Maze construction and generation. See Maze.h for the overview.
 */
#include "core/Maze.h"

#include <stdexcept>
#include <string>

#include "ds/Stack.h"

int terrainCost(Terrain terrain) {
    switch (terrain) {
        case Terrain::Ground: return 1;
        case Terrain::Mud: return 5;
        case Terrain::Water: return 10;
    }
    return 1;
}

const char* terrainName(Terrain terrain) {
    switch (terrain) {
        case Terrain::Ground: return "ground";
        case Terrain::Mud: return "mud";
        case Terrain::Water: return "water";
    }
    return "ground";
}

Maze::Maze(int rows, int cols)
    : rows_(rows), cols_(cols), seed_(0), start_(0), goal_(0), graph_(0) {
    if (rows < 1 || cols < 1 || rows > MAX_SIDE || cols > MAX_SIDE) {
        throw std::invalid_argument("Maze: rows and columns must be between 1 and " +
                                    std::to_string(MAX_SIDE));
    }
    graph_ = Graph(rows * cols);
    terrain_ = DynamicArray<Terrain>(static_cast<std::size_t>(rows * cols), Terrain::Ground);
    start_ = 0;                  // top-left corner
    goal_ = rows * cols - 1;     // bottom-right corner
}

Maze Maze::generate(const MazeOptions& options) {
    Maze maze(options.rows, options.cols);
    maze.seed_ = options.seed;
    Random rng(options.seed);

    // 1. Terrain. Start and goal always stay plain ground.
    double terrainShare = options.terrainFraction < 0 ? 0 : options.terrainFraction;
    for (int cell = 0; cell < maze.cellCount(); ++cell) {
        double roll = rng.nextDouble();
        if (cell == maze.start_ || cell == maze.goal_) continue;
        if (roll < terrainShare * 0.6) {
            maze.terrain_[static_cast<std::size_t>(cell)] = Terrain::Mud;
        } else if (roll < terrainShare) {
            maze.terrain_[static_cast<std::size_t>(cell)] = Terrain::Water;
        }
    }

    // 2. A perfect maze (random spanning tree).
    maze.carveSpanningTree(rng);

    // 3. Extra passages for loops.
    maze.addLoops(rng, options.loopFraction);
    return maze;
}

/**
 * Iterative "recursive backtracker" (randomized depth-first search).
 *
 * The stack holds the path from the start to the cell we are carving from.
 * At each step we look at the top cell: if it has an unvisited neighbor, we
 * knock down the wall to a random one and push it; if not, we have hit a dead
 * end and pop to backtrack. Every cell is pushed once and popped once: O(V).
 *
 * A recursive version is shorter to write, but its call depth grows with the
 * maze: we measured about 46,000 nested calls on a 400 x 400 maze, and at
 * 600 x 600 it crashed with a segmentation fault (call stack overflow, 8 MB
 * default stack on Linux; Windows gives only 1 MB). Keeping the path on our
 * own Stack, which lives on the heap, removes that limit.
 */
void Maze::carveSpanningTree(Random& rng) {
    DynamicArray<unsigned char> visited(static_cast<std::size_t>(cellCount()), 0);
    Stack<int> path;
    path.push(start_);
    visited[static_cast<std::size_t>(start_)] = 1;

    while (!path.empty()) {
        int current = path.top();

        // Collect the unvisited neighbors (at most 4, so a plain array is enough).
        int options[4];
        int optionCount = 0;
        for (int d = 0; d < 4; ++d) {
            int next = neighborCell(current, DIRECTION_ROW[d], DIRECTION_COL[d]);
            if (next != -1 && !visited[static_cast<std::size_t>(next)]) options[optionCount++] = next;
        }

        if (optionCount == 0) {
            path.pop();  // dead end: backtrack
            continue;
        }

        int chosen = options[rng.nextInt(optionCount)];
        carvePassage(current, chosen);
        visited[static_cast<std::size_t>(chosen)] = 1;
        path.push(chosen);
    }
}

/** Knocks down each remaining interior wall with probability `fraction`. */
void Maze::addLoops(Random& rng, double fraction) {
    if (fraction <= 0) return;
    for (int row = 0; row < rows_; ++row) {
        for (int col = 0; col < cols_; ++col) {
            int cell = cellId(row, col);
            if (col + 1 < cols_ && !hasPassage(cell, cell + 1) && rng.nextDouble() < fraction) {
                carvePassage(cell, cell + 1);
            }
            if (row + 1 < rows_ && !hasPassage(cell, cell + cols_) && rng.nextDouble() < fraction) {
                carvePassage(cell, cell + cols_);
            }
        }
    }
}

void Maze::checkCell(int cell) const {
    if (cell < 0 || cell >= cellCount()) {
        throw std::out_of_range("Maze: cell " + std::to_string(cell) + " is outside the grid");
    }
}

int Maze::neighborCell(int cell, int dRow, int dCol) const {
    checkCell(cell);
    int row = rowOf(cell) + dRow;
    int col = colOf(cell) + dCol;
    return inBounds(row, col) ? cellId(row, col) : -1;
}

bool Maze::areAdjacent(int a, int b) const {
    checkCell(a);
    checkCell(b);
    int dRow = rowOf(a) - rowOf(b);
    int dCol = colOf(a) - colOf(b);
    if (dRow < 0) dRow = -dRow;
    if (dCol < 0) dCol = -dCol;
    return dRow + dCol == 1;
}

bool Maze::hasPassage(int a, int b) const { return graph_.hasEdge(a, b); }

bool Maze::carvePassage(int a, int b) {
    if (!areAdjacent(a, b)) throw std::invalid_argument("Maze: can only carve between adjacent cells");
    if (graph_.hasEdge(a, b)) return false;
    // Each direction costs whatever it takes to step INTO the destination cell.
    graph_.addUndirectedEdge(a, b, terrainCost(terrain(b)), terrainCost(terrain(a)));
    return true;
}

Terrain Maze::terrain(int cell) const {
    checkCell(cell);
    return terrain_[static_cast<std::size_t>(cell)];
}

void Maze::setTerrain(int cell, Terrain newTerrain) {
    checkCell(cell);
    terrain_[static_cast<std::size_t>(cell)] = newTerrain;
    // Every edge INTO this cell starts at one of its neighbors.
    for (const Edge& edge : graph_.neighbors(cell)) {
        graph_.setEdgeWeight(edge.to, cell, terrainCost(newTerrain));
    }
}
