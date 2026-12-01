#ifndef GRAPH_H
#define GRAPH_H

#include <iostream>
#include <string>
#include "sqll.h" // stack and queue (linked list) for traversals

using namespace std;

struct vertex;

// an edge in a vertex's neighbor (adjacency) list
struct edge
{
    vertex* dest;  // the vertex this edge points to
    edge* eNext;   // next edge in the list
    int weight;    // weighted graph
};

// a vertex in the vertex linked list
struct vertex
{
    char data;
    vertex* vNext; // next vertex
    edge* aHead;   // head of this vertex's adjacency list
};

// Union-Find (Disjoint Set Union) that uses ONE array for both parent and size.
//   parent[i] <  0 : i is a root and -parent[i] is the size of its set
//   parent[i] >= 0 : parent[i] is the parent of i
class DSU
{
    private:
        int* parent;
        int n;

    public:
        DSU(int size);
        ~DSU();

        int find(int x);             // returns the root of x (with path compression)
        bool unite(int a, int b);    // union by size; false if already in the same set
        int size(int x);             // size of the set containing x
};

class Graph
{
    private:
        vertex* vertices; // head of the vertex linked list
        int** adjMatrix;  // adjacency matrix
        bool* visited;    // for traversal
        int maxVertices;  // limit
        int numVertices;  // current number of vertices

        vertex* findVertex(char data);          // helper: locate a vertex by its label
        bool vertexExists(int index);           // helper: is vertex 'A'+index in the graph?
        void resetVisited();                    // helper: set every visited[] to false

    public:
        Graph(int maxV);
        ~Graph();

        // core operations
        void addVertex(char data);
        void addEdge(char src, char dest, int weight);
        void removeVertex(char data);
        void removeEdge(char src, char dest);

        // display
        void displayList();
        void displayAdjMatrix();

        // traversal algorithms
        void bfsL(char start);
        void bfsM(char start);
        void dfsL(char start);
        void dfsM(char start);

        // Union-Find algorithms
        bool detectCycle();
        int connectedComponents();
};

#endif
