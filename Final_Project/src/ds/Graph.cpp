/**
 * @file Graph.cpp
 * @brief Adjacency-list graph implementation. See Graph.h for the design notes.
 */
#include "ds/Graph.h"

#include <stdexcept>
#include <string>

Graph::Graph(int vertexCount) : edgeCount_(0) {
    if (vertexCount < 0) throw std::invalid_argument("Graph: vertex count cannot be negative");
    // One empty edge list per vertex. The outer array never grows after this.
    adj_ = DynamicArray<DynamicArray<Edge>>(static_cast<std::size_t>(vertexCount));
}

void Graph::checkVertex(int v) const {
    if (v < 0 || v >= vertexCount()) {
        throw std::out_of_range("Graph: vertex " + std::to_string(v) + " does not exist");
    }
}

void Graph::addEdge(int from, int to, int weight) {
    checkVertex(from);
    checkVertex(to);
    if (from == to) throw std::invalid_argument("Graph: self-loops are not allowed");
    if (weight < 0) throw std::invalid_argument("Graph: edge weights must be non-negative");
    adj_[static_cast<std::size_t>(from)].push_back(Edge{to, weight});
    ++edgeCount_;
}

void Graph::addUndirectedEdge(int a, int b, int weightAtoB, int weightBtoA) {
    addEdge(a, b, weightAtoB);
    addEdge(b, a, weightBtoA);
}

bool Graph::hasEdge(int from, int to) const { return edgeWeight(from, to) != -1; }

int Graph::edgeWeight(int from, int to) const {
    checkVertex(from);
    checkVertex(to);
    for (const Edge& e : adj_[static_cast<std::size_t>(from)]) {
        if (e.to == to) return e.weight;
    }
    return -1;
}

bool Graph::setEdgeWeight(int from, int to, int weight) {
    checkVertex(from);
    checkVertex(to);
    if (weight < 0) throw std::invalid_argument("Graph: edge weights must be non-negative");
    for (Edge& e : adj_[static_cast<std::size_t>(from)]) {
        if (e.to == to) {
            e.weight = weight;
            return true;
        }
    }
    return false;
}

const DynamicArray<Edge>& Graph::neighbors(int v) const {
    checkVertex(v);
    return adj_[static_cast<std::size_t>(v)];
}

int Graph::degree(int v) const {
    checkVertex(v);
    return static_cast<int>(adj_[static_cast<std::size_t>(v)].size());
}
