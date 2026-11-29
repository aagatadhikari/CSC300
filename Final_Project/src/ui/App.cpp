/**
 * @file App.cpp
 * @brief Menus and screens. Every screen follows the same pattern: ask the
 *        core classes to do the work, then draw the result with the Renderer.
 */
#include "ui/App.h"

#include <chrono>
#include <iomanip>
#include <iostream>
#include <sstream>

#include "bench/Benchmark.h"
#include "core/Random.h"
#include "game/Game.h"
#include "ui/Terminal.h"

using pathfinding::Algorithm;
using pathfinding::EventType;
using pathfinding::SearchEvent;
using pathfinding::SearchOptions;
using pathfinding::SearchResult;
using pathfinding::Snapshot;

namespace {

const char* const LEADERBOARD_FILE = "leaderboard.txt";

/** Parses a non-negative whole number with optional spaces around it. */
bool parseNumber(const std::string& text, int& out) {
    std::size_t first = text.find_first_not_of(" \t");
    if (first == std::string::npos) return false;
    std::size_t last = text.find_last_not_of(" \t");
    std::string digits = text.substr(first, last - first + 1);
    if (digits.empty() || digits.size() > 9) return false;
    int value = 0;
    for (char ch : digits) {
        if (ch < '0' || ch > '9') return false;
        value = value * 10 + (ch - '0');
    }
    out = value;
    return true;
}

std::string lowercase(const std::string& text) {
    std::string result = text;
    for (char& ch : result) {
        if (ch >= 'A' && ch <= 'Z') ch = static_cast<char>(ch - 'A' + 'a');
    }
    return result;
}

std::string percentOf(double part, double whole) {
    std::ostringstream s;
    s << std::fixed << std::setprecision(0) << (whole > 0 ? 100.0 * part / whole : 0.0) << "%";
    return s.str();
}

/** One sentence on what makes each algorithm behave the way it does. */
const char* lesson(Algorithm algorithm) {
    switch (algorithm) {
        case Algorithm::BFS:
            return "BFS expands cells in the order it found them, so its route has the fewest STEPS,\n"
                   "  but it ignores mud and water.";
        case Algorithm::DFS:
            return "DFS follows one corridor until it is stuck, then backs up. It finds A route,\n"
                   "  rarely a short one.";
        case Algorithm::Dijkstra:
            return "Dijkstra always expands the cheapest cell so far, so its route has the lowest\n"
                   "  possible COST.";
        case Algorithm::AStar:
            return "A* adds an estimate of the distance left, so it finds the same cheapest route\n"
                   "  as Dijkstra while expanding fewer cells.";
        case Algorithm::Greedy:
            return "Greedy follows the estimate alone: very few cells expanded, but the route can\n"
                   "  be longer or more expensive than necessary.";
    }
    return "";
}

}  // namespace

// ---------------------------------------------------------------------------
// Setup and main menu
// ---------------------------------------------------------------------------

App::App(const Settings& settings)
    : settings_(settings), maze_(1, 1), renderer_(settings.color), inputClosed_(false) {
    // Keep the settings inside the ranges the screens can display.
    if (settings_.rows < 2) settings_.rows = 2;
    if (settings_.rows > Settings::MAX_ROWS) settings_.rows = Settings::MAX_ROWS;
    if (settings_.cols < 2) settings_.cols = 2;
    if (settings_.cols > Settings::MAX_COLS) settings_.cols = Settings::MAX_COLS;
    if (settings_.loopPercent < 0) settings_.loopPercent = 0;
    if (settings_.loopPercent > 100) settings_.loopPercent = 100;
    if (settings_.terrainPercent < 0) settings_.terrainPercent = 0;
    if (settings_.terrainPercent > 60) settings_.terrainPercent = 60;
    if (settings_.speed < 0) settings_.speed = 0;
    if (settings_.speed > 3) settings_.speed = 3;
    regenerate();
}

MazeOptions App::mazeOptions() const {
    MazeOptions options;
    options.rows = settings_.rows;
    options.cols = settings_.cols;
    options.seed = settings_.seed;
    options.loopFraction = settings_.loopPercent / 100.0;
    options.terrainFraction = settings_.terrainPercent / 100.0;
    return options;
}

void App::regenerate() { maze_ = Maze::generate(mazeOptions()); }

int App::run() {
    terminal::init();
    terminal::setAnsiEnabled(settings_.color);
    leaderboard_.load(LEADERBOARD_FILE);  // a missing file just means nobody has played yet
    while (!inputClosed_ && mainMenu()) {
    }
    terminal::showCursor();
    std::cout << "\n  Thanks for playing Maze Runner!\n";
    return 0;
}

bool App::mainMenu() {
    terminal::clearScreen();
    std::ostringstream s;
    s << "\n  " << renderer_.title("M A Z E   R U N N E R") << renderer_.dim("   Data Structures in Action") << "\n"
      << "  " << renderer_.dim("=====================================================") << "\n"
      << renderer_.dim(mazeSummary(maze_)) << "\n\n"
      << "  " << renderer_.strong("WATCH AN ALGORITHM SOLVE IT") << "\n"
      << "    1) Breadth-First Search ...... Queue\n"
      << "    2) Depth-First Search ........ Stack\n"
      << "    3) Dijkstra .................. Min-Heap (cost so far)\n"
      << "    4) A* ........................ Min-Heap (cost + estimate)\n"
      << "    5) Greedy Best-First ......... Min-Heap (estimate only)\n"
      << "    6) Race all five on this maze\n"
      << "    7) Trace mode: step through the data structures\n\n"
      << "  " << renderer_.strong("PLAY") << "\n"
      << "    8) Play the maze\n"
      << "    9) Leaderboard\n\n"
      << "  " << renderer_.strong("MAZE AND TOOLS") << "\n"
      << "   10) New random maze\n"
      << "   11) Settings\n"
      << "   12) Performance benchmark\n\n"
      << "    0) Quit\n\n"
      << "  Choose an option: ";
    std::cout << s.str() << std::flush;

    std::string line;
    if (!terminal::readLine(line)) {
        inputClosed_ = true;
        return false;
    }
    std::string answer = lowercase(line);
    if (answer == "q" || answer == "quit") return false;

    int choice = -1;
    if (!parseNumber(line, choice)) return true;  // not a number: just show the menu again
    switch (choice) {
        case 0: return false;
        case 1: case 2: case 3: case 4: case 5:
            solveScreen(pathfinding::algorithmAt(choice - 1));
            break;
        case 6: raceScreen(); break;
        case 7: traceScreen(); break;
        case 8: playScreen(); break;
        case 9: leaderboardScreen(); break;
        case 10: newMazeScreen(); break;
        case 11: settingsScreen(); break;
        case 12: benchmarkScreen(); break;
        default: break;
    }
    return true;
}

// ---------------------------------------------------------------------------
// Solving with animation
// ---------------------------------------------------------------------------

void App::solveScreen(Algorithm algorithm) {
    SearchOptions options;
    options.recordEvents = true;
    SearchResult result = pathfinding::solve(maze_, algorithm, options);

    std::string heading = std::string(pathfinding::algorithmName(algorithm)) + "   (frontier: " +
                          pathfinding::frontierName(algorithm) + ")";
    animate(result, heading);
    std::cout << statsBlock(result);
    waitForEnter();
}

/**
 * Replays the recorded search events. A Discover event colors a cell as
 * "frontier"; an Expand event colors it "explored" and links it to the cell it
 * came from. Several events are applied per frame so every maze size takes
 * about the same time to animate.
 */
void App::animate(const SearchResult& result, const std::string& heading) {
    Overlay overlay(maze_.cellCount());
    Renderer::LegendItems legendItems;
    legendItems.search = true;
    legendItems.routeLabel = "route found";
    int expanded = 0;
    int waiting = 0;
    const char* frontier = pathfinding::frontierName(result.algorithm);

    auto apply = [&](const SearchEvent& event) {
        std::size_t cell = static_cast<std::size_t>(event.cell);
        CellMark mark = static_cast<CellMark>(overlay.mark[cell]);
        if (event.type == EventType::Discover) {
            if (mark == CellMark::None) {
                overlay.mark[cell] = static_cast<unsigned char>(CellMark::Frontier);
                ++waiting;
            }
        } else {
            if (mark == CellMark::Frontier) --waiting;
            overlay.mark[cell] = static_cast<unsigned char>(CellMark::Explored);
            overlay.parent[cell] = event.parent;
            ++expanded;
        }
    };

    auto drawFrame = [&]() {
        std::ostringstream status;
        status << "  expanded " << expanded << " of " << maze_.cellCount() << " cells    waiting in the "
               << frontier << ": " << waiting;
        std::string frame = terminal::homeSequence();
        frame += " " + renderer_.title(heading) + renderer_.eraseLine() + "\n";
        frame += renderer_.dim(mazeSummary(maze_)) + renderer_.eraseLine() + "\n";
        frame += renderer_.drawMaze(maze_, overlay);
        frame += renderer_.legend(legendItems);
        frame += status.str() + renderer_.eraseLine() + "\n";
        frame += terminal::clearBelowSequence();
        std::cout << frame << std::flush;
    };

    terminal::clearScreen();
    terminal::hideCursor();
    const std::size_t total = result.events.size();
    if (settings_.speed > 0 && terminal::ansiEnabled()) {
        const int frameMs = 30;
        const int durationMs[4] = {0, 1500, 4000, 9000};
        std::size_t frames = static_cast<std::size_t>(durationMs[settings_.speed] / frameMs);
        std::size_t perFrame = (total + frames - 1) / frames;
        if (perFrame < 1) perFrame = 1;
        for (std::size_t i = 0; i < total; ++i) {
            apply(result.events[i]);
            if ((i + 1) % perFrame == 0) {
                drawFrame();
                terminal::sleepMs(frameMs);
            }
        }
        // Reveal the route from start to goal.
        std::size_t stride = result.path.size() / 20 + 1;
        for (std::size_t i = 0; i < result.path.size(); ++i) {
            overlay.path.push_back(result.path[i]);
            if ((i + 1) % stride == 0) {
                drawFrame();
                terminal::sleepMs(frameMs);
            }
        }
    } else {
        for (std::size_t i = 0; i < total; ++i) apply(result.events[i]);
    }
    overlay.path = result.path;
    drawFrame();
    terminal::showCursor();
}

std::string App::statsBlock(const SearchResult& r) const {
    std::ostringstream s;
    s << "\n";
    if (r.found) {
        s << "  Result ............ " << renderer_.good("route found") << ": " << r.pathSteps
          << " steps, total cost " << r.pathCost << "\n";
    } else {
        s << "  Result ............ " << renderer_.warn("no route to the goal") << "\n";
    }
    s << "  Cells expanded .... " << r.nodesExpanded << " of " << maze_.cellCount() << " ("
      << percentOf(r.nodesExpanded, maze_.cellCount()) << ")\n";
    s << "  Frontier .......... " << r.frontierPushes << " insertions into the "
      << pathfinding::frontierName(r.algorithm) << ", largest size " << r.peakFrontier << "\n";
    s << "  Search time ....... " << std::fixed << std::setprecision(3) << r.elapsedMs
      << " ms (including recording for the animation)\n\n";
    s << "  " << lesson(r.algorithm) << "\n";
    return s.str();
}

// ---------------------------------------------------------------------------
// Race: all five on one maze
// ---------------------------------------------------------------------------

void App::raceScreen() {
    SearchResult results[pathfinding::ALGORITHM_COUNT];
    for (int a = 0; a < pathfinding::ALGORITHM_COUNT; ++a) {
        results[a] = pathfinding::solve(maze_, pathfinding::algorithmAt(a));
    }
    const SearchResult& bfs = results[0];
    const SearchResult& dfs = results[1];
    const SearchResult& dij = results[2];
    const SearchResult& astar = results[3];
    const SearchResult& greedy = results[4];

    Overlay overlay(maze_.cellCount());
    overlay.path = dij.path;
    overlay.altPath = bfs.path;
    Renderer::LegendItems items;
    items.routeLabel = "cheapest (Dijkstra, A*)";
    items.altLabel = "fewest steps (BFS)";

    std::ostringstream s;
    s << " " << renderer_.title("RACE: all five algorithms on the same maze") << "\n"
      << renderer_.dim(mazeSummary(maze_)) << "\n"
      << renderer_.drawMaze(maze_, overlay) << renderer_.legend(items) << "\n";

    s << "  " << std::left << std::setw(22) << "Algorithm" << std::setw(10) << "Frontier" << std::right
      << std::setw(7) << "Steps" << std::setw(7) << "Cost" << std::setw(10) << "Expanded" << std::setw(16)
      << "Peak frontier" << std::setw(12) << "Time (ms)" << "\n";
    for (int a = 0; a < pathfinding::ALGORITHM_COUNT; ++a) {
        const SearchResult& r = results[a];
        s << "  " << std::left << std::setw(22) << pathfinding::algorithmName(r.algorithm) << std::setw(10)
          << pathfinding::frontierName(r.algorithm) << std::right << std::setw(7) << r.pathSteps << std::setw(7)
          << r.pathCost << std::setw(10) << r.nodesExpanded << std::setw(16) << r.peakFrontier << std::setw(12)
          << std::fixed << std::setprecision(3) << r.elapsedMs << "\n";
    }

    s << "\n  " << renderer_.strong("What this shows") << "\n";
    if (bfs.pathCost > dij.pathCost) {
        s << "  - BFS's route has the fewest steps (" << bfs.pathSteps << ") but costs " << bfs.pathCost
          << "; the cheapest route takes " << dij.pathSteps << " steps and costs " << dij.pathCost << ".\n";
    } else {
        s << "  - Here the fewest-steps route is also the cheapest (cost " << dij.pathCost << ").\n";
    }
    s << "  - A* matched Dijkstra's cost (" << astar.pathCost << ") expanding " << astar.nodesExpanded
      << " cells instead of " << dij.nodesExpanded << " ("
      << percentOf(dij.nodesExpanded - astar.nodesExpanded, dij.nodesExpanded) << " fewer).\n";
    if (greedy.pathCost > dij.pathCost) {
        s << "  - Greedy expanded only " << greedy.nodesExpanded << " cells, but its route costs "
          << greedy.pathCost << " (" << percentOf(greedy.pathCost - dij.pathCost, dij.pathCost)
          << " more than the cheapest).\n";
    } else {
        s << "  - Greedy expanded only " << greedy.nodesExpanded
          << " cells and happened to find a cheapest route here.\n";
    }
    s << "  - DFS's route wanders: " << dfs.pathSteps << " steps, versus " << bfs.pathSteps << " for BFS.\n";

    terminal::clearScreen();
    std::cout << s.str();
    waitForEnter();
}

// ---------------------------------------------------------------------------
// Trace mode: one expansion at a time, printing the data structure
// ---------------------------------------------------------------------------

namespace {

/** What happened in one trace step, in words. */
std::string describeStep(Algorithm algorithm, const std::string& cell, const Snapshot* snapshot) {
    std::ostringstream s;
    int g = snapshot != nullptr ? snapshot->g : 0;
    int h = snapshot != nullptr ? snapshot->h : 0;
    switch (algorithm) {
        case Algorithm::BFS:
            s << "Dequeued " << cell << " from the FRONT of the queue (the oldest discovery),\n"
              << "  then enqueued its undiscovered neighbors at the BACK.";
            break;
        case Algorithm::DFS:
            s << "Popped " << cell << " off the TOP of the stack (the newest discovery),\n"
              << "  then pushed its unvisited neighbors on top.";
            break;
        case Algorithm::Dijkstra:
            s << "Popped " << cell << ", the cheapest cell in the heap (g = " << g << "),\n"
              << "  then pushed any neighbor reached more cheaply than before.";
            break;
        case Algorithm::AStar:
            s << "Popped " << cell << ", the smallest f = g + h = " << g << " + " << h << " = " << g + h
              << " in the heap,\n  then pushed any neighbor reached more cheaply than before.";
            break;
        case Algorithm::Greedy:
            s << "Popped " << cell << ", the smallest estimate h = " << h << " (it LOOKS closest to the goal),\n"
              << "  then pushed its undiscovered neighbors.";
            break;
    }
    return s.str();
}

}  // namespace

void App::traceScreen() {
    terminal::clearScreen();
    std::cout << "\n " << renderer_.title("TRACE MODE") << "\n\n"
              << "  Step through one search on a small 5 x 7 maze and watch its data structure\n"
              << "  after every expansion.\n\n"
              << "    1) BFS (Queue)   2) DFS (Stack)   3) Dijkstra (Min-Heap)\n"
              << "    4) A* (Min-Heap)   5) Greedy (Min-Heap)\n\n";
    int choice = 0;
    if (!askNumber("  Which algorithm? (0 = back): ", 0, 5, choice) || choice == 0) return;
    Algorithm algorithm = pathfinding::algorithmAt(choice - 1);

    MazeOptions options = mazeOptions();
    options.rows = 5;
    options.cols = 7;
    Maze small = Maze::generate(options);
    SearchOptions searchOptions;
    searchOptions.recordEvents = true;
    searchOptions.recordSnapshots = true;
    SearchResult result = pathfinding::solve(small, algorithm, searchOptions);

    Overlay overlay(small.cellCount());
    Renderer::LegendItems items;
    items.search = true;
    items.current = true;
    items.route = false;

    const bool isHeap = algorithm != Algorithm::BFS && algorithm != Algorithm::DFS;
    int step = 0;
    int current = -1;
    bool skipToEnd = false;
    std::size_t i = 0;
    const DynamicArray<SearchEvent>& events = result.events;

    while (i < events.size()) {
        const SearchEvent& event = events[i++];
        std::size_t cell = static_cast<std::size_t>(event.cell);
        if (event.type == EventType::Discover) {
            if (static_cast<CellMark>(overlay.mark[cell]) == CellMark::None) {
                overlay.mark[cell] = static_cast<unsigned char>(CellMark::Frontier);
            }
            continue;
        }

        // An expansion: the previous "current" cell becomes ordinary explored.
        if (current >= 0) overlay.mark[static_cast<std::size_t>(current)] = static_cast<unsigned char>(CellMark::Explored);
        current = event.cell;
        overlay.mark[cell] = static_cast<unsigned char>(CellMark::Current);
        overlay.parent[cell] = event.parent;
        ++step;
        const Snapshot* snapshot = event.snapshot >= 0 ? &result.snapshots[static_cast<std::size_t>(event.snapshot)] : nullptr;

        // Also show the neighbors this expansion just added to the frontier.
        while (i < events.size() && events[i].type == EventType::Discover) {
            std::size_t added = static_cast<std::size_t>(events[i].cell);
            if (static_cast<CellMark>(overlay.mark[added]) == CellMark::None) {
                overlay.mark[added] = static_cast<unsigned char>(CellMark::Frontier);
            }
            ++i;
        }
        if (skipToEnd) continue;

        std::ostringstream s;
        s << " " << renderer_.title(std::string("TRACE: ") + pathfinding::algorithmName(algorithm)) << "   "
          << renderer_.dim("5 x 7 maze, seed " + std::to_string(small.seed())) << "   step " << step << " of "
          << result.nodesExpanded << "\n";
        s << renderer_.drawMaze(small, overlay) << renderer_.legend(items) << "\n";
        s << "  Step " << step << ": " << describeStep(algorithm, cellLabel(small, event.cell), snapshot);
        if (event.cell == small.goal()) s << "\n  " << renderer_.good("This is the goal, so the search stops.");
        s << "\n\n";

        if (snapshot != nullptr) {
            if (algorithm == Algorithm::BFS) s << "  " << renderer_.strong("Queue") << ", front to back:";
            else if (algorithm == Algorithm::DFS) s << "  " << renderer_.strong("Stack") << ", top to bottom:";
            else s << "  " << renderer_.strong("Min-heap") << " in array order (index 0 is always the smallest):";
            if (snapshot->frontier.empty()) s << " (empty)";
            const std::size_t perLine = isHeap ? 5 : 8;
            const std::size_t limit = 30;
            for (std::size_t k = 0; k < snapshot->frontier.size() && k < limit; ++k) {
                if (k % perLine == 0) s << "\n    ";
                const pathfinding::FrontierEntry& entry = snapshot->frontier[k];
                if (isHeap) {
                    s << "[" << k << "] " << cellLabel(small, entry.cell) << (algorithm == Algorithm::Greedy ? " h=" : " f=")
                      << entry.priority << "   ";
                } else {
                    s << cellLabel(small, entry.cell) << "  ";
                }
            }
            if (snapshot->frontier.size() > limit) s << "\n    ... and " << snapshot->frontier.size() - limit << " more";
            s << "\n  " << renderer_.strong("cameFrom") << " hash map: " << snapshot->mapEntries
              << " entries (each cell the search has reached -> the cell it came from)\n";
        }
        s << "\n  " << renderer_.dim("Enter = next step    a + Enter = skip to the end    q + Enter = back to the menu")
          << "\n  ";

        terminal::clearScreen();
        std::cout << s.str() << std::flush;
        std::string answer;
        if (!terminal::readLine(answer)) {
            inputClosed_ = true;
            return;
        }
        answer = lowercase(answer);
        if (answer == "q") return;
        if (answer == "a") skipToEnd = true;
    }

    if (current >= 0) overlay.mark[static_cast<std::size_t>(current)] = static_cast<unsigned char>(CellMark::Explored);
    overlay.path = result.path;
    items.current = false;
    items.route = true;
    terminal::clearScreen();
    std::cout << " " << renderer_.title(std::string("TRACE: ") + pathfinding::algorithmName(algorithm))
              << "   finished after " << result.nodesExpanded << " expansions\n"
              << renderer_.drawMaze(small, overlay) << renderer_.legend(items) << "\n";
    if (result.found) {
        std::cout << "  Route: " << result.pathSteps << " steps, cost " << result.pathCost
                  << ". It was rebuilt by following cameFrom links back from the goal,\n"
                  << "  pushing each cell on a stack, then popping them in start-to-goal order.\n";
    } else {
        std::cout << "  No route exists.\n";
    }
    waitForEnter();
}

// ---------------------------------------------------------------------------
// Game mode
// ---------------------------------------------------------------------------

void App::playScreen() {
    int coinCount = maze_.cellCount() / 30;
    if (coinCount < 3) coinCount = 3;
    Game game(maze_, coinCount, maze_.seed() * 31 + 7);

    Overlay overlay(maze_.cellCount());
    overlay.coins = &game.coins();
    Renderer::LegendItems items;
    items.game = true;
    items.route = false;
    items.altLabel = "hint";
    std::string message = "Reach the red G. Coins are worth 25-100 points; mud costs " +
                          std::to_string(terrainCost(Terrain::Mud)) + ", water " +
                          std::to_string(terrainCost(Terrain::Water)) + ".";
    bool quit = false;

    {
        terminal::KeyReader keys;  // single-key input until this block ends
        terminal::clearScreen();
        terminal::hideCursor();
        while (!game.won()) {
            overlay.player = game.player();
            std::ostringstream s;
            s << terminal::homeSequence() << " " << renderer_.title("PLAY: walk from S to G as cheaply as you can")
              << renderer_.eraseLine() << "\n"
              << renderer_.dim(mazeSummary(maze_)) << renderer_.eraseLine() << "\n"
              << renderer_.drawMaze(maze_, overlay) << renderer_.legend(items)
              << "  Moves " << game.movesMade() << "   Cost so far " << game.totalCost() << " (best possible "
              << game.optimalCost() << ")   Coins " << game.coinsCollected() << " of "
              << game.coinsCollected() + game.coinsRemaining() << " (+" << game.coinPoints() << ")   Hints "
              << game.hintsUsed() << "   Undos " << game.undosUsed() << renderer_.eraseLine() << "\n"
              << renderer_.dim("  W A S D or arrows = move    U = undo (-" + std::to_string(Game::UNDO_PENALTY) +
                               ")    H = hint (-" + std::to_string(Game::HINT_PENALTY) + ")    Q = quit")
              << renderer_.eraseLine() << "\n"
              << "  > " << message << renderer_.eraseLine() << "\n" << terminal::clearBelowSequence();
            std::cout << s.str() << std::flush;

            int key = keys.readKey();
            if (key == terminal::KEY_EOF) {
                inputClosed_ = true;
                quit = true;
                break;
            }
            if (key == 'q' || key == 'Q' || key == 27) {
                quit = true;
                break;
            }

            bool isMove = true;
            Direction direction = Direction::Up;
            switch (key) {
                case 'w': case 'W': case terminal::KEY_UP: direction = Direction::Up; break;
                case 'd': case 'D': case terminal::KEY_RIGHT: direction = Direction::Right; break;
                case 's': case 'S': case terminal::KEY_DOWN: direction = Direction::Down; break;
                case 'a': case 'A': case terminal::KEY_LEFT: direction = Direction::Left; break;
                default: isMove = false; break;
            }

            if (isMove) {
                overlay.altPath.clear();  // a hint is only valid from where it was asked
                int pointsBefore = game.coinPoints();
                MoveResult outcome = game.move(direction);
                if (outcome == MoveResult::Blocked) {
                    message = "Bump! A wall is in the way.";
                } else if (outcome == MoveResult::GotCoin) {
                    message = "Picked up a " + std::to_string(game.coinPoints() - pointsBefore) + "-point coin!";
                } else {
                    Terrain t = maze_.terrain(game.player());
                    std::string cost = std::to_string(terrainCost(t));
                    message = t == Terrain::Mud     ? "Squelch. Mud: that step cost " + cost + "."
                              : t == Terrain::Water ? "Splash. Water: that step cost " + cost + "."
                                                    : "";
                }
            } else if (key == 'u' || key == 'U') {
                overlay.altPath.clear();
                message = game.undo() ? "Undid your last move (popped it off the undo stack, -" +
                                            std::to_string(Game::UNDO_PENALTY) + " points)."
                                      : "Nothing to undo.";
            } else if (key == 'h' || key == 'H') {
                overlay.altPath = game.hint();
                message = "Hint: A* says the violet route is the cheapest from here (-" +
                          std::to_string(Game::HINT_PENALTY) + " points).";
            } else {
                message = "Use W A S D or the arrow keys to move, U to undo, H for a hint, Q to quit.";
            }
        }
        terminal::showCursor();
    }  // the KeyReader restores normal line input here

    if (quit) return;

    // ---- Win screen ----
    pathfinding::SearchResult best = pathfinding::solve(maze_, Algorithm::Dijkstra);
    overlay.player = game.player();
    overlay.altPath.clear();
    overlay.path = best.path;
    items.route = true;
    items.routeLabel = "cheapest possible route";
    items.altLabel = nullptr;

    // "+953", "-100", or "0" for a line that adds nothing.
    auto signedPoints = [](int points) {
        return points > 0 ? "+" + std::to_string(points) : points < 0 ? std::to_string(points) : std::string("0");
    };
    std::ostringstream s;
    s << " " << renderer_.good("YOU MADE IT!") << "\n" << renderer_.drawMaze(maze_, overlay) << renderer_.legend(items) << "\n"
      << "  Your cost ......... " << std::setw(4) << game.totalCost() << "  (best possible " << game.optimalCost()
      << ")      efficiency  " << std::setw(6) << signedPoints(game.efficiencyPoints()) << "\n"
      << "  Coins ............. " << std::setw(4) << game.coinsCollected() << "  collected"
      << "                   " << std::setw(6) << signedPoints(game.coinPoints()) << "\n"
      << "  Hints ............. " << std::setw(4) << game.hintsUsed() << "  x -" << Game::HINT_PENALTY
      << "                      " << std::setw(6) << signedPoints(-game.hintsUsed() * Game::HINT_PENALTY) << "\n"
      << "  Undos ............. " << std::setw(4) << game.undosUsed() << "  x -" << Game::UNDO_PENALTY
      << "                       " << std::setw(6) << signedPoints(-game.undosUsed() * Game::UNDO_PENALTY) << "\n"
      << "  " << renderer_.strong("SCORE") << "                                                 "
      << renderer_.strong(std::to_string(game.score())) << "\n\n";
    terminal::clearScreen();
    std::cout << s.str() << "  Your name for the leaderboard (Enter = anonymous): " << std::flush;

    std::string name;
    if (!terminal::readLine(name)) {
        inputClosed_ = true;
        return;
    }
    leaderboard_.recordGame(name, game.score());
    bool saved = leaderboard_.save(LEADERBOARD_FILE);

    std::string key = Leaderboard::sanitizeName(name);
    DynamicArray<PlayerRecord> ranking = leaderboard_.topK(static_cast<int>(leaderboard_.playerCount()));
    int rank = 0;
    for (std::size_t r = 0; r < ranking.size(); ++r) {
        if (ranking[r].name == key) rank = static_cast<int>(r) + 1;
    }
    std::cout << "\n  " << (saved ? "Saved." : "Could not write leaderboard.txt.") << " " << key
              << " is ranked #" << rank << " of " << leaderboard_.playerCount() << " players.\n";
    waitForEnter();
}

// ---------------------------------------------------------------------------
// Leaderboard, benchmark, new maze, settings
// ---------------------------------------------------------------------------

void App::leaderboardScreen() {
    const int shown = 10;
    DynamicArray<PlayerRecord> top = leaderboard_.topK(shown);
    std::ostringstream s;
    s << "\n " << renderer_.title("LEADERBOARD") << renderer_.dim("   best score per player, saved in leaderboard.txt")
      << "\n\n";
    if (top.empty()) {
        s << "  No games recorded yet. Play the maze (option 8) to get on the board.\n";
    } else {
        s << "  " << std::right << std::setw(4) << "Rank" << "   " << std::left << std::setw(18) << "Player" << std::right
          << std::setw(10) << "Best" << std::setw(8) << "Games" << "\n";
        for (std::size_t r = 0; r < top.size(); ++r) {
            s << "  " << std::right << std::setw(4) << r + 1 << "   " << std::left << std::setw(18) << top[r].name
              << std::right << std::setw(10) << top[r].bestScore << std::setw(8) << top[r].gamesPlayed << "\n";
        }
        s << "\n  " << renderer_.dim(std::to_string(leaderboard_.playerCount()) +
                                     " players stored in a hash map; the top " + std::to_string(shown) +
                                     " are picked with a min-heap of size " + std::to_string(shown) + ".")
          << "\n";
    }
    terminal::clearScreen();
    std::cout << s.str();
    waitForEnter();
}

void App::benchmarkScreen() {
    terminal::clearScreen();
    std::cout << "\n " << renderer_.title("PERFORMANCE BENCHMARK") << "\n\n"
              << "  Running five experiments on inputs up to 640,000 cells. This takes 5-10 seconds...\n\n"
              << std::flush;
    benchmark::Config config;
    config.quick = false;
    benchmark::runAll(std::cout, config);
    std::cout << "\n  Scroll up to see every table. Same run without the menu:  maze_runner --benchmark\n";
    waitForEnter();
}

void App::newMazeScreen() {
    // A fresh seed from the clock, kept short so it is easy to type back in Settings.
    Random rng(static_cast<std::uint64_t>(std::chrono::steady_clock::now().time_since_epoch().count()));
    settings_.seed = rng.next() % 1000000;
    regenerate();

    Overlay overlay(maze_.cellCount());
    Renderer::LegendItems items;
    items.route = false;
    int treeEdges = maze_.cellCount() - 1;
    std::ostringstream s;
    s << " " << renderer_.title("NEW MAZE") << "\n" << renderer_.dim(mazeSummary(maze_)) << "\n"
      << renderer_.drawMaze(maze_, overlay) << renderer_.legend(items) << "\n"
      << "  The spanning tree carved by the stack-based backtracker has " << treeEdges << " passages;\n"
      << "  knocking down extra walls added " << maze_.passageCount() - treeEdges
      << " more, creating loops so several routes exist.\n";
    terminal::clearScreen();
    std::cout << s.str();
    waitForEnter();
}

void App::settingsScreen() {
    const Settings before = settings_;
    const char* speedNames[4] = {"instant", "fast", "normal", "slow"};
    while (!inputClosed_) {
        std::ostringstream s;
        s << "\n " << renderer_.title("SETTINGS") << "\n\n"
          << "    1) Rows ................... " << std::left << std::setw(10) << settings_.rows << "(2-"
          << Settings::MAX_ROWS << ")\n"
          << "    2) Columns ................ " << std::setw(10) << settings_.cols << "(2-" << Settings::MAX_COLS << ")\n"
          << "    3) Seed ................... " << std::setw(10) << settings_.seed << "(same seed = same maze)\n"
          << "    4) Extra loops ............ " << std::setw(10) << (std::to_string(settings_.loopPercent) + "%")
          << "(0-100% of leftover walls knocked down)\n"
          << "    5) Mud and water .......... " << std::setw(10) << (std::to_string(settings_.terrainPercent) + "%")
          << "(0-60% of cells)\n"
          << "    6) Animation speed ........ " << std::setw(10) << speedNames[settings_.speed]
          << "(0 instant, 1 fast, 2 normal, 3 slow)\n"
          << "    7) Colors ................. " << std::setw(10) << (settings_.color ? "on" : "off")
          << "(off = plain text for simple consoles)\n"
          << std::right << "    0) Back to the menu\n\n";
        terminal::clearScreen();
        std::cout << s.str();

        int choice = 0;
        if (!askNumber("  Change which setting? ", 0, 7, choice) || choice == 0) break;
        int value = 0;
        switch (choice) {
            case 1:
                if (askNumber("  Rows (2-" + std::to_string(Settings::MAX_ROWS) + "): ", 2, Settings::MAX_ROWS, value))
                    settings_.rows = value;
                break;
            case 2:
                if (askNumber("  Columns (2-" + std::to_string(Settings::MAX_COLS) + "): ", 2, Settings::MAX_COLS, value))
                    settings_.cols = value;
                break;
            case 3:
                if (askNumber("  Seed (0-999999999): ", 0, 999999999, value))
                    settings_.seed = static_cast<std::uint64_t>(value);
                break;
            case 4:
                if (askNumber("  Extra loops, percent (0-100): ", 0, 100, value)) settings_.loopPercent = value;
                break;
            case 5:
                if (askNumber("  Mud and water, percent (0-60): ", 0, 60, value)) settings_.terrainPercent = value;
                break;
            case 6:
                if (askNumber("  Speed (0 instant, 1 fast, 2 normal, 3 slow): ", 0, 3, value)) settings_.speed = value;
                break;
            case 7:
                settings_.color = !settings_.color;
                renderer_.setColor(settings_.color);
                terminal::setAnsiEnabled(settings_.color);
                break;
            default:
                break;
        }
    }
    if (settings_.rows != before.rows || settings_.cols != before.cols || settings_.seed != before.seed ||
        settings_.loopPercent != before.loopPercent || settings_.terrainPercent != before.terrainPercent) {
        regenerate();
    }
}

// ---------------------------------------------------------------------------
// Small helpers
// ---------------------------------------------------------------------------

std::string App::mazeSummary(const Maze& maze) const {
    std::ostringstream s;
    s << "  Maze " << maze.rows() << " x " << maze.cols() << " (" << maze.cellCount() << " cells, "
      << maze.passageCount() << " passages)  |  seed " << maze.seed() << "  |  loops " << settings_.loopPercent
      << "%  |  mud and water " << settings_.terrainPercent << "%";
    return s.str();
}

std::string App::cellLabel(const Maze& maze, int cell) const {
    return "(" + std::to_string(maze.rowOf(cell)) + "," + std::to_string(maze.colOf(cell)) + ")";
}

bool App::waitForEnter(const std::string& prompt) {
    std::cout << "\n  " << renderer_.dim(prompt) << std::flush;
    std::string ignored;
    if (!terminal::readLine(ignored)) {
        inputClosed_ = true;
        return false;
    }
    return true;
}

bool App::askNumber(const std::string& prompt, int low, int high, int& value) {
    while (true) {
        std::cout << prompt << std::flush;
        std::string line;
        if (!terminal::readLine(line)) {
            inputClosed_ = true;
            return false;
        }
        int parsed = 0;
        if (parseNumber(line, parsed) && parsed >= low && parsed <= high) {
            value = parsed;
            return true;
        }
        std::cout << "  Please enter a whole number from " << low << " to " << high << ".\n";
    }
}
