/**
 * @file App.h
 * @brief The interactive program: menus and every screen.
 *
 * App owns the current maze, the settings and the leaderboard. Each screen
 * asks the core (Maze, Pathfinder, Game, Leaderboard) to do the work and the
 * Renderer to draw the result. No algorithm lives in this file.
 */
#ifndef APP_H
#define APP_H

#include <cstdint>
#include <string>

#include "core/Maze.h"
#include "core/Pathfinder.h"
#include "game/Leaderboard.h"
#include "ui/Renderer.h"

struct Settings {
    int rows = 12;
    int cols = 19;
    std::uint64_t seed = 6104;  // a maze where the five algorithms clearly disagree
    int loopPercent = 10;       // share of leftover walls knocked down
    int terrainPercent = 15;    // share of cells that are mud or water
    int speed = 2;              // 0 instant, 1 fast, 2 normal, 3 slow
    bool color = true;

    static constexpr int MAX_ROWS = 25;  // largest maze that fits on a screen
    static constexpr int MAX_COLS = 40;
};

class App {
public:
    explicit App(const Settings& settings);

    /** Shows the main menu until the user quits. Returns the process exit code. */
    int run();

private:
    // Screens
    bool mainMenu();  // returns false when the user chooses to quit
    void solveScreen(pathfinding::Algorithm algorithm);
    void raceScreen();
    void traceScreen();
    void playScreen();
    void leaderboardScreen();
    void benchmarkScreen();
    void settingsScreen();
    void newMazeScreen();

    // Helpers
    void regenerate();
    MazeOptions mazeOptions() const;
    void animate(const pathfinding::SearchResult& result, const std::string& heading);
    std::string statsBlock(const pathfinding::SearchResult& result) const;
    std::string mazeSummary(const Maze& maze) const;
    std::string cellLabel(const Maze& maze, int cell) const;
    bool waitForEnter(const std::string& prompt = "Press Enter to return to the menu...");
    bool askNumber(const std::string& prompt, int low, int high, int& value);

    Settings settings_;
    Maze maze_;
    Renderer renderer_;
    Leaderboard leaderboard_;
    bool inputClosed_;  // true once standard input has ended (e.g. a scripted demo finished)
};

#endif  // APP_H
