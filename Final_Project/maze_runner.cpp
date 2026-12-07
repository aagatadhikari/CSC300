/*
 * =============================================================================
 *  MAZE RUNNER  -  CSC 300 Data Structures Final Project
 * =============================================================================
 *  Builds a random maze and solves it with four search algorithms, so you can
 *  compare how each data structure changes the search. The whole program is
 *  this one file.
 *
 *  Compile:  g++ -std=c++17 maze_runner.cpp -o maze_runner
 *  Run:      ./maze_runner              (Windows cmd: maze_runner)
 *
 *  Five data structures, all written from scratch (no STL containers):
 *    1. Stack    - carves the maze, runs DFS, rebuilds the route found
 *    2. Queue    - runs Breadth-First Search (BFS)
 *    3. MinHeap  - runs Dijkstra and A* (always picks the cheapest cell next)
 *    4. HashMap  - Dijkstra's and A*'s cost table: cell -> cheapest cost so far
 *    5. Graph    - the maze itself: cells are vertices, open passages are edges
 * =============================================================================
 */
#include <chrono>
#include <cstdlib>
#include <ctime>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>
#include <utility>
using namespace std;

const int GROUND_COST = 1;                // stepping onto a normal cell costs 1
const int MUD_COST = 5;                   // stepping onto mud (~~) costs 5
const int MAX_SIDE = 30;                  // biggest maze (rows or columns) we draw
const unsigned int DEFAULT_SEED = 2020;   // the maze you see when the program starts

// -----------------------------------------------------------------------------
// Random numbers: our own tiny generator, so the same seed builds the same maze
// on every computer (rand() gives different numbers on Windows, Mac and Linux).
// -----------------------------------------------------------------------------
unsigned int randomState = 1;

int randomInt(int n) {   // a random whole number from 0 to n - 1
    randomState = randomState * 1103515245u + 12345u;
    return (randomState / 65536) % n;
}

// -----------------------------------------------------------------------------
// Input helpers
// -----------------------------------------------------------------------------
// Reads one typed line. Returns false when there is no more input.
bool readLine(string& line) {
    if (!getline(cin, line)) return false;
    if (!line.empty() && line[line.size() - 1] == '\r') line.erase(line.size() - 1);
    return true;
}

// Turns text like "12" into a number; anything else gives `fallback`.
int toNumber(const string& text, int fallback) {
    try {
        return stoi(text);
    } catch (...) {
        return fallback;
    }
}

int clampInt(int value, int low, int high) {
    if (value < low) return low;
    if (value > high) return high;
    return value;
}

// =============================================================================
// 1. STACK - last in, first out
//    An array that doubles when it is full. The top is the end of the array,
//    so push and pop are O(1) (push is O(1) on average, counting the resizes).
// =============================================================================
class Stack {
public:
    Stack() : data(new int[8]), count(0), capacity(8) {}
    ~Stack() { delete[] data; }
    Stack(const Stack&) = delete;              // never copied, so the array
    Stack& operator=(const Stack&) = delete;   // can never be deleted twice

    void push(int value) {
        if (count == capacity) grow();
        data[count] = value;
        count++;
    }

    int pop() {
        if (isEmpty()) throw runtime_error("pop() on an empty stack");
        count--;
        return data[count];
    }

    int top() const {
        if (isEmpty()) throw runtime_error("top() on an empty stack");
        return data[count - 1];
    }

    bool isEmpty() const { return count == 0; }
    int size() const { return count; }

private:
    void grow() {   // O(n), but it only happens when the array is full
        int* bigger = new int[capacity * 2];
        for (int i = 0; i < count; i++) bigger[i] = data[i];
        delete[] data;
        data = bigger;
        capacity = capacity * 2;
    }

    int* data;
    int count;      // values stored
    int capacity;   // values that fit before we must grow
};

// =============================================================================
// 2. QUEUE - first in, first out
//    A circular array. `front` is where the next value leaves; a new value goes
//    in at (front + count) % capacity, wrapping around to index 0. Nothing is
//    ever shifted, so enqueue and dequeue are O(1).
// =============================================================================
class Queue {
public:
    Queue() : data(new int[8]), front(0), count(0), capacity(8) {}
    ~Queue() { delete[] data; }
    Queue(const Queue&) = delete;
    Queue& operator=(const Queue&) = delete;

    void enqueue(int value) {
        if (count == capacity) grow();
        data[(front + count) % capacity] = value;
        count++;
    }

    int dequeue() {
        if (isEmpty()) throw runtime_error("dequeue() on an empty queue");
        int value = data[front];
        front = (front + 1) % capacity;
        count--;
        return value;
    }

    bool isEmpty() const { return count == 0; }
    int size() const { return count; }

private:
    void grow() {   // copy the values out in order, so the new array starts at index 0
        int* bigger = new int[capacity * 2];
        for (int i = 0; i < count; i++) bigger[i] = data[(front + i) % capacity];
        delete[] data;
        data = bigger;
        capacity = capacity * 2;
        front = 0;
    }

    int* data;
    int front;      // index of the value that leaves next
    int count;
    int capacity;
};

// =============================================================================
// 3. MIN-HEAP - a priority queue that always hands back the smallest priority
//    A complete binary tree stored in an array:
//        parent of i = (i - 1) / 2       children of i = 2i + 1 and 2i + 2
//    Every parent is <= its children, so the smallest item is always at [0].
//    push and pop walk one path up or down the tree: O(log n).
// =============================================================================
struct HeapItem {
    int priority;   // smaller comes out first
    int value;      // what is stored (a cell number)
};

class MinHeap {
public:
    MinHeap() : data(new HeapItem[8]), count(0), capacity(8) {}
    ~MinHeap() { delete[] data; }
    MinHeap(const MinHeap&) = delete;
    MinHeap& operator=(const MinHeap&) = delete;

    void push(int priority, int value) {
        if (count == capacity) grow();
        data[count].priority = priority;
        data[count].value = value;
        int i = count;
        count++;
        // Sift up: swap with the parent while smaller than it.
        while (i > 0 && data[i].priority < data[(i - 1) / 2].priority) {
            swap(data[i], data[(i - 1) / 2]);
            i = (i - 1) / 2;
        }
    }

    HeapItem pop() {
        if (isEmpty()) throw runtime_error("pop() on an empty heap");
        HeapItem smallest = data[0];
        count--;
        data[0] = data[count];   // move the last item to the top...
        int i = 0;
        while (true) {           // ...then sift down: swap with the smaller child while bigger
            int leftChild = 2 * i + 1;
            int rightChild = 2 * i + 2;
            int smaller = i;
            if (leftChild < count && data[leftChild].priority < data[smaller].priority) smaller = leftChild;
            if (rightChild < count && data[rightChild].priority < data[smaller].priority) smaller = rightChild;
            if (smaller == i) break;
            swap(data[i], data[smaller]);
            i = smaller;
        }
        return smallest;
    }

    bool isEmpty() const { return count == 0; }
    int size() const { return count; }

private:
    void grow() {
        HeapItem* bigger = new HeapItem[capacity * 2];
        for (int i = 0; i < count; i++) bigger[i] = data[i];
        delete[] data;
        data = bigger;
        capacity = capacity * 2;
    }

    HeapItem* data;
    int count;
    int capacity;
};

// =============================================================================
// 4. HASH MAP - key -> value, using separate chaining
//    Dijkstra and A* use it as their cost table: for every cell they have
//    reached, the cheapest cost found so far.
//    It is an array of buckets, each one a linked list. A key goes in bucket
//    key % bucketCount; keys that land in the same bucket (a collision) share
//    its list. When the map gets 3/4 full, the bucket array doubles and every
//    entry moves to its new bucket (rehashing), so the lists stay short:
//    put, get and remove are O(1) on average.
// =============================================================================
class HashMap {
public:
    HashMap() : buckets(new Node*[8]()), bucketCount(8), count(0) {}
    ~HashMap() {
        for (int b = 0; b < bucketCount; b++) {
            Node* node = buckets[b];
            while (node != nullptr) {
                Node* next = node->next;
                delete node;
                node = next;
            }
        }
        delete[] buckets;
    }
    HashMap(const HashMap&) = delete;
    HashMap& operator=(const HashMap&) = delete;

    // Adds the key, or replaces its value if the key is already there.
    void put(int key, int value) {
        Node* node = findNode(key);
        if (node != nullptr) {
            node->value = value;
            return;
        }
        if (count + 1 > bucketCount * 3 / 4) rehash();   // keep the load factor <= 0.75
        int b = bucketOf(key);
        buckets[b] = new Node{key, value, buckets[b]};    // the new node goes first in its list
        count++;
    }

    // Copies the key's value into `value`. Returns false if the key is not there.
    bool get(int key, int& value) const {
        Node* node = findNode(key);
        if (node == nullptr) return false;
        value = node->value;
        return true;
    }

    // Deletes the key. Returns false if it was not there.
    bool remove(int key) {
        int b = bucketOf(key);
        Node* previous = nullptr;
        for (Node* node = buckets[b]; node != nullptr; node = node->next) {
            if (node->key == key) {
                if (previous == nullptr) buckets[b] = node->next;   // it was first in its list
                else previous->next = node->next;
                delete node;
                count--;
                return true;
            }
            previous = node;
        }
        return false;
    }

    int size() const { return count; }

private:
    struct Node {
        int key;
        int value;
        Node* next;   // the next node in the same bucket
    };

    // The hash function. Cells are numbered 0, 1, 2, ... so key % bucketCount
    // spreads them evenly. (unsigned makes negative keys work too.)
    int bucketOf(int key) const { return (unsigned int)key % (unsigned int)bucketCount; }

    Node* findNode(int key) const {
        for (Node* node = buckets[bucketOf(key)]; node != nullptr; node = node->next) {
            if (node->key == key) return node;
        }
        return nullptr;
    }

    // Doubles the bucket array and moves every node into its new bucket.
    void rehash() {
        Node** old = buckets;
        int oldCount = bucketCount;
        bucketCount = bucketCount * 2;
        buckets = new Node*[bucketCount]();
        for (int b = 0; b < oldCount; b++) {
            Node* node = old[b];
            while (node != nullptr) {
                Node* next = node->next;
                int newBucket = bucketOf(node->key);
                node->next = buckets[newBucket];
                buckets[newBucket] = node;
                node = next;
            }
        }
        delete[] old;
    }

    Node** buckets;
    int bucketCount;
    int count;   // entries stored
};

// =============================================================================
// 5. GRAPH - adjacency lists
//    head[v] points to a linked list with one Edge for each passage leaving v.
//    A maze cell has at most 4 neighbors, so the lists are short and memory is
//    O(V + E). (An adjacency matrix would need V x V entries.)
// =============================================================================
struct Edge {
    int to;       // the neighbor this edge leads to
    int weight;   // the cost of moving there
    Edge* next;   // the next edge in the same list
};

class Graph {
public:
    explicit Graph(int vertexCount) : head(new Edge*[vertexCount]()), vertices(vertexCount) {}
    ~Graph() {
        for (int v = 0; v < vertices; v++) {
            Edge* edge = head[v];
            while (edge != nullptr) {
                Edge* next = edge->next;
                delete edge;
                edge = next;
            }
        }
        delete[] head;
    }
    Graph(const Graph&) = delete;
    Graph& operator=(const Graph&) = delete;

    void addEdge(int from, int to, int weight) {   // O(1): add it at the front of the list
        head[from] = new Edge{to, weight, head[from]};
    }

    bool hasEdge(int from, int to) const {         // O(number of neighbors), at most 4 here
        for (Edge* edge = head[from]; edge != nullptr; edge = edge->next) {
            if (edge->to == to) return true;
        }
        return false;
    }

    Edge* neighbors(int v) const { return head[v]; }   // the first edge in v's list
    int size() const { return vertices; }

private:
    Edge** head;
    int vertices;
};

// =============================================================================
// THE MAZE
//    Cells are numbered row by row: cell = row * cols + col. Each cell is a
//    vertex of the graph, and each open passage between two neighboring cells
//    is a pair of edges, one each way. An edge's weight is the cost of stepping
//    ONTO the cell it leads to: 1 for ground, 5 for mud.
// =============================================================================
class Maze {
public:
    int rows, cols;
    unsigned int seed;
    int* cost;      // cost[cell] = the price of stepping onto that cell
    Graph graph;

    // carve = false leaves every wall standing (the tests build their own mazes).
    Maze(int numRows, int numCols, unsigned int randomSeed, bool carve = true);
    ~Maze() { delete[] cost; }
    Maze(const Maze&) = delete;
    Maze& operator=(const Maze&) = delete;

    int cells() const { return rows * cols; }
    int start() const { return 0; }                // top-left corner
    int goal() const { return rows * cols - 1; }   // bottom-right corner

    // Knocks down the wall between two neighboring cells.
    void connect(int a, int b) {
        graph.addEdge(a, b, cost[b]);
        graph.addEdge(b, a, cost[a]);
    }

    // The cell next to `cell` in direction 'U', 'D', 'L' or 'R', or -1 past the edge.
    int neighbor(int cell, char direction) const {
        int row = cell / cols, col = cell % cols;
        if (direction == 'U' && row > 0) return cell - cols;
        if (direction == 'D' && row < rows - 1) return cell + cols;
        if (direction == 'L' && col > 0) return cell - 1;
        if (direction == 'R' && col < cols - 1) return cell + 1;
        return -1;
    }
};

Maze::Maze(int numRows, int numCols, unsigned int randomSeed, bool carve)
    : rows(numRows), cols(numCols), seed(randomSeed), cost(new int[numRows * numCols]),
      graph(numRows * numCols) {
    for (int cell = 0; cell < cells(); cell++) cost[cell] = GROUND_COST;
    if (!carve) return;
    randomState = randomSeed;

    // 1. Mud: about one cell in six, never the start or the goal.
    for (int cell = 0; cell < cells(); cell++) {
        if (cell == start() || cell == goal()) continue;
        if (randomInt(6) == 0) cost[cell] = MUD_COST;
    }

    // 2. Carve the maze with a STACK (a "recursive backtracker" without recursion).
    //    The stack holds the path being carved: knock down the wall to a random
    //    unvisited neighbor and push it; at a dead end, pop to back up.
    bool* visited = new bool[cells()];
    for (int cell = 0; cell < cells(); cell++) visited[cell] = false;
    Stack path;
    path.push(start());
    visited[start()] = true;
    const char directions[4] = {'U', 'D', 'L', 'R'};
    while (!path.isEmpty()) {
        int cell = path.top();
        int options[4];
        int optionCount = 0;
        for (int d = 0; d < 4; d++) {
            int next = neighbor(cell, directions[d]);
            if (next != -1 && !visited[next]) {
                options[optionCount] = next;
                optionCount++;
            }
        }
        if (optionCount == 0) {   // dead end: back up
            path.pop();
            continue;
        }
        int next = options[randomInt(optionCount)];
        connect(cell, next);
        visited[next] = true;
        path.push(next);
    }
    delete[] visited;

    // 3. Knock down about 1 in 10 of the walls left, so there is more than one route.
    for (int cell = 0; cell < cells(); cell++) {
        int right = neighbor(cell, 'R');
        int down = neighbor(cell, 'D');
        if (right != -1 && !graph.hasEdge(cell, right) && randomInt(10) == 0) connect(cell, right);
        if (down != -1 && !graph.hasEdge(cell, down) && randomInt(10) == 0) connect(cell, down);
    }
}

// =============================================================================
// SEARCH ALGORITHMS
//    All four run the same loop and differ only in the FRONTIER, the data
//    structure holding cells that were found but not explored yet:
//        BFS - Queue (oldest first)         DFS - Stack (newest first)
//        Dijkstra and A* - MinHeap (cheapest first)
//    Each search fills two arrays the caller provides, one slot per cell:
//        parent[cell]   - the cell it was reached from (-1 = not reached)
//        explored[cell] - true once the cell was taken out of the frontier
// =============================================================================
struct Result {
    bool found;     // was the goal reached?
    int steps;      // moves on the route
    int cost;       // total cost of the route
    int explored;   // cells taken out of the frontier
};

const int ALGORITHMS = 4;
const string NAMES[ALGORITHMS] = {"BFS (Queue)", "DFS (Stack)", "Dijkstra (Min-Heap)", "A* (Min-Heap)"};

void clearSearch(const Maze& maze, int* parent, bool* explored) {
    for (int cell = 0; cell < maze.cells(); cell++) {
        parent[cell] = -1;
        explored[cell] = false;
    }
}

// Follows the parent links back from the goal to count the route's steps and cost.
void measureRoute(const Maze& maze, const int* parent, int start, int goal, Result& result) {
    result.steps = 0;
    result.cost = 0;
    if (!result.found) return;
    for (int cell = goal; cell != start; cell = parent[cell]) {
        result.steps++;
        result.cost += maze.cost[cell];
    }
}

// BFS - the frontier is a QUEUE. Cells leave in the order they were found, so the
// search spreads out one step at a time: the first route to reach the goal has
// the FEWEST STEPS. BFS ignores mud, so that route is not always the cheapest.
Result bfs(const Maze& maze, int start, int goal, int* parent, bool* explored) {
    clearSearch(maze, parent, explored);
    Result result = {false, 0, 0, 0};
    Queue frontier;
    frontier.enqueue(start);
    parent[start] = start;
    while (!frontier.isEmpty()) {
        int cell = frontier.dequeue();
        explored[cell] = true;
        result.explored++;
        if (cell == goal) {
            result.found = true;
            break;
        }
        for (Edge* edge = maze.graph.neighbors(cell); edge != nullptr; edge = edge->next) {
            if (parent[edge->to] == -1) {   // not reached before
                parent[edge->to] = cell;
                frontier.enqueue(edge->to);
            }
        }
    }
    measureRoute(maze, parent, start, goal, result);
    return result;
}

// DFS - the frontier is a STACK. The newest cell found is explored first, so DFS
// follows one corridor until it is stuck, then backs up. It finds A route,
// usually not a short one.
Result dfs(const Maze& maze, int start, int goal, int* parent, bool* explored) {
    clearSearch(maze, parent, explored);
    Result result = {false, 0, 0, 0};
    Stack frontier;
    frontier.push(start);
    parent[start] = start;
    while (!frontier.isEmpty()) {
        int cell = frontier.pop();
        if (explored[cell]) continue;   // a cell can be pushed twice; explore it once
        explored[cell] = true;
        result.explored++;
        if (cell == goal) {
            result.found = true;
            break;
        }
        for (Edge* edge = maze.graph.neighbors(cell); edge != nullptr; edge = edge->next) {
            if (!explored[edge->to]) {
                parent[edge->to] = cell;
                frontier.push(edge->to);
            }
        }
    }
    measureRoute(maze, parent, start, goal, result);
    return result;
}

// A*'s guess of the cost still to go: the rows plus columns between the cell and
// the goal (Manhattan distance). Every move costs at least 1, so the guess is
// never too high, and that is what keeps A*'s route the cheapest one.
int estimate(const Maze& maze, int cell, int goal) {
    return abs(cell / maze.cols - goal / maze.cols) + abs(cell % maze.cols - goal % maze.cols);
}

// Dijkstra (useEstimate = false) and A* (useEstimate = true) - the frontier is a
// MIN-HEAP that always hands back the cell with the smallest priority:
//     Dijkstra:  priority = cost so far              -> the CHEAPEST route
//     A*:        priority = cost so far + estimate   -> same cost, fewer cells explored
// The HASH MAP costSoFar remembers the cheapest cost found so far for every cell
// reached. When a cheaper way to a cell is found, the cell is pushed again; the
// older, more expensive copy is skipped when it comes out ("lazy deletion").
Result cheapest(const Maze& maze, int start, int goal, bool useEstimate, int* parent, bool* explored) {
    clearSearch(maze, parent, explored);
    Result result = {false, 0, 0, 0};
    HashMap costSoFar;   // cell -> cheapest cost found so far
    MinHeap frontier;
    costSoFar.put(start, 0);
    parent[start] = start;
    frontier.push(0, start);
    while (!frontier.isEmpty()) {
        int cell = frontier.pop().value;
        if (explored[cell]) continue;   // an old, more expensive copy
        explored[cell] = true;
        result.explored++;
        if (cell == goal) {
            result.found = true;
            break;
        }
        int cellCost = 0;
        costSoFar.get(cell, cellCost);
        for (Edge* edge = maze.graph.neighbors(cell); edge != nullptr; edge = edge->next) {
            int newCost = cellCost + edge->weight;
            int knownCost = 0;
            bool seenBefore = costSoFar.get(edge->to, knownCost);
            if (!seenBefore || newCost < knownCost) {   // the first way to this neighbor, or a cheaper one
                costSoFar.put(edge->to, newCost);
                parent[edge->to] = cell;
                int priority = newCost;
                if (useEstimate) priority += estimate(maze, edge->to, goal);
                frontier.push(priority, edge->to);
            }
        }
    }
    measureRoute(maze, parent, start, goal, result);
    return result;
}

// Runs algorithm number `which`: 0 BFS, 1 DFS, 2 Dijkstra, 3 A*.
Result runSearch(int which, const Maze& maze, int start, int goal, int* parent, bool* explored) {
    if (which == 0) return bfs(maze, start, goal, parent, explored);
    if (which == 1) return dfs(maze, start, goal, parent, explored);
    return cheapest(maze, start, goal, which == 3, parent, explored);
}

// The parent links run from the goal BACK to the start. Pushing them on a STACK
// and popping them gives the route in the right order, start to goal.
string routeAsMoves(const Maze& maze, const int* parent, int start, int goal) {
    Stack route;
    for (int cell = goal; cell != start; cell = parent[cell]) route.push(cell);
    string moves;
    int current = start;
    while (!route.isEmpty()) {
        int next = route.pop();
        if (next == current - maze.cols) moves += 'U';
        else if (next == current + maze.cols) moves += 'D';
        else if (next == current - 1) moves += 'L';
        else moves += 'R';
        current = next;
    }
    return moves;
}

// =============================================================================
// DRAWING
//    The picture is a grid of (2 x rows + 1) by (2 x cols + 1) squares: cells
//    sit at odd positions, and the squares between them are walls or open
//    passages. Each square is printed two characters wide.
//      explored - cells to show as ".." (or nullptr)
//      parent   - parent links of the route to draw from the goal back (or nullptr)
// =============================================================================
void drawMaze(const Maze& maze, const bool* explored, const int* parent) {
    if (maze.rows > MAX_SIDE || maze.cols > MAX_SIDE) {
        cout << "(This maze is too big to draw.)\n";
        return;
    }
    char square[2 * MAX_SIDE + 1][2 * MAX_SIDE + 1];
    int height = 2 * maze.rows + 1;
    int width = 2 * maze.cols + 1;

    // 1. Walls everywhere.
    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) square[y][x] = '#';
    }

    // 2. Open each cell, and the passages to its right and below it.
    for (int cell = 0; cell < maze.cells(); cell++) {
        int y = 2 * (cell / maze.cols) + 1;
        int x = 2 * (cell % maze.cols) + 1;
        square[y][x] = ' ';
        if (explored != nullptr && explored[cell]) square[y][x] = '.';
        if (maze.cost[cell] == MUD_COST) square[y][x] = '~';
        int right = maze.neighbor(cell, 'R');
        int down = maze.neighbor(cell, 'D');
        if (right != -1 && maze.graph.hasEdge(cell, right)) square[y][x + 1] = ' ';
        if (down != -1 && maze.graph.hasEdge(cell, down)) square[y + 1][x] = ' ';
    }

    // 3. The route: follow the parent links back from the goal, marking every
    //    cell and the passage it was entered through.
    if (parent != nullptr && parent[maze.goal()] != -1) {
        for (int cell = maze.goal(); cell != maze.start(); cell = parent[cell]) {
            int from = parent[cell];
            int y = 2 * (cell / maze.cols) + 1, x = 2 * (cell % maze.cols) + 1;
            int fromY = 2 * (from / maze.cols) + 1, fromX = 2 * (from % maze.cols) + 1;
            square[y][x] = (maze.cost[cell] == MUD_COST) ? '+' : '*';
            square[(y + fromY) / 2][(x + fromX) / 2] = '*';
        }
    }

    // 4. Start and goal.
    square[2 * (maze.start() / maze.cols) + 1][2 * (maze.start() % maze.cols) + 1] = 'S';
    square[2 * (maze.goal() / maze.cols) + 1][2 * (maze.goal() % maze.cols) + 1] = 'G';

    // 5. Print every square two characters wide.
    for (int y = 0; y < height; y++) {
        string line;
        for (int x = 0; x < width; x++) {
            switch (square[y][x]) {
                case '#': line += "##"; break;
                case '.': line += ".."; break;
                case '~': line += "~~"; break;
                case '*': line += "**"; break;
                case '+': line += "++"; break;
                case 'S': line += "S "; break;
                case 'G': line += "G "; break;
                default:  line += "  "; break;
            }
        }
        cout << line << "\n";
    }
}

// =============================================================================
// SCREENS
// =============================================================================
void showMaze(const Maze& maze) {
    cout << "\n";
    drawMaze(maze, nullptr, nullptr);
    cout << "S start   G goal   ~~ mud (costs 5 to step on; everything else costs 1)\n";
}

void showSolution(const Maze& maze, int which) {
    int* parent = new int[maze.cells()];
    bool* explored = new bool[maze.cells()];
    Result result = runSearch(which, maze, maze.start(), maze.goal(), parent, explored);

    cout << "\n=== " << NAMES[which] << " ===\n";
    drawMaze(maze, explored, parent);
    cout << "S start  G goal  ~~ mud (cost 5)  .. explored  ** route  ++ route through mud\n\n";
    if (result.found) {
        cout << "Route: " << result.steps << " steps, total cost " << result.cost << "\n";
        cout << "Explored " << result.explored << " of " << maze.cells() << " cells\n";
        cout << "Moves: " << routeAsMoves(maze, parent, maze.start(), maze.goal()) << "\n";
    } else {
        cout << "There is no route to the goal.\n";
    }
    delete[] parent;
    delete[] explored;
}

void compareAll(const Maze& maze) {
    int* parent = new int[maze.cells()];
    bool* explored = new bool[maze.cells()];
    Result r[ALGORITHMS];
    cout << "\n" << left << setw(22) << "Algorithm" << right << setw(7) << "Steps" << setw(7) << "Cost"
         << setw(11) << "Explored" << "\n";
    for (int i = 0; i < ALGORITHMS; i++) {
        r[i] = runSearch(i, maze, maze.start(), maze.goal(), parent, explored);
        cout << left << setw(22) << NAMES[i] << right << setw(7) << r[i].steps << setw(7) << r[i].cost
             << setw(11) << r[i].explored << "\n";
    }
    delete[] parent;
    delete[] explored;

    cout << "\nWhat this shows:\n";
    if (r[0].cost > r[2].cost) {
        cout << " - BFS's route has the fewest steps (" << r[0].steps << ") but costs " << r[0].cost
             << ", because BFS ignores mud.\n";
    } else {
        cout << " - Here the route with the fewest steps is also the cheapest.\n";
    }
    cout << " - Dijkstra and A* find the cheapest route: cost " << r[2].cost << ".\n";
    cout << " - A* explored " << r[3].explored << " cells instead of Dijkstra's " << r[2].explored
         << ": its estimate steers it toward the goal.\n";
    cout << " - DFS's route took " << r[1].steps << " steps: it follows one corridor at a time.\n";
}

// =============================================================================
// TESTS - normal and edge cases for every data structure and every search
// =============================================================================
int testsPassed = 0, testsFailed = 0;

void check(bool ok, const string& what) {
    if (ok) testsPassed++;
    else testsFailed++;
    cout << (ok ? "  PASS  " : "  FAIL  ") << what << "\n";
}

void runTests() {
    testsPassed = 0;
    testsFailed = 0;

    cout << "\nStack\n";
    {
        Stack s;
        check(s.isEmpty(), "a new stack is empty");
        for (int i = 1; i <= 100; i++) s.push(i);   // starts with room for 8, so it grows 4 times
        check(s.size() == 100 && s.top() == 100, "grows past its starting size (100 pushes)");
        check(s.pop() == 100 && s.pop() == 99, "pops in last-in, first-out order");
        Stack empty;
        bool threw = false;
        try { empty.pop(); } catch (const runtime_error&) { threw = true; }
        check(threw, "pop on an empty stack throws an error");
    }

    cout << "\nQueue\n";
    {
        Queue q;
        for (int i = 0; i < 6; i++) q.enqueue(i);    // fills slots 0-5 of 8
        for (int i = 0; i < 4; i++) q.dequeue();     // the front moves up to slot 4
        for (int i = 6; i < 20; i++) q.enqueue(i);   // wraps past the end, then grows
        bool inOrder = true;
        for (int i = 4; i < 20; i++) {
            if (q.dequeue() != i) inOrder = false;
        }
        check(inOrder, "keeps first-in, first-out order through wrap-around and growth");
        check(q.isEmpty(), "is empty after everything is removed");
        bool threw = false;
        try { q.dequeue(); } catch (const runtime_error&) { threw = true; }
        check(threw, "dequeue on an empty queue throws an error");
    }

    cout << "\nMin-heap\n";
    {
        MinHeap h;
        for (int i = 0; i < 50; i++) h.push((i * 37) % 50, i);   // 0 to 49 in a scrambled order
        h.push(7, 100);                                         // plus a duplicate priority
        bool sorted = true;
        int previous = -1, popped = 0;
        while (!h.isEmpty()) {
            int priority = h.pop().priority;
            if (priority < previous) sorted = false;
            previous = priority;
            popped++;
        }
        check(sorted && popped == 51, "51 items (one duplicate) come out smallest first");
        bool threw = false;
        try { h.pop(); } catch (const runtime_error&) { threw = true; }
        check(threw, "pop on an empty heap throws an error");
    }

    cout << "\nHash map\n";
    {
        HashMap m;
        int value = 0;
        check(!m.get(42, value), "a missing key is not found");
        m.put(5, 10);
        m.put(13, 20);   // 13 % 8 = 5, the same bucket as 5: a collision
        m.put(5, 30);    // the same key again: replaces the value
        check(m.size() == 2 && m.get(5, value) && value == 30 && m.get(13, value) && value == 20,
              "a collision (5 and 13) keeps both keys; putting a key again replaces its value");
        check(m.remove(5) && !m.get(5, value) && m.get(13, value) && !m.remove(5),
              "remove deletes only that key, and only once");
        m.put(-3, 7);
        check(m.get(-3, value) && value == 7, "a negative key works too");
        for (int i = 0; i < 1000; i++) m.put(i * 7, i);   // forces several rehashes
        bool allFound = true;
        for (int i = 0; i < 1000; i++) {
            if (!m.get(i * 7, value) || value != i) allFound = false;
        }
        check(allFound, "1000 keys are all still found after rehashing");
    }

    cout << "\nGraph\n";
    {
        Graph g(3);
        g.addEdge(0, 1, 5);
        check(g.hasEdge(0, 1) && !g.hasEdge(1, 0), "edges are one-way (adding 0->1 does not add 1->0)");
        check(g.neighbors(2) == nullptr, "a vertex with no edges has an empty list");
    }

    cout << "\nMaze and searches\n";
    {
        Maze a(8, 8, 42), b(8, 8, 42);
        bool same = true;
        for (int cell = 0; cell < a.cells(); cell++) {
            int right = a.neighbor(cell, 'R'), down = a.neighbor(cell, 'D');
            if (a.cost[cell] != b.cost[cell]) same = false;
            if (right != -1 && a.graph.hasEdge(cell, right) != b.graph.hasEdge(cell, right)) same = false;
            if (down != -1 && a.graph.hasEdge(cell, down) != b.graph.hasEdge(cell, down)) same = false;
        }
        check(same, "the same seed always builds the same maze");

        Maze small(6, 8, 99);
        int parent[48];
        bool explored[48];
        bool allReachable = true;
        for (int cell = 0; cell < small.cells(); cell++) {
            if (!bfs(small, small.start(), cell, parent, explored).found) allReachable = false;
        }
        check(allReachable, "every cell of a generated maze can be reached");

        // A tiny ring:   0 - 1 - 2     cell 1 is mud, so the short way 0-1-2 costs 5 + 1 = 6
        //                |       |     and the long way 0-3-4-5-2 costs 4.
        //                3 - 4 - 5     (The costs are set right here, so changing GROUND_COST
        //                               or MUD_COST at the top does not break this test.)
        Maze ring(2, 3, 1, false);
        for (int cell = 0; cell < ring.cells(); cell++) ring.cost[cell] = 1;
        ring.cost[1] = 5;
        ring.connect(0, 1);
        ring.connect(1, 2);
        ring.connect(2, 5);
        ring.connect(0, 3);
        ring.connect(3, 4);
        ring.connect(4, 5);
        Result fewest = bfs(ring, 0, 2, parent, explored);
        Result cheap = cheapest(ring, 0, 2, false, parent, explored);
        check(fewest.steps == 2 && fewest.cost == 6, "BFS takes the fewest steps (2), even through mud (cost 6)");
        check(cheap.steps == 4 && cheap.cost == 4, "Dijkstra takes the cheapest route (4 steps, cost 4)");

        Result none = bfs(ring, 4, 4, parent, explored);
        check(none.found && none.steps == 0, "start = goal gives a route of 0 steps");

        Maze cut(2, 2, 1, false);   // only one passage, 0-1, so cell 3 cannot be reached
        cut.connect(0, 1);
        bool noneFound = true;
        for (int i = 0; i < ALGORITHMS; i++) {
            if (runSearch(i, cut, 0, 3, parent, explored).found) noneFound = false;
        }
        check(noneFound, "no algorithm finds a goal that cannot be reached");

        // 50 random mazes: compare the four algorithms with each other.
        bool fewestSteps = true, lowestCost = true, aStarBetter = true;
        int* p = new int[15 * 20];
        bool* e = new bool[15 * 20];
        for (unsigned int seed = 1; seed <= 50; seed++) {
            Maze m(15, 20, seed);
            Result r[ALGORITHMS];
            for (int i = 0; i < ALGORITHMS; i++) r[i] = runSearch(i, m, m.start(), m.goal(), p, e);
            for (int i = 0; i < ALGORITHMS; i++) {
                if (r[0].steps > r[i].steps) fewestSteps = false;   // BFS: fewest steps of all
                if (r[2].cost > r[i].cost) lowestCost = false;      // Dijkstra: lowest cost of all
            }
            if (r[3].cost != r[2].cost || r[3].explored > r[2].explored) aStarBetter = false;
        }
        delete[] p;
        delete[] e;
        check(fewestSteps, "on 50 random mazes, BFS always has the fewest steps");
        check(lowestCost, "on 50 random mazes, Dijkstra always has the lowest cost");
        check(aStarBetter, "on 50 random mazes, A* matches Dijkstra's cost and never explores more");
    }

    cout << "\n" << testsPassed << " passed, " << testsFailed << " failed\n";
}

// =============================================================================
// BENCHMARK - how the running time grows as the maze grows
// =============================================================================
void benchmark() {
    const int sides[5] = {25, 50, 100, 200, 400};
    const int repeats = 5;
    const string shortNames[ALGORITHMS] = {"BFS", "DFS", "Dijkstra", "A*"};

    cout << "\nAverage time of " << repeats << " runs, in milliseconds, on random N x N mazes:\n\n";
    cout << left << setw(12) << "Maze" << right << setw(9) << "Cells";
    for (int i = 0; i < ALGORITHMS; i++) cout << setw(11) << shortNames[i];
    cout << "\n";

    for (int s = 0; s < 5; s++) {
        Maze maze(sides[s], sides[s], 2024);
        int* parent = new int[maze.cells()];
        bool* explored = new bool[maze.cells()];
        cout << left << setw(12) << (to_string(sides[s]) + " x " + to_string(sides[s])) << right << setw(9)
             << maze.cells();
        for (int i = 0; i < ALGORITHMS; i++) {
            chrono::steady_clock::time_point begin = chrono::steady_clock::now();
            for (int run = 0; run < repeats; run++) runSearch(i, maze, maze.start(), maze.goal(), parent, explored);
            chrono::duration<double, milli> elapsed = chrono::steady_clock::now() - begin;
            cout << setw(11) << fixed << setprecision(3) << elapsed.count() / repeats;
        }
        cout << "\n";
        delete[] parent;
        delete[] explored;
    }
    cout << "\nEach row has 4 times as many cells as the row before. BFS and DFS are O(V + E),\n"
         << "so their times grow about 4x per row. Dijkstra and A* are O((V + E) log V), so\n"
         << "theirs grow a little more than 4x.\n";
}

// =============================================================================
// MAIN MENU
// =============================================================================
int main() {
    Maze* maze = new Maze(10, 16, DEFAULT_SEED);

    while (true) {
        cout << "\n================ MAZE RUNNER ================\n";
        cout << "Maze: " << maze->rows << " x " << maze->cols << " (" << maze->cells() << " cells), seed "
             << maze->seed << "\n\n";
        cout << "  1) Show the maze\n"
             << "  2) Solve with BFS        (Queue)\n"
             << "  3) Solve with DFS        (Stack)\n"
             << "  4) Solve with Dijkstra   (Min-Heap)\n"
             << "  5) Solve with A*         (Min-Heap + estimate)\n"
             << "  6) Compare all four\n"
             << "  7) New maze\n"
             << "  8) Run the tests\n"
             << "  9) Benchmark\n"
             << "  0) Quit\n"
             << "Choose an option: ";

        string line;
        if (!readLine(line)) break;
        int choice = toNumber(line, -1);
        if (choice == 0) break;

        if (choice == 1) {
            showMaze(*maze);
        } else if (choice >= 2 && choice <= 5) {
            showSolution(*maze, choice - 2);
        } else if (choice == 6) {
            compareAll(*maze);
        } else if (choice == 7) {
            cout << "Rows (2-" << MAX_SIDE << "): ";
            readLine(line);
            int rows = clampInt(toNumber(line, 10), 2, MAX_SIDE);
            cout << "Columns (2-" << MAX_SIDE << "): ";
            readLine(line);
            int cols = clampInt(toNumber(line, 16), 2, MAX_SIDE);
            cout << "Seed (any number, or press Enter for a random one): ";
            readLine(line);
            unsigned int seed = line.empty() ? (unsigned int)(time(nullptr) % 100000)
                                             : (unsigned int)toNumber(line, 1);
            delete maze;
            maze = new Maze(rows, cols, seed);
            showMaze(*maze);
        } else if (choice == 8) {
            runTests();
        } else if (choice == 9) {
            benchmark();
        } else {
            cout << "Please type a number from 0 to 9.\n";
            continue;
        }
        cout << "\nPress Enter to go back to the menu...";
        if (!readLine(line)) break;
    }

    delete maze;
    cout << "\nGoodbye!\n";
    return 0;
}
