#include "graph.h"

int main()
{
    Graph g(10);

    // Adding vertices
    for (char c = 'A'; c <= 'J'; c++)
        g.addVertex(c);

    // Adding edges
    g.addEdge('A', 'B', 1);
    g.addEdge('A', 'C', 2);
    g.addEdge('B', 'D', 3);
    g.addEdge('C', 'E', 4);
    g.addEdge('C', 'D', 5);
    g.addEdge('E', 'D', 6);
    g.addEdge('A', 'H', 7);
    g.addEdge('B', 'G', 8);
    g.addEdge('F', 'I', 9);
    g.addEdge('F', 'J', 10);
    g.addEdge('I', 'J', 11);
    g.addEdge('C', 'F', 12);
    g.addEdge('D', 'F', 13);
    g.addEdge('C', 'H', 14);

    cout << "===== Original graph =====" << endl;
    g.displayList();
    cout << endl;

    // Task 4 on the original graph
    cout << "===== Union-Find on original graph =====" << endl;
    g.detectCycle();
    g.connectedComponents();
    cout << endl;

    // Task 1: remove a vertex and some edges
    g.removeVertex('F');
    g.removeEdge('C', 'H');
    g.removeEdge('D', 'E');

    cout << "===== After removing vertex F, edges C-H and D-E =====" << endl;
    g.displayList();
    cout << endl;
    g.displayAdjMatrix();
    cout << endl;

    // Tasks 2 and 3: traversals from 'A'
    cout << "===== Traversals from A =====" << endl;
    g.bfsL('A');
    g.bfsM('A');
    g.dfsL('A');
    g.dfsM('A');
    cout << endl;

    // Task 4 again after the removals
    cout << "===== Union-Find after removals =====" << endl;
    g.detectCycle();
    g.connectedComponents();

    return 0;
}
