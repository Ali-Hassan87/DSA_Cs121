// Leaderboard.h — Milestone 2: top 10 scores in a std::set.
#pragma once

#include <cstddef>
#include <string>

#include "Types.h"

namespace ld {

class Leaderboard {
public:
    static constexpr std::size_t kMax = 10;

    // Inserts the entry (with the next seq), then erases the lowest
    // entries until at most kMax remain.
    void add(const std::string& name, int score);

    const ScoreSet& entries() const { return scores_; }

    // Provided: one "score name" per line. load() calls add() for each line,
    // so it only works once add() does.
    void load(const std::string& path);
    void save(const std::string& path) const;

private:
    ScoreSet scores_;
    long nextSeq_ = 0;
};

}  // namespace ld
