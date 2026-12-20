// Leaderboard.cpp — Milestone 2.
#include "Leaderboard.h"

#include <fstream>
#include <iterator>
#include <sstream>

namespace ld {

void Leaderboard::add(const std::string& name, int score) {
    // 1. insert the new entry. The set keeps itself sorted (highest score
    //    first) using ByScoreDesc.   -> O(log n)
    scores_.insert(ScoreEntry{name, score, nextSeq_++});

    // 2. keep only the best kMax entries. The lowest score is the LAST element
    //    of the set, so we erase that one until the size is ok.
    //    std::prev(end()) is O(1) and erase is O(log n) (the tree may need
    //    re-balancing). We erase at most one entry per add, so add() is O(log n).
    while (scores_.size() > kMax) {
        scores_.erase(std::prev(scores_.end()));
    }
}

void Leaderboard::load(const std::string& path) {
    std::ifstream in(path);
    std::string line;
    while (std::getline(in, line)) {
        std::istringstream fields(line);
        int score = 0;
        std::string name;
        if (fields >> score && std::getline(fields >> std::ws, name)) add(name, score);
    }
}

void Leaderboard::save(const std::string& path) const {
    std::ofstream out(path);
    for (const ScoreEntry& e : scores_) out << e.score << ' ' << e.name << '\n';  // already sorted
}

}  // namespace ld
