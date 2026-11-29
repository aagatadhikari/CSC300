/**
 * @file Leaderboard.h
 * @brief Best score per player, saved to a text file between runs.
 *
 * DATA STRUCTURES IN PLAY
 *   HashMap<string, PlayerRecord>  name -> record. Recording a game looks the
 *       player up by name in O(1) on average, instead of scanning a list
 *       of every player (O(n)).
 *   MinHeap                        top-k. To find the k best of n players we
 *       keep a min-heap of at most k records: push each record, and whenever
 *       the heap holds k + 1, pop the smallest. What survives is the top k.
 *       O(n log k), versus O(n log n) to sort everyone.
 *   Stack                          the heap pops the k winners worst-first;
 *       pushing them on a stack and popping gives best-first.
 */
#ifndef LEADERBOARD_H
#define LEADERBOARD_H

#include <cstddef>
#include <string>

#include "ds/DynamicArray.h"
#include "ds/HashMap.h"

struct PlayerRecord {
    std::string name;
    int bestScore = 0;
    int gamesPlayed = 0;
};

class Leaderboard {
public:
    static constexpr std::size_t MAX_NAME_LENGTH = 16;

    /**
     * Cleans a typed name: removes tabs and control characters, trims spaces,
     * cuts it to 16 characters, and uses "anonymous" if nothing is left.
     */
    static std::string sanitizeName(const std::string& raw);

    /** Records one finished game. Keeps the player's best score. O(1) average. */
    void recordGame(const std::string& name, int score);

    /** The record for `name`, or nullptr if that player has never played. */
    const PlayerRecord* find(const std::string& name) const;

    /** The k best players, highest score first (ties: alphabetical). O(n log k). */
    DynamicArray<PlayerRecord> topK(int k) const;

    std::size_t playerCount() const { return players_.size(); }
    void clear() { players_.clear(); }

    /** Writes every record to `path`. Returns false if the file cannot be written. */
    bool save(const std::string& path) const;

    /** Replaces the contents with the records in `path`. Returns false if it cannot be read. */
    bool load(const std::string& path);

private:
    HashMap<std::string, PlayerRecord> players_;
};

#endif  // LEADERBOARD_H
