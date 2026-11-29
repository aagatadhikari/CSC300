/**
 * @file Graph.h
 * @brief Weighted directed graph stored as adjacency lists.
 *
 * HOW IT WORKS
 *   adj_[v] is a DynamicArray<Edge> holding every edge that leaves vertex v.
 *
 *     vertex 0: -> (1, w=1) -> (4, w=5)
 *     vertex 1: -> (0, w=1)
 *     vertex 4: -> (0, w=1)
 *
 * HOW THE MAZE MAPS ONTO IT
 *   Each maze cell is a vertex, numbered  id = row * cols + col.
 *   Each open passage between two neighboring cells is a PAIR of directed
 *   edges. The weight of an edge is the cost of ENTERING its destination
 *   cell (1 for ground, 5 for mud, 10 for water), so u->v and v->u can have
 *   different weights. Walls are simply missing edges.
 *
 *   Keeping the maze as a general graph means BFS, DFS, Dijkstra, A* and
 *   Greedy never look at rows, columns or walls. They would work unchanged on
 *   a road map or a subway network.
 *
 * WHY ADJACENCY LISTS AND NOT AN ADJACENCY MATRIX
 *   A cell has at most 4 neighbors, so E <= 4V. Lists use O(V + E) memory and
 *   visiting a vertex's neighbors costs O(degree) = O(1) here. A matrix uses
 *   O(V^2) memory: a 300 x 300 maze has 90,000 cells, so a matrix would need
 *   8.1 billion entries, and scanning one row for neighbors would cost O(V).
 *
 * COMPLEXITY
 *   addEdge ....................... O(1) amortized
 *   neighbors / degree ............ O(1)
 *   hasEdge / edgeWeight .......... O(degree)  (at most 4 in a maze)
 */
#ifndef GRAPH_H
#define GRAPH_H

#include <cstddef>

#include "ds/DynamicArray.h"

/** One directed edge: where it goes and what it costs to take. */
struct Edge {
    int to = -1;
    int weight = 0;
};

class Graph {
public:
    /** Creates a graph with `vertexCount` vertices (0 .. vertexCount-1) and no edges. */
    explicit Graph(int vertexCount = 0);

    int vertexCount() const { return static_cast<int>(adj_.size()); }

    /** Number of directed edges. A maze passage counts as two. */
    std::size_t edgeCount() const { return edgeCount_; }

    /**
     * Adds the directed edge from -> to. Throws std::out_of_range for a bad
     * vertex and std::invalid_argument for a self-loop or a negative weight
     * (Dijkstra and A* are only correct with non-negative weights).
     * Does NOT check for duplicates; callers that care use hasEdge first.
     */
    void addEdge(int from, int to, int weight);

    /** Adds a -> b with weightAtoB and b -> a with weightBtoA. */
    void addUndirectedEdge(int a, int b, int weightAtoB, int weightBtoA);

    /** True if the edge from -> to exists. O(degree). */
    bool hasEdge(int from, int to) const;

    /** Weight of from -> to, or -1 if there is no such edge. O(degree). */
    int edgeWeight(int from, int to) const;

    /** Changes the weight of an existing edge. Returns false if the edge does not exist. */
    bool setEdgeWeight(int from, int to, int weight);

    /** Every edge leaving `v`. O(1). */
    const DynamicArray<Edge>& neighbors(int v) const;

    /** Number of edges leaving `v`. O(1). */
    int degree(int v) const;

private:
    void checkVertex(int v) const;

    DynamicArray<DynamicArray<Edge>> adj_;  // adj_[v] = outgoing edges of v
    std::size_t edgeCount_;
};

#endif  // GRAPH_H
