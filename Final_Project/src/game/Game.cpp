/**
 * @file Game.cpp
 * @brief Game mode rules. See Game.h for which data structure does what.
 */
#include "game/Game.h"

#include <cmath>
#include <stdexcept>

#include "core/Pathfinder.h"
#include "core/Random.h"

Game::Game(const Maze& maze, int coinCount, std::uint64_t seed)
    : maze_(maze), player_(maze.start()), won_(maze.start() == maze.goal()), totalCost_(0),
      optimalCost_(0), coinsCollected_(0), coinPoints_(0), hintsUsed_(0), undosUsed_(0) {
    // "Par" for the score: the cheapest possible cost, found with Dijkstra.
    pathfinding::SearchResult best = pathfinding::solve(maze_, pathfinding::Algorithm::Dijkstra);
    if (!best.found) throw std::invalid_argument("Game: the goal cannot be reached in this maze");
    optimalCost_ = best.pathCost;
    placeRandomCoins(coinCount, seed);
}

void Game::placeRandomCoins(int coinCount, std::uint64_t seed) {
    static const int COIN_VALUES[3] = {25, 50, 100};
    Random rng(seed);
    int freeCells = maze_.cellCount() - 2;  // every cell except start and goal
    if (coinCount > freeCells) coinCount = freeCells < 0 ? 0 : freeCells;

    while (static_cast<int>(coins_.size()) < coinCount) {
        int cell = rng.nextInt(maze_.cellCount());
        if (cell == maze_.start() || cell == maze_.goal()) continue;
        // insertIfAbsent refuses a cell that already has a coin, so we simply draw again.
        coins_.insertIfAbsent(cell, COIN_VALUES[rng.nextInt(3)]);
    }
}

MoveResult Game::move(Direction direction) {
    if (won_) return MoveResult::AlreadyWon;

    int d = static_cast<int>(direction);  // Up, Right, Down, Left match DIRECTION_ROW/COL
    int next = maze_.neighborCell(player_, DIRECTION_ROW[d], DIRECTION_COL[d]);
    if (next == -1 || !maze_.hasPassage(player_, next)) return MoveResult::Blocked;

    Move step;
    step.from = player_;
    step.to = next;
    step.cost = maze_.graph().edgeWeight(player_, next);

    // Coin check: one hash map lookup, O(1) on average.
    if (const int* value = coins_.find(next)) {
        step.coinValue = *value;
        coins_.remove(next);
        coinPoints_ += step.coinValue;
        ++coinsCollected_;
    }

    history_.push(step);
    player_ = next;
    totalCost_ += step.cost;

    if (player_ == maze_.goal()) {
        won_ = true;
        return MoveResult::Won;
    }
    return step.coinValue > 0 ? MoveResult::GotCoin : MoveResult::Moved;
}

bool Game::undo() {
    if (won_ || history_.empty()) return false;
    Move last = history_.pop();  // the most recent move
    player_ = last.from;
    totalCost_ -= last.cost;
    if (last.coinValue > 0) {  // put the coin back where it was
        coins_.put(last.to, last.coinValue);
        coinPoints_ -= last.coinValue;
        --coinsCollected_;
    }
    ++undosUsed_;
    return true;
}

DynamicArray<int> Game::hint() {
    ++hintsUsed_;
    pathfinding::SearchResult route =
        pathfinding::solve(maze_, pathfinding::Algorithm::AStar, player_, maze_.goal());
    return route.path;
}

int Game::efficiencyPoints() const {
    int yourCost = totalCost_ > 0 ? totalCost_ : 1;
    double efficiency = static_cast<double>(optimalCost_) / static_cast<double>(yourCost);
    return static_cast<int>(std::lround(1000.0 * efficiency));
}

int Game::score() const {
    if (!won_) return 0;
    int points = efficiencyPoints() + coinPoints_ - HINT_PENALTY * hintsUsed_ - UNDO_PENALTY * undosUsed_;
    return points < 0 ? 0 : points;
}

void Game::setCoin(int cell, int value) {
    if (cell < 0 || cell >= maze_.cellCount()) throw std::out_of_range("Game::setCoin: bad cell");
    coins_.put(cell, value);
}

void Game::clearCoins() { coins_.clear(); }
