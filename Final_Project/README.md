# Maze Runner: Data Structures in Action

CSC 300 Data Structures, Final Project (Fall 2026) · Aagat Adhikari

Maze Runner builds a random maze with mud in it and solves it with four search algorithms: BFS, DFS, Dijkstra and A*. It draws the cells each search explored and the route it found, so you can see how the data structure behind a search changes what it finds.

The whole program is one C++ file, `maze_runner.cpp`. Every data structure in it is written from scratch: the program uses no `std::vector`, `std::stack`, `std::queue`, `std::priority_queue`, `std::map` or `std::unordered_map`.

![Comparing the four searches on the default maze](screenshots/06_compare_all.png)

## Build and run

You need g++ (any version from the last ten years). Open a terminal in the folder that holds `maze_runner.cpp` and compile:

```
g++ -std=c++17 maze_runner.cpp -o maze_runner
```

Then start the program:

| Terminal | Command |
|---|---|
| Windows Command Prompt | `maze_runner` |
| Windows PowerShell or the VS Code terminal | `.\maze_runner` |
| macOS or Linux | `./maze_runner` |

- Keep `-std=c++17` (or `-std=c++11`): some compilers, such as Apple clang, default to an older C++ standard.
- No g++ on Windows? Install [MSYS2](https://www.msys2.org/), run `pacman -S mingw-w64-ucrt-x86_64-gcc` in its terminal, and add `C:\msys64\ucrt64\bin` to your Path. On macOS, run `xcode-select --install`.
- Adding `-O2` makes the benchmark faster. Everything else works the same either way.
- If g++ says `Permission denied`, an older `maze_runner` is still running. Close it and compile again.

## Using the program

| Option | What it does |
|---|---|
| 1 | Show the maze: walls `##`, mud `~~` (costs 5 to step on), start `S`, goal `G` |
| 2 | Solve with BFS (Queue) |
| 3 | Solve with DFS (Stack) |
| 4 | Solve with Dijkstra (Min-Heap and Hash Map) |
| 5 | Solve with A* (Min-Heap, Hash Map and a distance estimate) |
| 6 | Compare all four in one table, with a short explanation |
| 7 | New maze: 2 to 30 rows and columns, any seed (press Enter for a random one) |
| 8 | Run the tests: 25 checks, each PASS or FAIL |
| 9 | Benchmark: time each search on mazes from 25×25 to 400×400 |
| 0 | Quit |

Options 2 to 5 mark the explored cells `..` and the route `**` (`++` where the route crosses mud). They also print the route's steps, its total cost, the number of cells explored and the moves (`U`, `D`, `L`, `R`).

The program starts with a 10×16 maze built from seed 2020. The same seed builds the same maze on every computer, because the program has its own random number generator instead of `rand()`.

## Data structures

| Structure | How it is built | Where it is used | Why this one |
|---|---|---|---|
| Graph | Adjacency lists: one linked list of edges per cell | The maze itself. Cells are vertices; each open passage is an edge weighted by the cost of the cell it enters (1, or 5 for mud) | A cell has at most 4 neighbors, so lists need O(V + E) memory. A matrix needs V × V entries: 25.6 billion for the 400×400 benchmark maze |
| Stack | Array that doubles when full | Carving the maze, the DFS frontier, putting the route in start-to-goal order | O(1) push and pop, and no recursion: a recursive carver or DFS could go 160,000 calls deep on a 400×400 maze |
| Queue | Circular array | The BFS frontier | O(1) enqueue and dequeue without shifting. An array that shifts on every dequeue costs O(n) |
| Min-Heap | Binary heap stored in an array | The frontier of Dijkstra and A* | O(log n) push and pop. An unsorted array makes finding the cheapest cell O(n), and Dijkstra O(V²) |
| Hash Map | Separate chaining, rehash at load factor 0.75 | Dijkstra's and A*'s cost table: cell → cheapest cost found so far | O(1) average lookups, and it holds only the cells a search reaches (68 of 160 for A* on the default maze) |

All four searches run the same loop and differ only in the frontier, the structure that picks the next cell to explore:

- a **Queue** makes it BFS (oldest cell first, so the first route found has the fewest steps);
- a **Stack** makes it DFS (newest cell first, so it follows one corridor at a time);
- a **Min-Heap** makes it Dijkstra (cheapest cost so far first) or A* (cheapest cost so far plus the Manhattan distance to the goal).

Each search records the cell it reached every cell from. Those links run from the goal back to the start, so the Stack reverses them into the route.

## Time complexity

V = number of cells, E = number of open passages. A maze cell has at most 4 neighbors, so E < 2V.

| Operation | Time |
|---|---|
| Stack push / pop | O(1) amortized / O(1) |
| Queue enqueue / dequeue | O(1) amortized / O(1) |
| Min-Heap push / pop | O(log n) |
| Hash Map put / get / remove | O(1) on average, O(n) worst case |
| Graph addEdge / neighbors | O(1) |
| Building a maze | O(V) |
| BFS, DFS | O(V + E) |
| Dijkstra, A* | O((V + E) log V) |
| Rebuilding the route | O(length of the route) |

## Results on the default maze (10×16, seed 2020)

| Algorithm | Steps | Cost | Cells explored |
|---|---|---|---|
| BFS (Queue) | 26 | 54 | 134 |
| DFS (Stack) | 112 | 188 | 118 |
| Dijkstra (Min-Heap) | 30 | 30 | 127 |
| A* (Min-Heap) | 30 | 30 | 56 |

BFS finds the route with the fewest steps, but it walks through 7 mud cells. Dijkstra and A* find the cheapest route, and A* explores less than half as many cells because its estimate steers it toward the goal. DFS finds a route, but a long one.

## Testing

Option 8 runs 25 checks, and all of them pass ([screenshot](screenshots/08_tests.png)).

- **Normal cases:** 100 pushes grow the stack; the queue keeps its order through wrap-around and growth; 51 heap items come out smallest first; 1,000 keys are still found after several hash map rehashes; the same seed builds the same maze; every cell of a generated maze is reachable. On 50 random 15×20 mazes, BFS always has the fewest steps, Dijkstra the lowest cost, and A* matches Dijkstra's cost without exploring more cells.
- **Edge cases:** popping an empty stack, queue or heap throws an error; duplicate heap priorities; a hash collision (keys 5 and 13 share a bucket), a missing key, removing a key twice, a negative key; a vertex with no edges; start = goal (a route of 0 steps); a goal that cannot be reached (no algorithm finds a route); a small ring where the route with the fewest steps is not the cheapest.
- **Input:** anything other than 0 to 9 at the menu prints a message; rows and columns are clamped to 2 to 30; a blank seed picks a random one.

## Performance

Benchmark (option 9): the average of 5 runs, in milliseconds, on one random N×N maze per size, compiled with plain `g++ -std=c++17` ([screenshot](screenshots/09_benchmark.png)).

| Maze | Cells | BFS | DFS | Dijkstra | A* |
|---|---|---|---|---|---|
| 25×25 | 625 | 0.038 | 0.017 | 0.114 | 0.182 |
| 50×50 | 2,500 | 0.175 | 0.061 | 0.855 | 0.896 |
| 100×100 | 10,000 | 0.725 | 0.326 | 2.876 | 3.191 |
| 200×200 | 40,000 | 2.393 | 1.404 | 9.590 | 7.828 |
| 400×400 | 160,000 | 11.069 | 6.825 | 40.329 | 44.942 |

- Each row has 4 times as many cells, and the times grow by about the same factor. From 100×100 to 400×400 (16 times the cells), BFS took 15 times as long and Dijkstra 14 times. That is close to linear, as O(V + E) and O((V + E) log V) predict.
- Dijkstra and A* take 3 to 5 times as long as BFS at every size, because each step pays for a heap operation (O(log V)) and hash map lookups instead of an O(1) queue operation.
- On large mazes A* is no faster than Dijkstra. With the goal in the far corner, its estimate rules out very few cells: it explored 159,957 of the 160,000 cells on the 400×400 maze.
- DFS is the fastest here because it reached the goal after exploring 65% of the cells, with the cheapest operations of all (stack push and pop). Its route on the 400×400 maze is 28,050 steps long, against 1,136 for A*.

Times change from computer to computer and from run to run; the way they grow is what matters.

## Files

```
Final_Project/
├── maze_runner.cpp            the whole program
├── README.md                  this file
├── Final_Project_Report.pdf   the written report
└── screenshots/               the program running, options 1 to 9
```

## Screenshots

**Menu and the default maze (option 1)**

![Menu and the default maze](screenshots/01_menu_and_maze.png)

**BFS (option 2):** fewest steps, but through mud

![BFS](screenshots/02_bfs.png)

**DFS (option 3):** a long route

![DFS](screenshots/03_dfs.png)

**Dijkstra (option 4):** the cheapest route

![Dijkstra](screenshots/04_dijkstra.png)

**A\* (option 5):** the same route, 56 cells explored instead of 127

![A*](screenshots/05_astar.png)

**Compare all four (option 6)**

![Compare all four](screenshots/06_compare_all.png)

**New maze (option 7):** 5×5, seed 5

![New maze](screenshots/07_new_maze.png)

**Tests (option 8):** 25 passed, 0 failed

![Tests](screenshots/08_tests.png)

**Benchmark (option 9)**

![Benchmark](screenshots/09_benchmark.png)
