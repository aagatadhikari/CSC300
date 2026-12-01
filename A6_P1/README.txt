Assignment 6 Part 1 - Undirected Graph Representation and Traversal Algorithms

Files
  graph.h / graph.cpp  - Graph (adjacency list + adjacency matrix) and DSU class
  sqll.h / sqll.cpp    - linked-list stack (push/pop) and queue (enqueue/dequeue)
  mainG.cpp            - demo program that runs every function
  screenshot.png       - program output showing all functions working

Compile and run
  g++ *.cpp -o graph
  ./graph        (Windows: graph.exe)

What was implemented
  Task 1  removeEdge(src, dest)  - removes the edge from both adjacency lists
                                   and clears both cells of the matrix.
  Task 2  bfsL(start), bfsM(start) - BFS on the list / matrix using the queue.
  Task 3  dfsL(start), dfsM(start) - iterative DFS on the list / matrix using the stack.
  Task 4  DSU uses ONE array: parent[i] < 0 means i is a root and -parent[i]
          is its set size; otherwise parent[i] is i's parent.
          detectCycle()         - unions each edge once; if both ends already share
                                  a root, the edge closes a cycle.
          connectedComponents() - unions all edges, then counts roots of the
                                  vertices that still exist.

Also fixed: removeVertex() used the vertex after deleting it.

Sample output (traversals from A after removing F, C-H, D-E)
  BFS using Adjacency List:   A H C B D E G
  BFS using Adjacency Matrix: A B C H D G E
  DFS using Adjacency List:   A B D C E G H
  DFS using Adjacency Matrix: A B D C E G H
  Cycle detected (edge C-D closes it)   -> cycle A-B-D-C-A
  Connected components: 2  {A B C D E G H} and {I J}
