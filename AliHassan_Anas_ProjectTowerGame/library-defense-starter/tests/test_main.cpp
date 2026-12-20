// test_main.cpp — headless engine tests. No SFML, no window.
//
// Tests are grouped by milestone. CMake passes LD_TEST_MILESTONE (default 1):
//     cmake -S . -B build -DLD_TEST_MILESTONE=2
// Milestone 1 tests fail until you implement the M1 TODOs: that is expected.
// The project brief lists more required tests: add them here.
#include <cmath>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <string>
#include <vector>

#include "Game.h"
#include "Grid.h"
#include "Leaderboard.h"
#include "MyList.h"
#include "MyStack.h"
#include "Pathfinder.h"
#include "Scheduler.h"
#include "Waves.h"

#ifndef LD_TEST_MILESTONE
#define LD_TEST_MILESTONE 1
#endif

using namespace ld;

// ---- A tiny test framework -------------------------------------------------
namespace {
int g_failed = 0;
int g_passed = 0;
bool g_current_ok = true;

#define CHECK(cond)                                                                      \
    do {                                                                                 \
        if (!(cond)) {                                                                   \
            std::cerr << "    " << __FILE__ << ":" << __LINE__ << "  CHECK(" #cond ")\n"; \
            g_current_ok = false;                                                        \
            return;                                                                      \
        }                                                                                \
    } while (0)

void run(const char* name, void (*fn)()) {
    g_current_ok = true;
    try {
        fn();
    } catch (const std::exception& ex) {
        std::cerr << "    threw: " << ex.what() << '\n';
        g_current_ok = false;
    }
    std::cout << (g_current_ok ? "[pass] " : "[FAIL] ") << name << '\n';
    (g_current_ok ? g_passed : g_failed)++;
}

bool adjacent(Cell a, Cell b) { return std::abs(a.r - b.r) + std::abs(a.c - b.c) == 1; }

// 5 x 3: the path runs along the top, down column 3 or 4, back along the bottom.
const std::vector<std::string> kSmallMap = {
    "S....",
    "###..",
    "G....",
};

// An open map with plenty of room, so posts never block the path.
const std::vector<std::string> kOpenMap = {
    "S......",
    ".......",
    "......G",
};

// Two rows: the pests walk along the top, posts go on the bottom row.
const std::vector<std::string> kCorridorMap = {
    "S....G",
    "......",
};

#if LD_TEST_MILESTONE >= 2
// Runs the game until the wave ends (or until maxTicks).
void runWave(Game& game, int maxTicks = 5000) {
    for (int t = 0; t < maxTicks && game.phase() == Phase::Wave; ++t) game.tick();
}

std::vector<WaveQueue> oneWave(PestType type, int count) {
    std::vector<WaveQueue> waves(1);
    for (int i = 0; i < count; ++i) waves[0].push(SpawnOrder{type});
    return waves;
}
#endif
}  // namespace

// ---- Provided: passes from day one -------------------------------------------
void grid_loads_campus() {
    std::string path = "data/qau_campus.txt";
    for (const char* prefix : {"", "../", "../../"}) {
        if (std::ifstream(std::string(prefix) + path)) { path = std::string(prefix) + path; break; }
    }
    Grid g = Grid::loadFromFile(path);
    CHECK(g.width() == 40);
    CHECK(g.height() == 16);
    CHECK(g.at(g.spawn()) == Tile::Spawn);
    CHECK(g.at(g.door()) == Tile::Door);
    CHECK(g.buildingName('P') == "Department of Physics");
}

// ---- Milestone 1 ------------------------------------------------------------
void path_on_small_map() {
    Grid g = Grid::fromRows({
        "S.#.",
        "..#.",
        "....",
        "#..G",
    });
    auto p = findPath(g, g.spawn(), g.door());
    CHECK(p.has_value());
    CHECK(p->size() == 7);                // 6 moves: shortest possible here
    CHECK(p->front() == g.spawn());
    CHECK(p->back() == g.door());
    for (std::size_t i = 1; i < p->size(); ++i) CHECK(adjacent((*p)[i - 1], (*p)[i]));
}

void no_path_when_door_walled_off() {
    Grid g = Grid::fromRows({
        "S#.",
        "##.",
        "..G",
    });
    CHECK(!findPath(g, g.spawn(), g.door()).has_value());
}

void placement_that_blocks_is_rejected() {
    Game game(Grid::fromRows(kSmallMap), {});
    CHECK(game.tryPlace({1, 4}, PostType::Spray) == PlaceResult::Ok);   // column 3 still open
    int budget = game.budget();
    Path before = game.path();
    CHECK(game.tryPlace({1, 3}, PostType::Spray) == PlaceResult::WouldBlockPath);
    CHECK(game.budget() == budget);
    CHECK(game.grid().at({1, 3}) == Tile::Open);
    CHECK(game.path() == before);
}

void place_then_undo_restores_everything() {
    Game game(Grid::fromRows(kSmallMap), {});
    Path before = game.path();
    CHECK(game.tryPlace({0, 2}, PostType::Fogger) == PlaceResult::WouldBlockPath);
    CHECK(game.tryPlace({1, 4}, PostType::Fogger) == PlaceResult::Ok);
    CHECK(game.budget() == rules::kStartBudget - stats(PostType::Fogger).cost);
    CHECK(game.undo());
    CHECK(game.budget() == rules::kStartBudget);
    CHECK(game.grid().at({1, 4}) == Tile::Open);
    CHECK(game.towers().empty());
    CHECK(game.path() == before);
    CHECK(!game.undo());                  // nothing left to undo
}

void sell_then_undo_restores_the_post() {
    Game game(Grid::fromRows(kSmallMap), {});
    CHECK(game.tryPlace({1, 4}, PostType::Glue) == PlaceResult::Ok);
    int afterPlace = game.budget();
    CHECK(game.trySell({1, 4}));
    CHECK(game.budget() == afterPlace + stats(PostType::Glue).cost * rules::kSellRefundPct / 100);
    CHECK(game.grid().at({1, 4}) == Tile::Open);
    CHECK(game.undo());
    CHECK(game.budget() == afterPlace);
    CHECK(game.grid().at({1, 4}) == Tile::Post);
    CHECK(game.towers().size() == 1);
}

void waves_load_in_file_order() {
    const char* tmp = "ld_test_waves.tmp";
    {
        std::ofstream out(tmp);
        out << "# comment\n1: T C R\n2: C\n";
    }
    std::vector<WaveQueue> waves = loadWaves(tmp);
    std::remove(tmp);
    CHECK(waves.size() == 2);
    CHECK(waves[0].size() == 3);
    CHECK(waves[0].front().type == PestType::Termite);
    waves[0].pop();
    CHECK(waves[0].front().type == PestType::Cockroach);
    CHECK(waves[1].size() == 1);
}


// Extra M1 tests (written by us)
void placement_rules_are_checked_in_order() {
    Game game(Grid::fromRows(kOpenMap), {});
    CHECK(game.tryPlace(game.grid().spawn(), PostType::Spray) == PlaceResult::NotBuildable);  // spawn tile
    CHECK(game.tryPlace(game.grid().door(), PostType::Spray) == PlaceResult::NotBuildable);   // door tile
    CHECK(game.tryPlace({1, 1}, PostType::Fogger) == PlaceResult::Ok);
    CHECK(game.tryPlace({1, 1}, PostType::Spray) == PlaceResult::NotBuildable);               // already a post
    CHECK(game.tryPlace({1, 2}, PostType::Fogger) == PlaceResult::Ok);
    // 2000 - 800 - 800 = 400 left, a Spray post costs 500
    int budget = game.budget();
    CHECK(game.tryPlace({1, 3}, PostType::Spray) == PlaceResult::TooExpensive);
    CHECK(game.budget() == budget);
    CHECK(game.towers().size() == 2);
}

void undo_goes_back_in_reverse_order() {
    Game game(Grid::fromRows(kOpenMap), {});
    CHECK(game.tryPlace({1, 1}, PostType::Spray) == PlaceResult::Ok);
    CHECK(game.tryPlace({1, 2}, PostType::Glue) == PlaceResult::Ok);
    CHECK(game.undo());                                         // removes the Glue trap (last one)
    CHECK(game.grid().at({1, 2}) == Tile::Open);
    CHECK(game.grid().at({1, 1}) == Tile::Post);                // the Spray post is still there
    CHECK(game.budget() == rules::kStartBudget - stats(PostType::Spray).cost);
    CHECK(game.undo());
    CHECK(game.towers().empty());
    CHECK(game.budget() == rules::kStartBudget);
}

void selling_an_empty_cell_does_nothing() {
    Game game(Grid::fromRows(kOpenMap), {});
    CHECK(!game.trySell({1, 1}));
    CHECK(game.budget() == rules::kStartBudget);
    CHECK(!game.undo());                                        // a failed sell is not an action
}

void sell_opens_the_cell_again() {
    Game game(Grid::fromRows(kOpenMap), {});
    CHECK(game.tryPlace({1, 1}, PostType::Spray) == PlaceResult::Ok);
    CHECK(game.trySell({1, 1}));
    CHECK(game.grid().at({1, 1}) == Tile::Open);
    CHECK(game.tryPlace({1, 1}, PostType::Fogger) == PlaceResult::Ok);   // we can build there again
}

#if LD_TEST_MILESTONE >= 2
// ---- Milestone 2 ------------------------------------------------------------
void cell_ordering_is_a_strict_weak_ordering() {
    CellSet cells{{1, 2}, {0, 5}, {1, 0}, {0, 5}};
    CHECK(cells.size() == 3);             // the duplicate {0,5} is ignored
    CHECK(cells.begin()->r == 0);         // row first
    CHECK(cells.count({1, 0}) == 1);
    CHECK(cells.count({2, 1}) == 0);
}

void leaderboard_keeps_top_ten_and_ties() {
    Leaderboard board;
    for (int i = 1; i <= 12; ++i) board.add("p" + std::to_string(i), i * 100);
    board.add("tie", 1200);               // same score as p12
    CHECK(board.entries().size() == Leaderboard::kMax);
    CHECK(board.entries().begin()->score == 1200);
    CHECK(std::next(board.entries().begin())->score == 1200);  // both kept
    CHECK(std::prev(board.entries().end())->score == 400);
}

void scripted_game_is_deterministic() {
    auto play = [] {
        std::vector<WaveQueue> waves(1);
        for (int i = 0; i < 5; ++i) waves[0].push(SpawnOrder{PestType::Termite});
        Game game(Grid::fromRows(kSmallMap), std::move(waves));
        game.tryPlace({1, 4}, PostType::Spray);
        game.startWave();
        for (int t = 0; t < 2000 && game.phase() == Phase::Wave; ++t) game.tick();
        return std::make_pair(game.phase(), game.score());
    };
    auto first = play();
    auto second = play();
    CHECK(first.first != Phase::Wave);    // the wave finished
    CHECK(first == second);
}

// Extra M2 tests (written by us)
void has_post_follows_place_and_sell() {
    Game game(Grid::fromRows(kOpenMap), {});
    CHECK(!game.hasPost({1, 1}));
    game.tryPlace({1, 1}, PostType::Spray);
    CHECK(game.hasPost({1, 1}));
    game.trySell({1, 1});
    CHECK(!game.hasPost({1, 1}));
}

void build_commands_are_refused_during_a_wave() {
    Game game(Grid::fromRows(kOpenMap), oneWave(PestType::Termite, 1));
    CHECK(game.startWave());
    CHECK(game.phase() == Phase::Wave);
    CHECK(game.tryPlace({1, 1}, PostType::Spray) == PlaceResult::WrongPhase);
    CHECK(!game.trySell({1, 1}));
    CHECK(!game.undo());
    CHECK(!game.startWave());                                   // a wave is already running
}

void undo_is_cleared_when_a_wave_starts() {
    Game game(Grid::fromRows(kCorridorMap), oneWave(PestType::Termite, 1));
    CHECK(game.tryPlace({1, 2}, PostType::Spray) == PlaceResult::Ok);
    CHECK(game.startWave());
    runWave(game);
    CHECK(game.phase() != Phase::Wave);
    CHECK(!game.undo());                                        // nothing to undo across waves
}

void pests_that_reach_the_door_ruin_shelves_and_we_lose() {
    // 20 termites, each ruins 1 shelf, and there are no posts at all.
    // The last pest takes the shelves to 0 and empties the wave in the same tick:
    // the result must be Lost, not Won.
    Game game(Grid::fromRows(kOpenMap), oneWave(PestType::Termite, 20));
    CHECK(game.startWave());
    runWave(game);
    CHECK(game.phase() == Phase::Lost);
    CHECK(game.shelves() == 0);
    CHECK(game.pestsStopped() == 0);
}

void a_good_defence_wins_and_earns_money() {
    Game game(Grid::fromRows(kCorridorMap), oneWave(PestType::Termite, 3));
    CHECK(game.tryPlace({1, 1}, PostType::Spray) == PlaceResult::Ok);
    CHECK(game.tryPlace({1, 3}, PostType::Spray) == PlaceResult::Ok);
    int budgetBeforeWave = game.budget();
    CHECK(game.startWave());
    runWave(game);
    CHECK(game.phase() == Phase::Won);                          // only one wave in this game
    CHECK(game.pestsStopped() == 3);
    CHECK(game.shelves() == rules::kStartShelves);
    CHECK(game.budget() == budgetBeforeWave + 3 * stats(PestType::Termite).reward);
    CHECK(game.enemies().empty());
}

void wave_end_goes_back_to_build_phase() {
    std::vector<WaveQueue> waves = oneWave(PestType::Termite, 1);
    waves.push_back(WaveQueue{});
    waves[1].push(SpawnOrder{PestType::Termite});
    Game game(Grid::fromRows(kCorridorMap), std::move(waves));
    game.tryPlace({1, 2}, PostType::Spray);
    CHECK(game.startWave());
    runWave(game);
    CHECK(game.phase() == Phase::Build);
    CHECK(game.currentWave() == 1);
    CHECK(game.shots().empty() == true);
    CHECK(game.startWave());                                    // wave 2 can start
    CHECK(game.currentWave() == 2);
}

void armor_reduces_damage_but_never_below_one() {
    // A Bandicoot rat has armor 3. A Glue trap hit does 2 damage, so max(1, 2 - 3) = 1.
    Game game(Grid::fromRows(kCorridorMap), oneWave(PestType::Rat, 1));
    game.tryPlace({1, 2}, PostType::Glue);
    CHECK(game.startWave());
    int hp = stats(PestType::Rat).hp;
    bool sawDamage = false;
    for (int t = 0; t < 2000 && game.phase() == Phase::Wave; ++t) {
        game.tick();
        for (const Enemy& e : game.enemies()) {
            if (e.hp < hp) {
                CHECK(hp - e.hp == 1);                          // exactly 1 per hit
                hp = e.hp;
                sawDamage = true;
            }
        }
    }
    CHECK(sawDamage);
}
#endif

#if LD_TEST_MILESTONE >= 3
// ---- Milestone 3 ------------------------------------------------------------
void scheduler_pops_earliest_first_and_breaks_ties_by_order() {
    Scheduler s;
    s.schedule(30, EventType::TowerReady, 1);
    s.schedule(10, EventType::SpawnNext, 2);
    s.schedule(10, EventType::SpawnNext, 3);
    s.schedule(20, EventType::SlowExpires, 4);
    CHECK(!s.hasDue(9));
    CHECK(s.hasDue(10));
    CHECK(s.popNext().subjectId == 2);
    CHECK(s.popNext().subjectId == 3);    // same tick: inserted first, popped first
    CHECK(s.popNext().subjectId == 4);
    CHECK(s.popNext().subjectId == 1);
    CHECK(s.empty());
}

// Extra M3 tests (written by us)
void scheduler_has_nothing_due_when_empty() {
    Scheduler s;
    CHECK(s.empty());
    CHECK(!s.hasDue(1000));
    s.schedule(5, EventType::SpawnNext, 1);
    CHECK(s.size() == 1);
    s.clear();
    CHECK(s.empty());
}

void glue_trap_slows_a_pest() {
    Game game(Grid::fromRows(kCorridorMap), oneWave(PestType::Termite, 1));
    game.tryPlace({1, 2}, PostType::Glue);
    CHECK(game.startWave());
    bool sawSlow = false;
    for (int t = 0; t < 2000 && game.phase() == Phase::Wave; ++t) {
        game.tick();
        for (const Enemy& e : game.enemies()) {
            if (e.slowedUntil > game.now()) {
                sawSlow = true;
                CHECK(game.ticksPerCell(e) == 2 * stats(e.type).ticksPerCell);   // half speed
            }
        }
    }
    CHECK(sawSlow);
}

void sold_post_leaves_a_stale_event_that_is_skipped() {
    // The Spray post fires once, so a TowerReady event is waiting in the scheduler.
    // After the wave we sell the post. In the next wave the old event must be
    // skipped (lazy deletion) and must not crash anything.
    std::vector<WaveQueue> waves = oneWave(PestType::Termite, 1);
    waves.push_back(WaveQueue{});
    waves[1].push(SpawnOrder{PestType::Termite});
    Game game(Grid::fromRows(kCorridorMap), std::move(waves));
    game.tryPlace({1, 2}, PostType::Spray);
    game.startWave();
    runWave(game);
    CHECK(game.phase() == Phase::Build);
    CHECK(game.trySell({1, 2}));
    game.tryPlace({1, 3}, PostType::Spray);                     // a different post, new id
    CHECK(game.startWave());
    runWave(game);
    CHECK(game.phase() == Phase::Won);
}

void own_list_works_like_std_list() {
    lab::List<int> list;
    CHECK(list.empty());
    for (int i = 1; i <= 5; ++i) list.push_back(i);             // 1 2 3 4 5
    list.push_front(0);                                         // 0 1 2 3 4 5
    CHECK(list.size() == 6);
    CHECK(list.front() == 0 && list.back() == 5);

    // erase the even numbers while walking, like Game::moveEnemies does
    for (auto it = list.begin(); it != list.end();) {
        if (*it % 2 == 0) it = list.erase(it);
        else ++it;
    }
    CHECK(list.size() == 3);                                    // 1 3 5
    std::vector<int> seen;
    for (int v : list) seen.push_back(v);
    CHECK((seen == std::vector<int>{1, 3, 5}));

    lab::List<int> copy = list;                                 // copy constructor
    copy.push_back(7);
    CHECK(list.size() == 3 && copy.size() == 4);

    lab::List<int> moved = std::move(copy);                     // move constructor
    CHECK(moved.size() == 4 && copy.empty());

    list = moved;                                               // assignment
    CHECK(list.size() == 4 && list.back() == 7);
    list.clear();
    CHECK(list.empty());
}

void own_stack_is_last_in_first_out() {
    lab::Stack<int> st;
    CHECK(st.empty());
    st.push(1);
    st.push(2);
    st.push(3);
    CHECK(st.size() == 3 && st.top() == 3);

    lab::Stack<int> copy = st;                                  // the copy keeps the same order
    st.pop();
    CHECK(st.top() == 2);
    CHECK(copy.top() == 3 && copy.size() == 3);                 // and is independent

    copy = lab::Stack<int>();                                   // assign an empty stack
    CHECK(copy.empty());
    st.pop();
    st.pop();
    CHECK(st.empty());
}
#endif

int main() {
    std::cout << "Engine tests up to milestone " << LD_TEST_MILESTONE << "\n";
    run("grid loads the QAU campus map", grid_loads_campus);

    run("M1 BFS finds a shortest path", path_on_small_map);
    run("M1 no path when the door is walled off", no_path_when_door_walled_off);
    run("M1 a placement that blocks every path is rejected", placement_that_blocks_is_rejected);
    run("M1 place then undo restores budget, tile and path", place_then_undo_restores_everything);
    run("M1 sell then undo restores the post", sell_then_undo_restores_the_post);
    run("M1 waves load into queues in file order", waves_load_in_file_order);
    run("M1 placement rules: spawn, door, taken cell, budget", placement_rules_are_checked_in_order);
    run("M1 undo goes back in reverse order", undo_goes_back_in_reverse_order);
    run("M1 selling an empty cell does nothing", selling_an_empty_cell_does_nothing);
    run("M1 a sold cell can be built on again", sell_opens_the_cell_again);
#if LD_TEST_MILESTONE >= 2
    run("M2 Cell has a strict weak ordering", cell_ordering_is_a_strict_weak_ordering);
    run("M2 leaderboard keeps the top 10, ties included", leaderboard_keeps_top_ten_and_ties);
    run("M2 a scripted game ends with the same score twice", scripted_game_is_deterministic);
    run("M2 hasPost follows place and sell", has_post_follows_place_and_sell);
    run("M2 build commands are refused during a wave", build_commands_are_refused_during_a_wave);
    run("M2 undo is cleared when a wave starts", undo_is_cleared_when_a_wave_starts);
    run("M2 pests at the door ruin shelves: game is Lost", pests_that_reach_the_door_ruin_shelves_and_we_lose);
    run("M2 a good defence wins and earns rewards", a_good_defence_wins_and_earns_money);
    run("M2 wave end goes back to the build phase", wave_end_goes_back_to_build_phase);
    run("M2 armor reduces damage but never below 1", armor_reduces_damage_but_never_below_one);
#endif
#if LD_TEST_MILESTONE >= 3
    run("M3 scheduler pops earliest first, ties in order", scheduler_pops_earliest_first_and_breaks_ties_by_order);
    run("M3 scheduler is empty / clear works", scheduler_has_nothing_due_when_empty);
    run("M3 glue trap slows a pest to half speed", glue_trap_slows_a_pest);
    run("M3 stale events of sold posts are skipped", sold_post_leaves_a_stale_event_that_is_skipped);
    run("M3 own List works like std::list", own_list_works_like_std_list);
    run("M3 own Stack is last-in-first-out", own_stack_is_last_in_first_out);
#endif

    std::cout << g_passed << " passed, " << g_failed << " failed\n";
    return g_failed == 0 ? 0 : 1;
}
