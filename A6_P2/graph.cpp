#include "graph.h"

// ======================= DSU (single array) =======================

DSU::DSU(int size)
{
    n = size;
    parent = new int[n];
    for (int i = 0; i < n; i++)
        parent[i] = -1; // every object starts as its own root with size 1
}

DSU::~DSU()
{
    delete[] parent;
}

int DSU::find(int x)
{
    // a negative value means x is a root
    if (parent[x] < 0)
        return x;
    // path compression: point x straight at its root
    parent[x] = find(parent[x]);
    return parent[x];
}

bool DSU::unite(int a, int b)
{
    int rootA = find(a);
    int rootB = find(b);

    if (rootA == rootB)
        return false; // already connected

    // union by size: attach the smaller tree under the larger one
    // (sizes are stored as negatives, so "more negative" = bigger)
    if (parent[rootA] > parent[rootB])
    {
        int t = rootA; rootA = rootB; rootB = t;
    }
    parent[rootA] += parent[rootB]; // add sizes
    parent[rootB] = rootA;          // rootB now points to rootA
    return true;
}

int DSU::size(int x)
{
    return -parent[find(x)];
}

// ======================= Graph =======================

Graph::Graph(int maxV)
{
    maxVertices = maxV;
    numVertices = 0;

    vertices = nullptr;
    adjMatrix = new int*[maxVertices]; // array of row pointers
    for(int i = 0; i < maxVertices; i++)
    {
        adjMatrix[i] = new int[maxVertices];
        for(int j = 0; j < maxVertices; j++)
            adjMatrix[i][j] = 0;
    }

    visited = new bool[maxVertices] {false};
}

Graph::~Graph()
{
    delete[] visited;
    for(int i = 0; i < maxVertices; i++)
        delete[] adjMatrix[i];
    delete[] adjMatrix;

    vertex* tempVertex;
    while(vertices)
    {
        // delete every neighbor first
        edge* tempEdge;
        while(vertices->aHead)
        {
            tempEdge = vertices->aHead;
            vertices->aHead = vertices->aHead->eNext;
            delete tempEdge;
        }

        tempVertex = vertices;
        vertices = vertices->vNext;
        delete tempVertex;
    }
}

// helper: walk the vertex list and return the vertex with this label (or nullptr)
vertex* Graph::findVertex(char data)
{
    vertex* v = vertices;
    while (v && v->data != data)
        v = v->vNext;
    return v;
}

// helper: true if the vertex for this matrix index is still in the graph
bool Graph::vertexExists(int index)
{
    return findVertex('A' + index) != nullptr;
}

void Graph::resetVisited()
{
    for (int i = 0; i < maxVertices; i++)
        visited[i] = false;
}

void Graph::addVertex(char data)
{
    if(numVertices >= maxVertices)
    {
        cout << "Max number of vertices reached :(" << endl;
        return;
    }

    // add at the beginning of the vertex list
    vertex* newVertex = new vertex;
    newVertex->data = data;
    newVertex->vNext = vertices;
    newVertex->aHead = nullptr;
    vertices = newVertex;
    numVertices++;
}

void Graph::addEdge(char src, char dest, int weight)
{
    vertex* srcVertex = findVertex(src);
    vertex* destVertex = findVertex(dest);

    if(!srcVertex || !destVertex)
    {
        cout << "Invalid vertex/vertices" << endl;
        return;
    }

    // src -> dest
    edge* newEdge1 = new edge;
    newEdge1->dest = destVertex;
    newEdge1->weight = weight;
    newEdge1->eNext = srcVertex->aHead;
    srcVertex->aHead = newEdge1;

    // dest -> src (undirected)
    edge* newEdge2 = new edge;
    newEdge2->dest = srcVertex;
    newEdge2->weight = weight;
    newEdge2->eNext = destVertex->aHead;
    destVertex->aHead = newEdge2;

    // adjacency matrix (symmetric)
    int srcIndex = srcVertex->data - 'A';
    int destIndex = destVertex->data - 'A';
    adjMatrix[srcIndex][destIndex] = weight;
    adjMatrix[destIndex][srcIndex] = weight;
}

void Graph::removeVertex(char data)
{
    vertex* temp = vertices;
    vertex* prev = nullptr;
    while(temp && temp->data != data)
    {
        prev = temp;
        temp = temp->vNext;
    }

    if(!temp)
    {
        cout << "Invalid Vertex!" << endl;
        return;
    }

    // remove edges pointing to this vertex from every other vertex's list
    for(vertex* v = vertices; v != nullptr; v = v->vNext)
    {
        edge* e = v->aHead;
        edge* prevEdge = nullptr;
        while(e)
        {
            if(e->dest->data == data)
            {
                if(prevEdge)
                    prevEdge->eNext = e->eNext;
                else
                    v->aHead = e->eNext;
                delete e;
                break;
            }
            prevEdge = e;
            e = e->eNext;
        }
    }

    // free this vertex's own adjacency list
    while (temp->aHead)
    {
        edge* e = temp->aHead;
        temp->aHead = e->eNext;
        delete e;
    }

    // unlink the vertex from the vertex list
    if(prev)
        prev->vNext = temp->vNext;
    else
        vertices = temp->vNext;

    // clear its row and column in the matrix
    // (index is read BEFORE delete - the original code used temp after freeing it)
    int index = temp->data - 'A';
    for(int i = 0; i < maxVertices; i++)
    {
        adjMatrix[i][index] = 0;
        adjMatrix[index][i] = 0;
    }

    delete temp;
    numVertices--;
}

// Task 1: remove an undirected edge from both the list and the matrix
void Graph::removeEdge(char src, char dest)
{
    vertex* srcVertex = findVertex(src);
    vertex* destVertex = findVertex(dest);

    if (!srcVertex || !destVertex)
    {
        cout << "Invalid vertex/vertices" << endl;
        return;
    }

    bool found = false;

    // remove dest from src's list, then src from dest's list
    vertex* ends[2] = {srcVertex, destVertex};
    char targets[2] = {dest, src};
    for (int k = 0; k < 2; k++)
    {
        edge* e = ends[k]->aHead;
        edge* prevEdge = nullptr;
        while (e)
        {
            if (e->dest->data == targets[k])
            {
                if (prevEdge)
                    prevEdge->eNext = e->eNext;
                else
                    ends[k]->aHead = e->eNext;
                delete e;
                found = true;
                break;
            }
            prevEdge = e;
            e = e->eNext;
        }
    }

    if (!found)
    {
        cout << "Edge " << src << "-" << dest << " does not exist" << endl;
        return;
    }

    // clear both matrix cells
    int s = src - 'A';
    int d = dest - 'A';
    adjMatrix[s][d] = 0;
    adjMatrix[d][s] = 0;
}

void Graph::displayList()
{
    for (vertex* v = vertices; v != nullptr; v = v->vNext)
    {
        cout << v->data << " -> ";
        for (edge* e = v->aHead; e != nullptr; e = e->eNext)
            cout << e->dest->data << " ( " << e->weight << ") -> ";
        cout << "null" << endl;
    }
}

void Graph::displayAdjMatrix()
{
    cout << "  ";
    for (int j = 0; j < maxVertices; j++)
        cout << char('A' + j) << " ";
    cout << endl;
    for (int i = 0; i < maxVertices; i++)
    {
        cout << char('A' + i) << " ";
        for (int j = 0; j < maxVertices; j++)
            cout << adjMatrix[i][j] << " ";
        cout << endl;
    }
}

// Task 2a: BFS using the adjacency list and the linked-list queue
void Graph::bfsL(char start)
{
    resetVisited();

    vertex* startVertex = findVertex(start);
    if (!startVertex)
    {
        cout << "Start vertex not found!" << endl;
        return;
    }

    node* queue = nullptr;
    enqueue(queue, start);
    visited[start - 'A'] = true; // mark when enqueued

    cout << "BFS using Adjacency List:   ";
    while (queue)
    {
        char currentData = queue->data; // front of queue
        dequeue(queue);
        cout << currentData << " ";

        vertex* currentVertex = findVertex(currentData);

        // enqueue every unvisited neighbor
        for (edge* e = currentVertex->aHead; e != nullptr; e = e->eNext)
        {
            if (!visited[e->dest->data - 'A'])
            {
                enqueue(queue, e->dest->data);
                visited[e->dest->data - 'A'] = true;
            }
        }
    }
    cout << endl;
}

// Task 2b: BFS using the adjacency matrix and the linked-list queue
void Graph::bfsM(char start)
{
    resetVisited();

    if (!findVertex(start))
    {
        cout << "Start vertex not found!" << endl;
        return;
    }

    node* queue = nullptr;
    int s = start - 'A';
    enqueue(queue, s);
    visited[s] = true;

    cout << "BFS using Adjacency Matrix: ";
    while (queue)
    {
        int current = queue->data;
        dequeue(queue);
        cout << char('A' + current) << " ";

        // scan the row: a non-zero entry means an edge
        for (int j = 0; j < maxVertices; j++)
        {
            if (adjMatrix[current][j] != 0 && !visited[j])
            {
                enqueue(queue, j);
                visited[j] = true;
            }
        }
    }
    cout << endl;
}

// Task 3a: iterative DFS using the adjacency list and the linked-list stack
void Graph::dfsL(char start)
{
    resetVisited();

    if (!findVertex(start))
    {
        cout << "Start vertex not found!" << endl;
        return;
    }

    node* stack = nullptr;
    push(stack, start);

    cout << "DFS using Adjacency List:   ";
    while (stack)
    {
        char currentData = stack->data; // top of stack
        pop(stack);

        // a vertex can be pushed more than once; skip if already processed
        if (visited[currentData - 'A'])
            continue;

        visited[currentData - 'A'] = true; // mark when popped
        cout << currentData << " ";

        vertex* currentVertex = findVertex(currentData);
        for (edge* e = currentVertex->aHead; e != nullptr; e = e->eNext)
        {
            if (!visited[e->dest->data - 'A'])
                push(stack, e->dest->data);
        }
    }
    cout << endl;
}

// Task 3b: iterative DFS using the adjacency matrix and the linked-list stack
void Graph::dfsM(char start)
{
    resetVisited();

    if (!findVertex(start))
    {
        cout << "Start vertex not found!" << endl;
        return;
    }

    node* stack = nullptr;
    push(stack, start - 'A');

    cout << "DFS using Adjacency Matrix: ";
    while (stack)
    {
        int current = stack->data;
        pop(stack);

        if (visited[current])
            continue;

        visited[current] = true;
        cout << char('A' + current) << " ";

        // push right-to-left so the lowest letter is explored first
        for (int j = maxVertices - 1; j >= 0; j--)
        {
            if (adjMatrix[current][j] != 0 && !visited[j])
                push(stack, j);
        }
    }
    cout << endl;
}

// Task 4a: cycle detection with Union-Find.
// For each edge (u,v): if u and v already share a root, this edge closes a cycle.
bool Graph::detectCycle()
{
    DSU dsu(maxVertices);

    // use the upper triangle of the matrix so each undirected edge is checked once
    for (int i = 0; i < maxVertices; i++)
    {
        for (int j = i + 1; j < maxVertices; j++)
        {
            if (adjMatrix[i][j] != 0)
            {
                if (!dsu.unite(i, j))
                {
                    cout << "Cycle detected (edge " << char('A' + i)
                         << "-" << char('A' + j) << " closes it)" << endl;
                    return true;
                }
            }
        }
    }
    cout << "No cycle detected" << endl;
    return false;
}

// Task 4b: count connected components with Union-Find.
// Union every edge, then count roots among vertices that exist.
int Graph::connectedComponents()
{
    DSU dsu(maxVertices);

    for (int i = 0; i < maxVertices; i++)
        for (int j = i + 1; j < maxVertices; j++)
            if (adjMatrix[i][j] != 0)
                dsu.unite(i, j);

    int count = 0;
    for (int i = 0; i < maxVertices; i++)
    {
        // removed vertices are skipped so they don't count as components
        if (vertexExists(i) && dsu.find(i) == i)
        {
            count++;
            cout << "Component " << count << " (size " << dsu.size(i) << "): ";
            for (int k = 0; k < maxVertices; k++)
                if (vertexExists(k) && dsu.find(k) == i)
                    cout << char('A' + k) << " ";
            cout << endl;
        }
    }
    cout << "Number of connected components: " << count << endl;
    return count;
}

// ===================== A6 Part 2 =====================

// Task 1: Dijkstra's shortest paths from 'start' using a min heap.
// Lazy version: a vertex may be pushed more than once; stale entries
// (whose key is bigger than the best known distance) are skipped.
// Time: O((V + E) log E) with an adjacency list.
void Graph::dijkstra(char start)
{
    vertex* s = findVertex(start);
    if (!s) { cout << "Invalid start vertex" << endl; return; }

    const int INF = 1000000000;
    int* dist = new int[maxVertices];
    int* prev = new int[maxVertices];
    for (int i = 0; i < maxVertices; i++) { dist[i] = INF; prev[i] = -1; }
    resetVisited();

    MinHeap pq(maxVertices);
    dist[start - 'A'] = 0;
    pq.push(0, start - 'A', -1);

    while (!pq.isEmpty())
    {
        heapItem cur = pq.pop();
        int u = cur.v;
        if (visited[u]) continue;     // stale entry, already finalized
        visited[u] = true;

        vertex* uv = findVertex('A' + u);
        // relax every edge leaving u
        for (edge* e = uv->aHead; e; e = e->eNext)
        {
            int v = e->dest->data - 'A';
            if (!visited[v] && dist[u] + e->weight < dist[v])
            {
                dist[v] = dist[u] + e->weight;
                prev[v] = u;
                pq.push(dist[v], v, u);
            }
        }
    }

    cout << "Dijkstra from " << start << ":" << endl;
    for (int i = 0; i < maxVertices; i++)
    {
        if (!vertexExists(i) || i == start - 'A') continue;
        cout << "  " << start << " -> " << (char)('A' + i) << ": ";
        if (dist[i] == INF) { cout << "unreachable" << endl; continue; }

        // rebuild the path by walking prev[] backwards
        char* path = new char[maxVertices]; // at most one entry per vertex
        int len = 0;
        for (int x = i; x != -1; x = prev[x]) path[len++] = 'A' + x;
        cout << "cost " << dist[i] << "  path ";
        for (int k = len - 1; k >= 0; k--) cout << path[k] << (k ? "-" : "");
        cout << endl;
        delete[] path;
    }
    delete[] dist;
    delete[] prev;
}

// Task 2: Kruskal's MST using the union-find (DSU) from Part 1.
// Every edge goes into the min heap once, so edges come out cheapest first
// (this is the "sort the edges" step, O(E log E)). An edge is kept only if
// its two ends are in different sets; otherwise it would close a cycle.
// Time: O(E log E). On a disconnected graph this gives a minimum spanning forest.
void Graph::kruskal()
{
    MinHeap pq(maxVertices);

    // each undirected edge is stored twice (u->v and v->u); push it once (u < v)
    for (vertex* t = vertices; t; t = t->vNext)
        for (edge* e = t->aHead; e; e = e->eNext)
            if (t->data < e->dest->data)
                pq.push(e->weight, e->dest->data - 'A', t->data - 'A');

    DSU dsu(maxVertices);
    int total = 0, used = 0;
    cout << "Kruskal MST edges:" << endl;
    while (!pq.isEmpty())
    {
        heapItem cur = pq.pop();               // cheapest edge left
        if (dsu.unite(cur.from, cur.v))        // false = same set, would make a cycle
        {
            cout << "  " << (char)('A' + cur.from) << " - " << (char)('A' + cur.v)
                 << "  (" << cur.key << ")" << endl;
            total += cur.key;
            used++;
        }
    }
    cout << "  Edges: " << used << "   Total cost: " << total << endl;
}

// Task 3: Prim's MST from 'start' using a min heap of candidate edges.
// Repeatedly take the cheapest edge that reaches a new vertex.
// Time: O(E log E) with an adjacency list. Only covers start's component.
void Graph::prim(char start)
{
    if (!findVertex(start)) { cout << "Invalid start vertex" << endl; return; }
    resetVisited();
    MinHeap pq(maxVertices);
    pq.push(0, start - 'A', -1);

    int total = 0, used = 0;
    cout << "Prim MST edges (from " << start << "):" << endl;
    while (!pq.isEmpty())
    {
        heapItem cur = pq.pop();
        int u = cur.v;
        if (visited[u]) continue;   // already in the tree
        visited[u] = true;

        if (cur.from != -1)
        {
            cout << "  " << (char)('A' + cur.from) << " - " << (char)('A' + u)
                 << "  (" << cur.key << ")" << endl;
            total += cur.key;
            used++;
        }

        // add every edge from u to a vertex not yet in the tree
        for (edge* e = findVertex('A' + u)->aHead; e; e = e->eNext)
        {
            int v = e->dest->data - 'A';
            if (!visited[v]) pq.push(e->weight, v, u);
        }
    }
    cout << "  Edges: " << used << "   Total cost: " << total << endl;
}
