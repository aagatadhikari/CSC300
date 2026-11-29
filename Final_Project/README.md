# Maze Runner: Data Structures in Action

**CSC 300 Data Structures, Final Project (Fall 2026)**

**Author:** Aagat Adhikari

Maze Runner is a C++17 terminal program that generates random mazes and solves them with five search
algorithms, animated cell by cell, so you can watch each data structure make its decisions. You can also
play the maze yourself, step through a search one expansion at a time, and benchmark every structure.

Every data structure is written from scratch. The project uses **no** `std::vector`, `std::stack`,
`std::queue`, `std::priority_queue`, `std::map`, `std::unordered_map`, `std::list` or `std::set`. The
standard library is only used for text (`std::string`), input/output, timing and files.

![Race mode: BFS's fewest-steps route (violet) vs. the cheapest route (gold)](screenshots/06_race.png)

## Features

| Feature | What it does | Structures it uses |
| --- | --- | --- |
| Maze generator | Carves a random maze, knocks out extra walls to create loops, and adds mud (cost 5) and water (cost 10) | Graph, Stack, Dynamic Array |
| Animated solvers | BFS, DFS, Dijkstra, A* and Greedy best-first, drawn one cell at a time | Queue, Stack, Min-Heap, Hash Map, Graph |
| Race mode | All five on the same maze: steps, cost, cells expanded, peak frontier, time | all of them |
| Trace mode | One expansion at a time on a 5 x 7 maze, printing the queue, stack or heap contents | Queue, Stack, Min-Heap, Hash Map |
| Game mode | Walk from S to G with WASD or arrows, collect coins, undo, ask for hints, score vs. the optimal route | Stack (undo), Hash Map (coins), Min-Heap (hints, par) |
| Leaderboard | Best score per player, saved to `leaderboard.txt`, top 10 | Hash Map, Min-Heap (top-k), Stack |
| Benchmark | Five experiments on inputs up to 640,000 cells, saved to `benchmark_results.csv` | all of them |

## The data structures

| Structure | File | How it is built | Where it is used |
| --- | --- | --- | --- |
| Dynamic Array | `src/ds/DynamicArray.h` | Contiguous block, capacity doubles when full | Adjacency lists, heap and stack storage, paths, grids |
| Stack | `src/ds/Stack.h` | On top of the dynamic array (top = end) | Maze generation, DFS, path reconstruction, game undo |
| Queue | `src/ds/Queue.h` | Circular buffer, power-of-two capacity | BFS frontier |
| Min-Heap | `src/ds/MinHeap.h` | Binary heap in a dynamic array | Dijkstra, A*, Greedy frontier; leaderboard top-k |
| Hash Map | `src/ds/HashMap.h` | Separate chaining, power-of-two buckets, resize at load 0.75 | Search bookkeeping (cameFrom, cost), coins, leaderboard |
| Graph | `src/ds/Graph.h` | Weighted adjacency lists | The maze itself: cells are vertices, passages are edges |

## Build and run

You need a C++17 compiler: g++ 7+, clang 5+, or Visual Studio 2017+.

**Option 1: one command (any operating system)**

```bash
g++ -std=c++17 -O2 -Isrc src/main.cpp src/ds/Graph.cpp src/core/Maze.cpp src/core/Pathfinder.cpp src/game/Game.cpp src/game/Leaderboard.cpp src/ui/App.cpp src/ui/Renderer.cpp src/ui/Terminal.cpp src/bench/Benchmark.cpp -o maze_runner
./maze_runner
```

On Windows, run `maze_runner.exe` instead of `./maze_runner`.

**Option 2: make (macOS, Linux, or Windows with MSYS2)**

```bash
make            # builds ./maze_runner
make test       # builds and runs the unit tests
make bench      # runs the performance benchmark
```

**Option 3: CMake (Visual Studio, CLion, VS Code)**

```bash
cmake -S . -B build
cmake --build build --config Release
```

The programs land in `build/` (Visual Studio: `build\Release\`).

**Tips**

- Maximize the terminal window. The default maze needs about 110 columns by 45 rows.
- Use a real terminal (Terminal, iTerm, Windows Terminal, PowerShell). Some IDE output panes do not
  understand colors or single-key input; there, run `maze_runner --no-color`.

## Using the program

The main menu:

```
 1-5  Watch BFS, DFS, Dijkstra, A* or Greedy solve the maze (animated)
 6    Race all five on the same maze
 7    Trace mode: step through a search and see the data structure after every step
 8    Play the maze          9  Leaderboard
 10   New random maze        11 Settings (size, seed, loops, terrain, speed, colors)
 12   Performance benchmark  0  Quit
```

Game controls: **W A S D** or the **arrow keys** move, **U** undoes a move (-20 points), **H** shows the
cheapest route from where you stand (-100 points), **Q** quits. Your score is
`1000 x (cheapest possible cost / your cost) + coins - penalties`, so a perfect run with no coins scores 1000.

Command-line options:

```
maze_runner --seed 42 --rows 15 --cols 30     start with a different maze
maze_runner --loops 25 --terrain 30           more loops, more mud and water
maze_runner --speed 3                         slower animation (0 instant ... 3 slow)
maze_runner --no-color                        plain text output
maze_runner --benchmark                       run the benchmark and exit
```

The same seed always produces the same maze on every computer (the project has its own random number
generator for this reason). The default seed, 6104, gives a maze where the five algorithms clearly disagree.

## Tests

`make test` (or build `run_tests` with CMake) runs 59 unit tests covering normal and edge cases:
empty structures, resizing, wrap-around, hash collisions, unreachable goals, start equal to goal, invalid
input, 1 x 1 and 1 x N mazes, and cross-checks of the algorithms on 100 random mazes. Without make:

```bash
g++ -std=c++17 -O2 -Isrc src/ds/Graph.cpp src/core/Maze.cpp src/core/Pathfinder.cpp src/game/Game.cpp src/game/Leaderboard.cpp src/ui/App.cpp src/ui/Renderer.cpp src/ui/Terminal.cpp src/bench/Benchmark.cpp tests/test_main.cpp tests/test_data_structures.cpp tests/test_maze_pathfinding.cpp tests/test_game_leaderboard.cpp -o run_tests
./run_tests
```

## Project layout

```
src/
  ds/       DynamicArray, Stack, Queue, MinHeap, HashMap, Graph   (the data structures)
  core/     Maze generation, the five search algorithms, Random, Stopwatch
  game/     Game rules, Leaderboard
  ui/       Terminal handling, Renderer, App (menus and screens)
  bench/    Performance experiments
  main.cpp  Command-line options
tests/      Unit tests and a small test framework
screenshots/
```

## Screenshots

| | |
| --- | --- |
| ![Main menu](screenshots/01_menu.png) | ![BFS result](screenshots/02_bfs.png) |
| ![DFS result](screenshots/03_dfs.png) | ![Dijkstra result](screenshots/04_dijkstra.png) |
| ![A* result](screenshots/05_astar.png) | ![Race mode](screenshots/06_race.png) |
| ![Trace mode](screenshots/07_trace_mode.png) | ![Game mode with a hint](screenshots/08_game_hint.png) |
| ![Win screen](screenshots/09_game_won.png) | ![Leaderboard](screenshots/10_leaderboard.png) |
| ![Benchmark: search](screenshots/11_benchmark_search.png) | ![Benchmark: structures](screenshots/12_benchmark_structures.png) |
| ![Unit tests](screenshots/13_tests.png) | |
