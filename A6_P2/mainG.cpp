#include "graph.h"

int main()
{
    Graph g(10);

    // vertices A..I
    for (char c = 'A'; c <= 'I'; c++)
        g.addVertex(c);

    // weighted undirected edges
    g.addEdge('A', 'B', 4);
    g.addEdge('A', 'H', 8);
    g.addEdge('B', 'C', 8);
    g.addEdge('B', 'H', 11);
    g.addEdge('C', 'D', 7);
    g.addEdge('C', 'F', 4);
    g.addEdge('C', 'I', 2);
    g.addEdge('D', 'E', 9);
    g.addEdge('D', 'F', 14);
    g.addEdge('E', 'F', 10);
    g.addEdge('F', 'G', 2);
    g.addEdge('G', 'H', 1);
    g.addEdge('G', 'I', 6);
    g.addEdge('H', 'I', 7);

    cout << "===== Graph =====" << endl;
    g.displayList();
    cout << endl;

    cout << "===== Task 1: Dijkstra (min heap) =====" << endl;
    g.dijkstra('A');
    cout << endl;

    cout << "===== Task 2: Kruskal (union-find) =====" << endl;
    g.kruskal();
    cout << endl;

    cout << "===== Task 3: Prim (min heap) =====" << endl;
    g.prim('A');

    return 0;
}
