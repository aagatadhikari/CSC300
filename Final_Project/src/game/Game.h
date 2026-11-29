/**
 * @file Game.h
 * @brief Game mode: walk from S to G, collect coins, undo moves, ask for hints.
 *
 * DATA STRUCTURES IN PLAY
 *   Stack<Move>        undo history. Each move is pushed; undo pops the most
 *                      recent one and reverses it (position, cost and any
 *                      coin picked up). LIFO is exactly "most recent first".
 *   HashMap<int,int>   coins: cell -> coin value. Only a handful of cells hold
 *                      a coin, so a map keyed by cell id stores just those,
 *                      and checking "is there a coin here?" on every step is
 *                      O(1) on average.
 *   Min-heap (A*)      a hint is an A* search from the player's cell.
 *   Min-heap (Dijkstra) "par": the cheapest possible cost from S to G,
 *                      which the score is measured against.
 */
#ifndef GAME_H
#define GAME_H

#include <cstdint>

#include "core/Maze.h"
#include "ds/DynamicArray.h"
#include "ds/HashMap.h"
#include "ds/Stack.h"

enum class Direction { Up, Right, Down, Left };

enum class MoveResult {
    Moved,       // stepped onto an empty cell
    GotCoin,     // stepped onto a coin and collected it
    Blocked,     // a wall or the edge of the maze is in the way
    Won,         // reached the goal
    AlreadyWon   // the game is over; moves are ignored
};

/** One entry of the undo history. */
struct Move {
    int from = -1;
    int to = -1;
    int cost = 0;       // terrain cost paid for the step
    int coinValue = 0;  // value of the coin collected at `to` (0 if none)
};

class Game {
public:
    static constexpr int HINT_PENALTY = 100;
    static constexpr int UNDO_PENALTY = 20;

    /**
     * Starts a game on `maze` (which must outlive the game) with `coinCount`
     * coins placed at random empty cells chosen from `seed`.
     */
    Game(const Maze& maze, int coinCount, std::uint64_t seed);

    /** Tries to step one cell in `direction`. */
    MoveResult move(Direction direction);

    /** Reverses the most recent move. Returns false if there is nothing to undo. */
    bool undo();

    /** A* from the player's cell to the goal. Counts as one hint used. */
    DynamicArray<int> hint();

    int player() const { return player_; }
    bool won() const { return won_; }
    int movesMade() const { return static_cast<int>(history_.size()); }
    int totalCost() const { return totalCost_; }
    int optimalCost() const { return optimalCost_; }
    int coinsCollected() const { return coinsCollected_; }
    int coinPoints() const { return coinPoints_; }
    int coinsRemaining() const { return static_cast<int>(coins_.size()); }
    int hintsUsed() const { return hintsUsed_; }
    int undosUsed() const { return undosUsed_; }
    const HashMap<int, int>& coins() const { return coins_; }

    /**
     * Final score (0 until the goal is reached):
     *   1000 x (optimal cost / your cost)  +  coin points
     *   - 100 per hint  - 20 per undo,  never below 0.
     * A perfect run with no coins, hints or undos scores exactly 1000.
     */
    int score() const;

    /** The first part of the score: round(1000 x optimal cost / your cost). */
    int efficiencyPoints() const;

    /** Places (or replaces) a coin. Used by the tests to build known layouts. */
    void setCoin(int cell, int value);

    /** Removes every coin. Used by the tests. */
    void clearCoins();

private:
    void placeRandomCoins(int coinCount, std::uint64_t seed);

    const Maze& maze_;
    int player_;
    bool won_;
    int totalCost_;
    int optimalCost_;
    int coinsCollected_;
    int coinPoints_;
    int hintsUsed_;
    int undosUsed_;
    Stack<Move> history_;     // undo history, most recent move on top
    HashMap<int, int> coins_; // cell -> coin value
};

#endif  // GAME_H
