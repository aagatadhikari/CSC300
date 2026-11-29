/**
 * @file test_game_leaderboard.cpp
 * @brief Game rules (movement, coins, undo, hints, score) and the leaderboard.
 */
#include <cstdio>
#include <fstream>
#include <stdexcept>
#include <string>

#include "TestFramework.h"
#include "core/Maze.h"
#include "game/Game.h"
#include "game/Leaderboard.h"

namespace {

/**
 *     0 - 1 - 2      start = 0, goal = 5
 *     |       |      two routes of 3 steps each
 *     3 - 4 - 5
 */
Maze ring() {
    Maze maze(2, 3);
    maze.carvePassage(0, 1);
    maze.carvePassage(1, 2);
    maze.carvePassage(2, 5);
    maze.carvePassage(0, 3);
    maze.carvePassage(3, 4);
    maze.carvePassage(4, 5);
    return maze;
}

}  // namespace

// ===========================================================================
// Game
// ===========================================================================

TEST(game_wallsAndEdgesBlockMovement) {
    Maze maze(2, 3);  // like the ring but with the wall between 0 and 1 still standing
    maze.carvePassage(1, 2);
    maze.carvePassage(2, 5);
    maze.carvePassage(0, 3);
    maze.carvePassage(3, 4);
    maze.carvePassage(4, 5);
    Game game(maze, 0, 1);
    CHECK(game.move(Direction::Up) == MoveResult::Blocked);     // edge of the maze
    CHECK(game.move(Direction::Left) == MoveResult::Blocked);   // edge of the maze
    CHECK(game.move(Direction::Right) == MoveResult::Blocked);  // wall
    CHECK_EQ(game.player(), 0);
    CHECK_EQ(game.totalCost(), 0);
    CHECK_EQ(game.movesMade(), 0);
    CHECK(game.move(Direction::Down) == MoveResult::Moved);
    CHECK_EQ(game.player(), 3);
}

TEST(game_terrainCostsAndCoinPickup) {
    Maze maze = ring();
    maze.setTerrain(1, Terrain::Mud);
    Game game(maze, 0, 1);
    game.setCoin(2, 50);
    CHECK_EQ(game.coinsRemaining(), 1);

    CHECK(game.move(Direction::Right) == MoveResult::Moved);  // into mud
    CHECK_EQ(game.totalCost(), 5);
    CHECK(game.move(Direction::Right) == MoveResult::GotCoin);
    CHECK_EQ(game.totalCost(), 6);
    CHECK_EQ(game.coinPoints(), 50);
    CHECK_EQ(game.coinsCollected(), 1);
    CHECK_EQ(game.coinsRemaining(), 0);
    CHECK(!game.coins().contains(2));  // removed from the hash map
}

TEST(game_undoRestoresPositionCostAndCoins) {
    Maze maze = ring();
    Game game(maze, 0, 1);
    game.setCoin(2, 100);
    game.move(Direction::Right);
    game.move(Direction::Right);  // collects the coin at 2
    CHECK_EQ(game.coinPoints(), 100);

    CHECK(game.undo());  // most recent move first (LIFO)
    CHECK_EQ(game.player(), 1);
    CHECK_EQ(game.totalCost(), 1);
    CHECK_EQ(game.coinPoints(), 0);
    CHECK(game.coins().contains(2));  // the coin is back
    CHECK(game.undo());
    CHECK_EQ(game.player(), 0);
    CHECK_EQ(game.totalCost(), 0);
    CHECK(!game.undo());  // nothing left to undo
    CHECK_EQ(game.undosUsed(), 2);
}

TEST(game_hintIsTheCheapestRouteFromThePlayer) {
    Maze maze = ring();
    maze.setTerrain(1, Terrain::Water);
    Game game(maze, 0, 1);
    DynamicArray<int> hint = game.hint();
    CHECK_EQ(game.hintsUsed(), 1);
    CHECK_EQ(hint.size(), 4u);
    CHECK_EQ(hint[0], 0);  // starts where the player stands
    CHECK_EQ(hint[1], 3);  // avoids the water at cell 1
    CHECK_EQ(hint[3], 5);

    game.move(Direction::Right);  // into the water anyway
    DynamicArray<int> fromHere = game.hint();
    CHECK_EQ(fromHere[0], 1);
    CHECK_EQ(fromHere.back(), 5);
}

TEST(game_winningAndScoring) {
    Maze maze = ring();
    Game perfect(maze, 0, 1);
    CHECK_EQ(perfect.optimalCost(), 3);
    CHECK_EQ(perfect.score(), 0);  // no score before reaching the goal
    perfect.move(Direction::Right);
    perfect.move(Direction::Right);
    CHECK(perfect.move(Direction::Down) == MoveResult::Won);
    CHECK(perfect.won());
    CHECK_EQ(perfect.score(), 1000);  // optimal cost, no coins, hints or undos
    CHECK(perfect.move(Direction::Left) == MoveResult::AlreadyWon);
    CHECK(!perfect.undo());  // the game is over

    // A detour (cost 5 instead of 3), one 100-point coin, one hint:
    // round(1000 * 3 / 5) + 100 - 100 = 600.
    Game detour(maze, 0, 1);
    detour.setCoin(1, 100);
    detour.hint();
    detour.move(Direction::Down);
    detour.move(Direction::Up);
    detour.move(Direction::Right);
    detour.move(Direction::Right);
    detour.move(Direction::Down);
    CHECK(detour.won());
    CHECK_EQ(detour.totalCost(), 5);
    CHECK_EQ(detour.efficiencyPoints(), 600);
    CHECK_EQ(detour.score(), 600);
}

TEST(game_randomCoinsAvoidStartAndGoal) {
    MazeOptions options;
    options.rows = 10;
    options.cols = 10;
    options.seed = 77;
    Maze maze = Maze::generate(options);
    Game game(maze, 12, 5);
    CHECK_EQ(game.coinsRemaining(), 12);
    CHECK(!game.coins().contains(maze.start()));
    CHECK(!game.coins().contains(maze.goal()));
    bool valuesOk = true;
    game.coins().forEach([&valuesOk](int, int value) {
        if (value != 25 && value != 50 && value != 100) valuesOk = false;
    });
    CHECK(valuesOk);

    // Edge case: more coins requested than there are free cells.
    Maze tiny(1, 3);
    tiny.carvePassage(0, 1);
    tiny.carvePassage(1, 2);
    Game crowded(tiny, 10, 5);
    CHECK_EQ(crowded.coinsRemaining(), 1);  // only the middle cell is free
}

TEST(game_unreachableGoalIsRejected) {
    Maze maze(2, 2);  // no passages at all
    CHECK_THROWS(Game(maze, 0, 1), std::invalid_argument);
}

// ===========================================================================
// Leaderboard
// ===========================================================================

TEST(leaderboard_topKIsSortedWithAlphabeticalTies) {
    Leaderboard board;
    board.recordGame("dana", 700);
    board.recordGame("ben", 900);
    board.recordGame("cara", 900);
    board.recordGame("ali", 300);
    board.recordGame("eve", 1200);
    board.recordGame("fay", 650);
    DynamicArray<PlayerRecord> top = board.topK(3);
    CHECK_EQ(top.size(), 3u);
    CHECK_EQ(top[0].name, std::string("eve"));
    CHECK_EQ(top[1].name, std::string("ben"));   // 900, and "ben" < "cara"
    CHECK_EQ(top[2].name, std::string("cara"));
}

TEST(leaderboard_topKEdgeCases) {
    Leaderboard board;
    CHECK(board.topK(5).empty());  // nobody has played
    board.recordGame("solo", 10);
    CHECK(board.topK(0).empty());
    CHECK(board.topK(-3).empty());
    DynamicArray<PlayerRecord> all = board.topK(50);  // k larger than the number of players
    CHECK_EQ(all.size(), 1u);
    CHECK_EQ(all[0].name, std::string("solo"));
}

TEST(leaderboard_keepsEachPlayersBestScore) {
    Leaderboard board;
    board.recordGame("sam", 500);
    board.recordGame("  sam ", 900);  // same player after trimming spaces
    board.recordGame("sam", 700);
    const PlayerRecord* sam = board.find("sam");
    CHECK(sam != nullptr);
    CHECK_EQ(sam->bestScore, 900);
    CHECK_EQ(sam->gamesPlayed, 3);
    CHECK_EQ(board.playerCount(), 1u);
    CHECK(board.find("nobody") == nullptr);
}

TEST(leaderboard_sanitizesNames) {
    CHECK_EQ(Leaderboard::sanitizeName("  alex  "), std::string("alex"));
    CHECK_EQ(Leaderboard::sanitizeName("a\tb\nc"), std::string("abc"));  // no tabs/newlines in the file
    CHECK_EQ(Leaderboard::sanitizeName(""), std::string("anonymous"));
    CHECK_EQ(Leaderboard::sanitizeName("     "), std::string("anonymous"));
    CHECK_EQ(Leaderboard::sanitizeName("abcdefghijklmnopqrstuvwxyz"), std::string("abcdefghijklmnop"));
}

TEST(leaderboard_saveAndLoadRoundTrip) {
    const char* path = "test_leaderboard.tmp";
    Leaderboard original;
    original.recordGame("alex", 1180);
    original.recordGame("alex", 900);
    original.recordGame("jordan", 640);
    CHECK(original.save(path));

    Leaderboard loaded;
    loaded.recordGame("stale", 1);  // load() replaces whatever was there
    CHECK(loaded.load(path));
    CHECK_EQ(loaded.playerCount(), 2u);
    CHECK_EQ(loaded.find("alex")->bestScore, 1180);
    CHECK_EQ(loaded.find("alex")->gamesPlayed, 2);
    CHECK(loaded.find("stale") == nullptr);

    // A damaged line is skipped instead of crashing the program.
    {
        std::ofstream append(path, std::ios::app);
        append << "broken line without tabs\n" << "max\tnot-a-number\t2\n";
    }
    Leaderboard tolerant;
    CHECK(tolerant.load(path));
    CHECK_EQ(tolerant.playerCount(), 2u);
    std::remove(path);

    Leaderboard missing;
    CHECK(!missing.load("this_file_does_not_exist.txt"));
}
