/**
 * @file Leaderboard.cpp
 * @brief Leaderboard storage, top-k selection and the save file format.
 *
 * File format (plain text, one player per line, fields separated by tabs):
 *   MAZE_RUNNER_LEADERBOARD 1
 *   alex<TAB>1180<TAB>3
 */
#include "game/Leaderboard.h"

#include <fstream>

#include "ds/MinHeap.h"
#include "ds/Stack.h"

namespace {

const char* const FILE_HEADER = "MAZE_RUNNER_LEADERBOARD 1";

/**
 * Orders records so that the WORST one is the smallest: lower score first,
 * and for equal scores the name that comes later alphabetically. A min-heap
 * of these keeps the worst of the current top-k on top, ready to be evicted.
 */
struct WorstFirst {
    PlayerRecord record;
    bool operator<(const WorstFirst& other) const {
        if (record.bestScore != other.record.bestScore) return record.bestScore < other.record.bestScore;
        return record.name > other.record.name;
    }
};

/** Parses a non-negative integer; returns false on anything else (no exceptions). */
bool parseCount(const std::string& text, int& out) {
    if (text.empty() || text.size() > 9) return false;
    int value = 0;
    for (char ch : text) {
        if (ch < '0' || ch > '9') return false;
        value = value * 10 + (ch - '0');
    }
    out = value;
    return true;
}

}  // namespace

std::string Leaderboard::sanitizeName(const std::string& raw) {
    std::string cleaned;
    for (char ch : raw) {
        unsigned char c = static_cast<unsigned char>(ch);
        if (c >= 32 && c != 127) cleaned += ch;  // drops tabs, newlines and other control characters
    }
    std::size_t first = cleaned.find_first_not_of(' ');
    if (first == std::string::npos) return "anonymous";
    std::size_t last = cleaned.find_last_not_of(' ');
    cleaned = cleaned.substr(first, last - first + 1);
    if (cleaned.size() > MAX_NAME_LENGTH) cleaned = cleaned.substr(0, MAX_NAME_LENGTH);
    return cleaned;
}

void Leaderboard::recordGame(const std::string& name, int score) {
    std::string key = sanitizeName(name);
    PlayerRecord* record = players_.find(key);
    if (record == nullptr) {
        PlayerRecord fresh;
        fresh.name = key;
        fresh.bestScore = score;
        fresh.gamesPlayed = 1;
        players_.put(key, fresh);
        return;
    }
    ++record->gamesPlayed;
    if (score > record->bestScore) record->bestScore = score;
}

const PlayerRecord* Leaderboard::find(const std::string& name) const {
    return players_.find(sanitizeName(name));
}

DynamicArray<PlayerRecord> Leaderboard::topK(int k) const {
    DynamicArray<PlayerRecord> ranked;
    if (k <= 0) return ranked;

    // Keep at most k records; the heap's top is the weakest of them.
    MinHeap<WorstFirst> best;
    players_.forEach([&best, k](const std::string&, const PlayerRecord& record) {
        best.push(WorstFirst{record});
        if (static_cast<int>(best.size()) > k) best.pop();  // evict the weakest
    });

    // The heap hands them out weakest first; a stack flips that to best first.
    Stack<PlayerRecord> flip;
    while (!best.empty()) flip.push(best.pop().record);
    while (!flip.empty()) ranked.push_back(flip.pop());
    return ranked;
}

bool Leaderboard::save(const std::string& path) const {
    std::ofstream out(path);
    if (!out) return false;
    out << FILE_HEADER << '\n';
    players_.forEach([&out](const std::string&, const PlayerRecord& record) {
        out << record.name << '\t' << record.bestScore << '\t' << record.gamesPlayed << '\n';
    });
    return static_cast<bool>(out);
}

bool Leaderboard::load(const std::string& path) {
    std::ifstream in(path);
    if (!in) return false;
    std::string line;
    if (!std::getline(in, line) || line != FILE_HEADER) return false;

    players_.clear();
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();  // file edited on Windows
        std::size_t tab1 = line.find('\t');
        std::size_t tab2 = tab1 == std::string::npos ? std::string::npos : line.find('\t', tab1 + 1);
        if (tab2 == std::string::npos) continue;  // malformed line: skip it

        PlayerRecord record;
        record.name = sanitizeName(line.substr(0, tab1));
        if (!parseCount(line.substr(tab1 + 1, tab2 - tab1 - 1), record.bestScore)) continue;
        if (!parseCount(line.substr(tab2 + 1), record.gamesPlayed)) continue;
        players_.put(record.name, record);
    }
    return true;
}
