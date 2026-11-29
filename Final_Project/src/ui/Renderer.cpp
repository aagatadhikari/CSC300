/**
 * @file Renderer.cpp
 * @brief Builds each frame as one string so it can be printed in a single write (no flicker).
 */
#include "ui/Renderer.h"

namespace {

// What a display unit shows, from least to most important.
enum Unit : unsigned char { WALL, OPEN, FRONTIER, EXPLORED, CURRENT, PATH, ALT_PATH };

// ANSI styles (256-color). Each starts with 0 (reset) so styles never pile up.
const char* const RESET = "\x1b[0m";
const char* const STYLE_WALL = "\x1b[0;48;5;250m";
const char* const STYLE_OPEN = "\x1b[0m";
const char* const STYLE_MUD = "\x1b[0;38;5;136m";
const char* const STYLE_WATER = "\x1b[0;38;5;39m";
const char* const STYLE_COIN = "\x1b[0;1;38;5;220m";
const char* const STYLE_FRONTIER = "\x1b[0;48;5;80;38;5;16m";
const char* const STYLE_EXPLORED = "\x1b[0;48;5;31;38;5;255m";
const char* const STYLE_CURRENT = "\x1b[0;1;48;5;208;38;5;16m";
const char* const STYLE_PATH = "\x1b[0;48;5;220;38;5;16m";
const char* const STYLE_ALT = "\x1b[0;48;5;177;38;5;16m";
const char* const STYLE_START = "\x1b[0;1;48;5;34;38;5;255m";
const char* const STYLE_GOAL = "\x1b[0;1;48;5;160;38;5;255m";
const char* const STYLE_PLAYER = "\x1b[0;1;48;5;208;38;5;16m";

const char* const STYLE_TITLE = "\x1b[0;1;38;5;45m";
const char* const STYLE_DIM = "\x1b[0;38;5;245m";
const char* const STYLE_GOOD = "\x1b[0;1;38;5;77m";
const char* const STYLE_WARN = "\x1b[0;1;38;5;214m";
const char* const STYLE_STRONG = "\x1b[0;1m";

const char* unitStyle(Unit unit) {
    switch (unit) {
        case WALL: return STYLE_WALL;
        case OPEN: return STYLE_OPEN;
        case FRONTIER: return STYLE_FRONTIER;
        case EXPLORED: return STYLE_EXPLORED;
        case CURRENT: return STYLE_CURRENT;
        case PATH: return STYLE_PATH;
        case ALT_PATH: return STYLE_ALT;
    }
    return STYLE_OPEN;
}

/** ASCII symbols used when colors are off. */
const char* unitGlyph(Unit unit) {
    switch (unit) {
        case WALL: return "##";
        case OPEN: return "  ";
        case FRONTIER: return "oo";
        case EXPLORED: return "..";
        case CURRENT: return "<>";
        case PATH: return "**";
        case ALT_PATH: return "++";
    }
    return "  ";
}

const char* terrainGlyph(Terrain terrain) {
    switch (terrain) {
        case Terrain::Mud: return "::";
        case Terrain::Water: return "~~";
        default: return "  ";
    }
}

Unit unitForMark(CellMark mark) {
    switch (mark) {
        case CellMark::Frontier: return FRONTIER;
        case CellMark::Explored: return EXPLORED;
        case CellMark::Current: return CURRENT;
        default: return OPEN;
    }
}

}  // namespace

// ---------------------------------------------------------------------------
// Overlay
// ---------------------------------------------------------------------------

Overlay::Overlay(int cellCount)
    : mark(static_cast<std::size_t>(cellCount), static_cast<unsigned char>(CellMark::None)),
      parent(static_cast<std::size_t>(cellCount), -1) {}

void Overlay::clearMarks() {
    for (std::size_t i = 0; i < mark.size(); ++i) {
        mark[i] = static_cast<unsigned char>(CellMark::None);
        parent[i] = -1;
    }
}

// ---------------------------------------------------------------------------
// Renderer
// ---------------------------------------------------------------------------

std::string Renderer::drawMaze(const Maze& maze, const Overlay& overlay) const {
    const int rows = maze.rows();
    const int cols = maze.cols();
    const int height = 2 * rows + 1;
    const int width = 2 * cols + 1;

    // 1. Walls and passages.
    DynamicArray<unsigned char> units(static_cast<std::size_t>(height * width), WALL);
    auto unitAt = [&](int y, int x) -> unsigned char& {
        return units[static_cast<std::size_t>(y * width + x)];
    };
    auto cellUnit = [&](int cell) -> unsigned char& {
        return unitAt(2 * maze.rowOf(cell) + 1, 2 * maze.colOf(cell) + 1);
    };
    // The unit between two adjacent cells sits halfway between their units.
    auto gapUnit = [&](int a, int b) -> unsigned char& {
        return unitAt(maze.rowOf(a) + maze.rowOf(b) + 1, maze.colOf(a) + maze.colOf(b) + 1);
    };

    for (int cell = 0; cell < maze.cellCount(); ++cell) {
        cellUnit(cell) = OPEN;
        int right = maze.neighborCell(cell, 0, 1);
        int down = maze.neighborCell(cell, 1, 0);
        if (right != -1 && maze.hasPassage(cell, right)) gapUnit(cell, right) = OPEN;
        if (down != -1 && maze.hasPassage(cell, down)) gapUnit(cell, down) = OPEN;
    }

    // 2. Search marks. An explored cell also colors the passage to its parent,
    //    so the explored region is drawn as the tree the search actually built.
    for (int cell = 0; cell < maze.cellCount(); ++cell) {
        CellMark m = static_cast<CellMark>(overlay.mark[static_cast<std::size_t>(cell)]);
        if (m == CellMark::None) continue;
        cellUnit(cell) = unitForMark(m);
        int from = overlay.parent[static_cast<std::size_t>(cell)];
        if ((m == CellMark::Explored || m == CellMark::Current) && from >= 0 && from != cell &&
            maze.areAdjacent(cell, from)) {
            gapUnit(cell, from) = EXPLORED;
        }
    }

    // 3. Routes: violet first, then gold on top where they overlap.
    auto markRoute = [&](const DynamicArray<int>& route, Unit kind) {
        for (std::size_t i = 0; i < route.size(); ++i) {
            cellUnit(route[i]) = kind;
            if (i > 0 && maze.areAdjacent(route[i - 1], route[i])) gapUnit(route[i - 1], route[i]) = kind;
        }
    };
    markRoute(overlay.altPath, ALT_PATH);
    markRoute(overlay.path, PATH);

    // 4. Print, switching style only when it changes.
    std::string out;
    out.reserve(static_cast<std::size_t>(height * (width * 2 + 24)));
    for (int y = 0; y < height; ++y) {
        const char* currentStyle = nullptr;
        for (int x = 0; x < width; ++x) {
            Unit unit = static_cast<Unit>(unitAt(y, x));
            const char* style = unitStyle(unit);
            const char* glyph = color_ ? "  " : unitGlyph(unit);

            if (y % 2 == 1 && x % 2 == 1) {  // a cell (not a wall or gap): special symbols
                int cell = maze.cellId((y - 1) / 2, (x - 1) / 2);
                bool hasCoin = overlay.coins != nullptr && overlay.coins->contains(cell);
                if (cell == overlay.player) {
                    style = STYLE_PLAYER;
                    glyph = "@ ";
                } else if (cell == maze.start()) {
                    style = STYLE_START;
                    glyph = "S ";
                } else if (cell == maze.goal()) {
                    style = STYLE_GOAL;
                    glyph = "G ";
                } else if (hasCoin) {
                    if (unit == OPEN) style = STYLE_COIN;
                    glyph = "$ ";
                } else if (unit == OPEN || color_) {
                    Terrain t = maze.terrain(cell);
                    if (t != Terrain::Ground) {
                        glyph = terrainGlyph(t);
                        if (unit == OPEN) style = (t == Terrain::Mud) ? STYLE_MUD : STYLE_WATER;
                    }
                }
            }

            if (color_ && style != currentStyle) {
                out += style;
                currentStyle = style;
            }
            out += glyph;
        }
        if (color_) out += RESET;
        out += eraseLine();
        out += '\n';
    }
    return out;
}

std::string Renderer::legend(const LegendItems& items) const {
    // A two-character swatch in color mode, the ASCII symbol otherwise.
    auto swatch = [this](const char* style, const char* plain) {
        return color_ ? std::string(style) + plain + RESET : std::string(plain);
    };
    std::string text = " ";
    text += swatch(STYLE_START, "S ") + " start  ";
    text += swatch(STYLE_GOAL, "G ") + " goal  ";
    if (items.game) {
        text += swatch(STYLE_PLAYER, "@ ") + " you  ";
        text += swatch(STYLE_COIN, "$ ") + " coin  ";
    }
    if (items.search) {
        text += swatch(STYLE_FRONTIER, color_ ? "  " : "oo") + " frontier  ";
        text += swatch(STYLE_EXPLORED, color_ ? "  " : "..") + " explored  ";
    }
    if (items.current) text += swatch(STYLE_CURRENT, color_ ? "  " : "<>") + " just expanded  ";
    if (items.route) text += swatch(STYLE_PATH, color_ ? "  " : "**") + " " + items.routeLabel + "  ";
    if (items.altLabel != nullptr) {
        text += swatch(STYLE_ALT, color_ ? "  " : "++") + " " + items.altLabel + "  ";
    }
    text += swatch(STYLE_MUD, "::") + " mud (cost " + std::to_string(terrainCost(Terrain::Mud)) + ")  ";
    text += swatch(STYLE_WATER, "~~") + " water (cost " + std::to_string(terrainCost(Terrain::Water)) + ")";
    return text + eraseLine() + "\n";
}

std::string Renderer::paint(const std::string& text, const char* style) const {
    return color_ ? std::string(style) + text + RESET : text;
}

std::string Renderer::title(const std::string& text) const { return paint(text, STYLE_TITLE); }
std::string Renderer::dim(const std::string& text) const { return paint(text, STYLE_DIM); }
std::string Renderer::good(const std::string& text) const { return paint(text, STYLE_GOOD); }
std::string Renderer::warn(const std::string& text) const { return paint(text, STYLE_WARN); }
std::string Renderer::strong(const std::string& text) const { return paint(text, STYLE_STRONG); }
std::string Renderer::eraseLine() const { return color_ ? "\x1b[K" : ""; }
