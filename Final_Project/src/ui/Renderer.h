/**
 * @file Renderer.h
 * @brief Turns a Maze plus highlights into colored terminal text.
 *
 * The maze is drawn on a (2*rows + 1) x (2*cols + 1) grid of "units":
 * cells sit at odd coordinates, and the units between them are either a
 * wall or an open passage. Each unit is printed two characters wide so the
 * maze looks square.
 *
 *     ##########          cell (0,0) is unit (1,1)
 *     ##S       ##        the gap between (0,0) and (0,1) is unit (1,2)
 *     ##  ####  ##
 *
 * With colors off (--no-color) everything is drawn with ASCII symbols instead.
 */
#ifndef RENDERER_H
#define RENDERER_H

#include <string>

#include "core/Maze.h"
#include "ds/DynamicArray.h"
#include "ds/HashMap.h"

/** How a cell is highlighted while a search is replayed. */
enum class CellMark : unsigned char { None, Frontier, Explored, Current };

/** Everything drawn on top of the bare maze. */
struct Overlay {
    explicit Overlay(int cellCount);

    /** Removes every search mark (keeps routes, player and coins). */
    void clearMarks();

    DynamicArray<unsigned char> mark;   // a CellMark per cell
    DynamicArray<int> parent;           // explored cell -> the cell it was reached from, -1 = none
    DynamicArray<int> path;             // gold route
    DynamicArray<int> altPath;          // violet route: BFS's route in race mode, a hint in game mode
    int player = -1;                    // game mode: the player's cell
    const HashMap<int, int>* coins = nullptr;  // game mode: cell -> coin value
};

class Renderer {
public:
    explicit Renderer(bool color = true) : color_(color) {}

    void setColor(bool on) { color_ = on; }
    bool color() const { return color_; }

    /** The maze with its overlay: 2*rows+1 lines, each ending in a newline. */
    std::string drawMaze(const Maze& maze, const Overlay& overlay) const;

    /** Which symbols the legend line should explain. */
    struct LegendItems {
        bool search = false;   // frontier / explored
        bool current = false;  // trace mode's current cell
        bool route = true;     // gold route
        const char* routeLabel = "route";
        const char* altLabel = nullptr;  // violet route, if shown
        bool game = false;     // player and coins
    };
    std::string legend(const LegendItems& items) const;

    // Styled text for headings and messages (plain text when colors are off).
    std::string title(const std::string& text) const;
    std::string dim(const std::string& text) const;
    std::string good(const std::string& text) const;
    std::string warn(const std::string& text) const;
    std::string strong(const std::string& text) const;

    /** Clears from the cursor to the end of the line (keeps redrawn frames clean). */
    std::string eraseLine() const;

private:
    std::string paint(const std::string& text, const char* style) const;

    bool color_;
};

#endif  // RENDERER_H
