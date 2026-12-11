Assignment 6 Part 2 - Shortest Path and MST Algorithms

Aagat Adhikari
Course: CSC 300, Fall 2026

Files
  graph.h / graph.cpp     - Graph + DSU from Part 1, plus dijkstra(), kruskal(), prim()
  minheap.h / minheap.cpp - array-based binary min heap (priority queue)
  sqll.h / sqll.cpp       - linked-list stack and queue from Part 1
  mainG.cpp               - demo program that runs all three algorithms
  screenshot.png          - program output showing the functions working
  Task4_writeup.pdf       - Task 4 write-up (also posted on the D2L discussion)

Compile and run
  g++ *.cpp -o graph
  ./graph        (Windows: .\graph.exe)

What was implemented
  Task 1  dijkstra(start) - min heap priority queue (lazy deletion). Prints the
          shortest cost and path from start to every vertex. O((V+E) log V).
  Task 2  kruskal()       - puts every edge in the min heap so they come out
          cheapest first, and uses the Part 1 union-find (DSU) to skip edges
          that would make a cycle. Prints MST edges and total cost. O(E log E).
  Task 3  prim(start)     - min heap of candidate edges; always takes the
          cheapest edge to a new vertex. Prints MST edges and total cost.
          O(E log V).

Sample output (9-vertex graph A-I in mainG.cpp)
  Dijkstra from A: B 4, C 12, D 19, E 21, F 11, G 9, H 8, I 14
  Kruskal MST total cost: 37 (8 edges)
  Prim MST total cost:    37 (8 edges)
