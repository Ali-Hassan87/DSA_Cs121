// Types.h — shared types, game constants and the container aliases.
//
// Every container in the engine is declared ONCE here, through an alias.
// The performance experiments (E1–E4) and the Milestone 3 "bring your own
// container" task are then a one-line change in this file.
#pragma once

#include <cstddef>
#include <forward_list>
#include <list>
#include <queue>
#include <set>
#include <stack>
#include <string>
#include <vector>

#ifdef USE_OWN_CONTAINERS
#include "MyList.h"    // our own doubly linked list (Milestone 3)
#include "MyStack.h"   // our own stack (Milestone 3)
#endif

namespace ld {

// ---------------------------------------------------------------------------
// Grid coordinates
// ---------------------------------------------------------------------------
struct Cell {
    int r = 0;  // row
    int c = 0;  // column
};

inline bool operator==(Cell a, Cell b) { return a.r == b.r && a.c == b.c; }
inline bool operator!=(Cell a, Cell b) { return !(a == b); }

// std::set<Cell> needs a strict weak ordering, so Cell needs operator<.
// We compare the rows first. Only if the rows are the same we look at the columns.
//
// Why "a.r < b.r && a.c < b.c" is WRONG:
//   take a = {1, 5} and b = {2, 3}. Then a < b is false (5 < 3 is false) and
//   b < a is false too (2 < 1 is false), so the set would think a and b are
//   "equal" (duplicates). But a and b are different cells. Also "equal" would
//   not be transitive, so the set can lose cells or behave badly.
inline bool operator<(Cell a, Cell b) {
    if (a.r != b.r) return a.r < b.r;
    return a.c < b.c;
}

// ---------------------------------------------------------------------------
// Tiles, pests and posts
// ---------------------------------------------------------------------------
enum class Tile { Open, Water, Building, LibraryWall, Door, Spawn, Post };

enum class PestType { Termite, Cockroach, Rat };
enum class PostType { Spray, Fogger, Glue };

struct PestStats {
    const char* name;
    int hp;
    int ticksPerCell;   // moves one cell every N ticks
    int armor;          // subtracted from every hit (minimum damage 1)
    int reward;         // rupees added to the budget when stopped
    int shelvesRuined;  // shelves lost when it reaches the library door
};

struct PostStats {
    const char* name;
    int cost;           // rupees
    float range;        // in cells, measured centre to centre
    int damage;
    int cooldown;       // ticks between shots
    float splash;       // Fogger: radius around the target, in cells (0 = none)
    int slowTicks;      // Glue trap: how long the target moves at half speed
};

inline const PestStats& stats(PestType t) {
    static const PestStats table[] = {
        {"Termite",       30,  10, 0, 50,  1},
        {"Cockroach",     18,   5, 0, 70,  1},
        {"Bandicoot rat", 150, 20, 3, 200, 5},
    };
    return table[static_cast<int>(t)];
}

inline const PostStats& stats(PostType t) {
    static const PostStats table[] = {
        {"Spray post", 500, 3.0f, 8,  8,  0.0f, 0},
        {"Fogger",     800, 2.5f, 20, 25, 1.0f, 0},
        {"Glue trap",  600, 2.0f, 2,  15, 0.0f, 30},
    };
    return table[static_cast<int>(t)];
}

namespace rules {
constexpr int kTicksPerSecond   = 10;
constexpr int kStartBudget      = 2000;  // rupees
constexpr int kStartShelves     = 20;
constexpr int kSpawnInterval    = 10;    // ticks between two pests leaving the stream
constexpr int kSellRefundPct    = 70;
constexpr float kShotSpeed      = 0.5f;  // cells per tick
}  // namespace rules

// ---------------------------------------------------------------------------
// Game objects
// ---------------------------------------------------------------------------
struct Enemy {                 // a pest
    int id = 0;
    PestType type{};
    int hp = 0;
    std::size_t pathIndex = 0; // index into Game::path() of the cell it stands on
    int stepTicks = 0;         // ticks spent walking toward path[pathIndex + 1]
    long slowedUntil = -1;     // tick at which a glue slow wears off
};

struct Tower {                 // a pest-control post
    int id = 0;
    PostType type{};
    Cell cell;
    bool ready = true;         // false while the post is cooling down; a TowerReady event sets it back to true
};

struct Projectile {            // a shot in flight (positions in cell units)
    float r = 0.0f;
    float c = 0.0f;
    int targetId = 0;
    PostType from{};
    bool done = false;         // hit or fizzled: remove it this tick
};

struct SpawnOrder {
    PestType type{};
};

struct BuildAction {
    enum class Kind { Place, Sell };
    Kind kind{};
    Cell cell;
    PostType type{};
    int budgetDelta = 0;       // change applied to the budget by this action
};

enum class EventType { SpawnNext, TowerReady, SlowExpires };

struct Event {
    long tick = 0;             // when it fires
    long seq = 0;              // insertion order, used to break ties deterministically
    EventType type{};
    int subjectId = 0;         // tower id or pest id (may no longer exist: lazy deletion)
};

// std::priority_queue is a MAX-heap: the element that is "biggest" according to
// the comparator sits on top. We want the EARLIEST event on top, so we say that
// event a is "less important" than b when a happens LATER than b.
// If both happen at the same tick, the one with the bigger seq (added later) is
// less important, so the one added first comes out first.
struct LaterFirst {
    bool operator()(const Event& a, const Event& b) const {
        if (a.tick != b.tick) return a.tick > b.tick;
        return a.seq > b.seq;
    }
};

struct ScoreEntry {
    std::string name;
    int score = 0;
    long seq = 0;              // order added; keeps equal scores as separate entries
};

// Orders the leaderboard: highest score first. When two scores are equal we
// use seq (the player who was added first comes first). Without this tie-break
// the set would think the two entries are the same and throw one away.
struct ByScoreDesc {
    bool operator()(const ScoreEntry& a, const ScoreEntry& b) const {
        if (a.score != b.score) return a.score > b.score;
        return a.seq < b.seq;
    }
};

// ---------------------------------------------------------------------------
// Container aliases: the ONLY place the engine names a container type.
// ---------------------------------------------------------------------------
#ifndef USE_OWN_CONTAINERS
using Path       = std::vector<Cell>;
using EnemyList  = std::list<Enemy>;
using ShotList   = std::forward_list<Projectile>;
using WaveQueue  = std::queue<SpawnOrder>;
using UndoStack  = std::stack<BuildAction>;
using CellSet    = std::set<Cell>;
using EventQueue = std::priority_queue<Event, std::vector<Event>, LaterFirst>;
using ScoreSet   = std::set<ScoreEntry, ByScoreDesc>;
#else
// Milestone 3: two of our own containers are used instead of the STL ones.
//   lab::List  (MyList.h)   - doubly linked list, replaces std::list
//   lab::Stack (MyStack.h)  - linked stack, replaces std::stack
// Their functions have the same names as the STL ones (push_back, erase,
// begin, end, push, pop, top ...), so nothing outside this file had to change.
// Turn this on with:  cmake -S . -B build -DUSE_OWN_CONTAINERS=ON
using Path       = std::vector<Cell>;
using EnemyList  = lab::List<Enemy>;
using ShotList   = std::forward_list<Projectile>;
using WaveQueue  = std::queue<SpawnOrder>;
using UndoStack  = lab::Stack<BuildAction>;
using CellSet    = std::set<Cell>;
using EventQueue = std::priority_queue<Event, std::vector<Event>, LaterFirst>;
using ScoreSet   = std::set<ScoreEntry, ByScoreDesc>;
#endif

}  // namespace ld
