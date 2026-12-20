// Game.h — the engine. Owns every container; the SFML front end and the
// tests only call the commands and read the state below.
#pragma once

#include <cstddef>
#include <string>
#include <vector>

#include "Grid.h"
#include "Scheduler.h"
#include "Types.h"

namespace ld {

enum class Phase { Build, Wave, Won, Lost };

enum class PlaceResult { Ok, WrongPhase, NotBuildable, TooExpensive, WouldBlockPath, NotImplemented };

class Game {
public:
    Game(Grid grid, std::vector<WaveQueue> waves);

    // ---- Commands (called by the front end or by tests) -------------------
    PlaceResult tryPlace(Cell cell, PostType type);  // build phase: put a post on the map
    bool trySell(Cell cell);                         // build phase: sell a post (70% refund)
    bool undo();                                     // build phase: undo the last place/sell
    bool startWave();                                // build phase -> wave phase
    void tick();                                     // one fixed time step

    // ---- Read-only state ---------------------------------------------------
    const Grid& grid() const { return grid_; }
    const Path& path() const { return path_; }
    const EnemyList& enemies() const { return enemies_; }
    const ShotList& shots() const { return shots_; }
    const std::vector<Tower>& towers() const { return towers_; }

    Phase phase() const { return phase_; }
    long now() const { return now_; }
    int budget() const { return budget_; }
    int shelves() const { return shelves_; }
    int pestsStopped() const { return pestsStopped_; }
    int currentWave() const { return waveIndex_; }   // waves started so far (0 before wave 1)
    int totalWaves() const { return static_cast<int>(waves_.size()); }
    int score() const;
    bool hasPost(Cell cell) const;                    // looks in the occupied CellSet
    const std::string& message() const { return message_; }  // last feedback line for the HUD

    // Ticks this pest needs per cell right now (doubled while glued).
    int ticksPerCell(const Enemy& e) const;

private:
    // ---- tick() steps, in this order (see the project brief) ---------------
    void handleDueEvents();   // pop scheduler events with tick <= now (spawn, tower ready, slow ends)
    void moveEnemies();
    void towersFire();
    void moveShots();
    void removeStoppedPests();
    void checkWaveEnd();

    void spawnPest();         // takes the next pest off currentWave_ and puts it on enemies_
    void removeTower(Cell cell);  // takes a post off the map: tower list, occupied_ and tile

    bool recomputePath();     // runs findPath; returns false if the door is unreachable
    Enemy* findEnemy(int id); // nullptr if that pest is gone (for shots and events)
    Tower* findTower(int id); // nullptr if that post is gone (for events)

    Grid grid_;
    Path path_;
    std::vector<WaveQueue> waves_;   // one queue per wave, from data/waves.txt
    WaveQueue currentWave_;          // the wave being spawned right now
    EnemyList enemies_;
    ShotList shots_;
    std::vector<Tower> towers_;
    UndoStack undo_;
    CellSet occupied_;               // cells that have a post (fast lookup for hasPost)
    Scheduler scheduler_;            // timed events: next spawn, tower ready, slow ends

    Phase phase_ = Phase::Build;
    long now_ = 0;
    int budget_ = rules::kStartBudget;
    int shelves_ = rules::kStartShelves;
    int pestsStopped_ = 0;
    int waveIndex_ = 0;
    int nextId_ = 1;
    std::string message_;
};

}  // namespace ld
