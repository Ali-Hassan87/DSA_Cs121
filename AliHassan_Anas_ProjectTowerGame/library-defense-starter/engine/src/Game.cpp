// Game.cpp — the engine. The section comments say which milestone each part belongs to.
#include "Game.h"

#include <algorithm>
#include <cmath>
#include <utility>

#include "Pathfinder.h"

namespace ld {

Game::Game(Grid grid, std::vector<WaveQueue> waves)
    : grid_(std::move(grid)), waves_(std::move(waves)) {
    if (recomputePath()) {
        message_ = "Build phase: place posts, then press Space to start wave 1";
    } else {
        message_ = "No path from Jinnah Stream to the library door (TODO M1: findPath)";
    }
}

// ===========================================================================
// Provided helpers
// ===========================================================================

int Game::score() const {
    return pestsStopped_ * 10 + shelves_ * 50 + budget_ / 10;
}

int Game::ticksPerCell(const Enemy& e) const {
    int base = stats(e.type).ticksPerCell;
    return e.slowedUntil > now_ ? base * 2 : base;
}

bool Game::recomputePath() {
    std::optional<Path> p = findPath(grid_, grid_.spawn(), grid_.door());
    if (!p) return false;   // keep the old path
    path_ = std::move(*p);
    return true;
}

Enemy* Game::findEnemy(int id) {
    for (Enemy& e : enemies_) {
        if (e.id == id) return &e;
    }
    return nullptr;
}

Tower* Game::findTower(int id) {
    for (Tower& t : towers_) {
        if (t.id == id) return &t;
    }
    return nullptr;
}

// ---------------------------------------------------------------------------
// Small helpers used only inside this file
// ---------------------------------------------------------------------------
namespace {

// Distance between two cells, centre to centre (in cells).
float distanceBetween(Cell a, Cell b) {
    float dr = static_cast<float>(a.r - b.r);
    float dc = static_cast<float>(a.c - b.c);
    return std::sqrt(dr * dr + dc * dc);
}

// A hit takes away `damage - armor` hp, but never less than 1.
void damagePest(Enemy& pest, int damage) {
    pest.hp -= std::max(1, damage - stats(pest.type).armor);
}

}  // namespace

bool Game::hasPost(Cell cell) const {
    // occupied_ is a set (balanced tree), so this is O(log n).
    // The old way, looping over every tower, was O(n).
    return occupied_.count(cell) > 0;
}

void Game::removeTower(Cell cell) {
    // Used by trySell and by undo. Keeps the three places in sync:
    // the towers_ vector, the occupied_ set and the tile on the map.
    for (auto it = towers_.begin(); it != towers_.end(); ++it) {
        if (it->cell == cell) {
            towers_.erase(it);
            break;
        }
    }
    occupied_.erase(cell);
    grid_.set(cell, Tile::Open);
}

// ===========================================================================
// Milestone 1: build phase
// ===========================================================================

PlaceResult Game::tryPlace(Cell cell, PostType type) {
    // 1. posts can only be built between waves
    if (phase_ != Phase::Build) {
        message_ = "You can only build between waves";
        return PlaceResult::WrongPhase;
    }

    // 2. the tile must be free ground (Open). Water, buildings, the spawn,
    //    the door and cells that already have a post are not buildable.
    if (!grid_.buildable(cell)) {
        message_ = "You can't build there";
        return PlaceResult::NotBuildable;
    }

    // 3. enough money?
    const PostStats& post = stats(type);
    if (budget_ < post.cost) {
        message_ = std::string("Not enough budget for a ") + post.name + " (Rs " + std::to_string(post.cost) + ")";
        return PlaceResult::TooExpensive;
    }

    // 4. Try the post on the map and look for a path again.
    //    The pests must always have some way to reach the door, so if the post
    //    closes the last route, we put the tile back like it was.
    grid_.set(cell, Tile::Post);
    if (!recomputePath()) {
        grid_.set(cell, Tile::Open);
        message_ = "That would block the pests' whole path";
        return PlaceResult::WouldBlockPath;
    }

    // 5. everything is fine, so now we really build it
    Tower tower;
    tower.id = nextId_++;
    tower.type = type;
    tower.cell = cell;
    towers_.push_back(tower);
    occupied_.insert(cell);

    budget_ -= post.cost;

    BuildAction action;
    action.kind = BuildAction::Kind::Place;
    action.cell = cell;
    action.type = type;
    action.budgetDelta = -post.cost;
    undo_.push(action);

    message_ = std::string("Placed a ") + post.name;
    return PlaceResult::Ok;
}

bool Game::trySell(Cell cell) {
    if (phase_ != Phase::Build) {
        message_ = "You can only sell between waves";
        return false;
    }
    if (!hasPost(cell)) {
        message_ = "There is no post on that cell";
        return false;
    }

    // Find out which type of post it is (we need its cost for the refund)
    PostType type = PostType::Spray;
    for (const Tower& t : towers_) {
        if (t.cell == cell) {
            type = t.type;
            break;
        }
    }

    int refund = stats(type).cost * rules::kSellRefundPct / 100;

    removeTower(cell);      // tower list + occupied_ + tile back to Open
    budget_ += refund;

    BuildAction action;
    action.kind = BuildAction::Kind::Sell;
    action.cell = cell;
    action.type = type;
    action.budgetDelta = refund;
    undo_.push(action);

    recomputePath();        // a free tile can only open new routes, never block one

    message_ = std::string("Sold the ") + stats(type).name + " for Rs " + std::to_string(refund);
    return true;
}

bool Game::undo() {
    if (phase_ != Phase::Build) {
        message_ = "You can only undo between waves";
        return false;
    }
    if (undo_.empty()) {
        message_ = "Nothing to undo";
        return false;
    }

    BuildAction last = undo_.top();   // the most recent action is on top (LIFO)
    undo_.pop();

    if (last.kind == BuildAction::Kind::Place) {
        // Inverse of a place: remove the post. budgetDelta was -cost, so
        // "budget_ -= budgetDelta" gives the FULL cost back (no 70% here).
        removeTower(last.cell);
        budget_ -= last.budgetDelta;
        message_ = std::string("Undo: removed the ") + stats(last.type).name;
    } else {
        // Inverse of a sell: put the post back. budgetDelta was +refund, so
        // "budget_ -= budgetDelta" takes the refund back.
        grid_.set(last.cell, Tile::Post);
        Tower tower;
        tower.id = nextId_++;
        tower.type = last.type;
        tower.cell = last.cell;
        towers_.push_back(tower);
        occupied_.insert(last.cell);
        budget_ -= last.budgetDelta;
        message_ = std::string("Undo: put the ") + stats(last.type).name + " back";
    }

    recomputePath();   // keep the path in sync with the map
    return true;
}

bool Game::startWave() {
    if (phase_ != Phase::Build) {
        message_ = "A wave is already running";
        return false;
    }
    if (waveIndex_ >= totalWaves()) {
        message_ = "There are no more waves";
        return false;
    }
    if (path_.empty()) {
        message_ = "The pests have no path to walk on, so the wave cannot start";
        return false;
    }

    currentWave_ = waves_[waveIndex_];   // copy, so waves_ itself is not changed
    ++waveIndex_;

    undo_ = UndoStack();                 // no undo across waves: start with an empty stack

    // The first pest leaves on the next tick. After that, every SpawnNext event
    // schedules the following one (see handleDueEvents).
    if (!currentWave_.empty()) {
        scheduler_.schedule(now_ + 1, EventType::SpawnNext, 0);
    }

    phase_ = Phase::Wave;
    message_ = "Wave " + std::to_string(waveIndex_) + " started";
    return true;
}

// ===========================================================================
// Milestone 2 (and 3): the tick loop
// ===========================================================================

void Game::tick() {
    if (phase_ != Phase::Wave) return;
    ++now_;
    handleDueEvents();
    moveEnemies();
    towersFire();
    moveShots();
    removeStoppedPests();
    checkWaveEnd();
}

void Game::handleDueEvents() {
    // Milestone 3: instead of a counter on every tower and a spawn countdown,
    // we keep ONE priority queue of events. Every tick we only look at the
    // earliest event; if it is not due yet, nothing else is due either.
    while (scheduler_.hasDue(now_)) {
        Event e = scheduler_.popNext();

        switch (e.type) {
            case EventType::SpawnNext:
                spawnPest();
                // more pests waiting in this wave? then schedule the next one
                if (!currentWave_.empty()) {
                    scheduler_.schedule(now_ + rules::kSpawnInterval, EventType::SpawnNext, 0);
                }
                break;

            case EventType::TowerReady: {
                // Lazy deletion: a priority_queue cannot remove an event from
                // the middle. So if the post was sold meanwhile we just skip it.
                Tower* tower = findTower(e.subjectId);
                if (tower != nullptr) tower->ready = true;
                break;
            }

            case EventType::SlowExpires: {
                // Lazy deletion again: the pest may already be dead.
                // ticksPerCell() already looks at slowedUntil, so there is almost
                // nothing to do. We only reset it if no newer glue hit extended it.
                Enemy* pest = findEnemy(e.subjectId);
                if (pest != nullptr && pest->slowedUntil <= now_) pest->slowedUntil = -1;
                break;
            }
        }
    }
}

void Game::spawnPest() {
    if (currentWave_.empty()) return;

    SpawnOrder order = currentWave_.front();   // first in the queue leaves first (FIFO)
    currentWave_.pop();

    Enemy pest;
    pest.id = nextId_++;
    pest.type = order.type;
    pest.hp = stats(order.type).hp;
    // pathIndex is 0 and stepTicks is 0 by default: the pest stands on the spawn cell
    enemies_.push_back(pest);
}

void Game::moveEnemies() {
    for (auto it = enemies_.begin(); it != enemies_.end();) {
        ++it->stepTicks;

        // walked long enough toward the next cell? then step onto it
        if (it->stepTicks >= ticksPerCell(*it)) {
            it->stepTicks = 0;
            ++it->pathIndex;
        }

        // standing on the door (the last cell of the path)?
        if (it->pathIndex >= path_.size() - 1) {
            shelves_ -= stats(it->type).shelvesRuined;
            it = enemies_.erase(it);   // erase gives back the next iterator
        } else {
            ++it;
        }
    }

    if (shelves_ <= 0) {
        shelves_ = 0;
        phase_ = Phase::Lost;
        message_ = "The pests ruined the library shelves. Game over!";
    }
    // Why is enemies_.erase(it) O(1) here? A list only has to re-connect the
    // neighbour nodes. With a vector, erase would shift every element after
    // it one place to the left, which costs O(n).
}

void Game::towersFire() {
    for (Tower& tower : towers_) {
        if (!tower.ready) continue;   // still cooling down

        const PostStats& post = stats(tower.type);

        // Look for the pest in range that is closest to the library,
        // which is the one with the biggest pathIndex.
        Enemy* target = nullptr;
        for (Enemy& pest : enemies_) {
            if (distanceBetween(tower.cell, path_[pest.pathIndex]) > post.range) continue;
            if (target == nullptr || pest.pathIndex > target->pathIndex) target = &pest;
        }
        if (target == nullptr) continue;   // nobody in range, stay ready

        Projectile shot;
        shot.r = static_cast<float>(tower.cell.r);
        shot.c = static_cast<float>(tower.cell.c);
        shot.targetId = target->id;
        shot.from = tower.type;
        shots_.push_front(shot);   // forward_list: adding at the front is O(1)

        // The post must rest for `cooldown` ticks. We don't count down every
        // tick any more, we just schedule one TowerReady event for later.
        tower.ready = false;
        scheduler_.schedule(now_ + post.cooldown, EventType::TowerReady, tower.id);
    }
}

void Game::moveShots() {
    for (Projectile& shot : shots_) {
        Enemy* target = findEnemy(shot.targetId);

        // The pest is gone (or already dead from another shot): the shot fizzles.
        if (target == nullptr || target->hp <= 0) {
            shot.done = true;
            continue;
        }

        // Where the target stands right now
        Cell targetCell = path_[target->pathIndex];
        float goalR = static_cast<float>(targetCell.r);
        float goalC = static_cast<float>(targetCell.c);

        // Move kShotSpeed cells in a straight line toward it
        float dr = goalR - shot.r;
        float dc = goalC - shot.c;
        float dist = std::sqrt(dr * dr + dc * dc);
        if (dist <= rules::kShotSpeed) {
            shot.r = goalR;   // close enough to arrive this tick
            shot.c = goalC;
        } else {
            shot.r += dr / dist * rules::kShotSpeed;
            shot.c += dc / dist * rules::kShotSpeed;
        }

        // Still more than 0.3 cells away? Keep flying next tick.
        float left = std::sqrt((goalR - shot.r) * (goalR - shot.r) + (goalC - shot.c) * (goalC - shot.c));
        if (left > 0.3f) continue;

        // ---- It hits! ----
        const PostStats& post = stats(shot.from);

        if (post.splash > 0.0f) {
            // Fogger: every pest near the target gets hurt (the target too, its distance is 0)
            for (Enemy& other : enemies_) {
                if (distanceBetween(path_[other.pathIndex], targetCell) <= post.splash) {
                    damagePest(other, post.damage);
                }
            }
        } else {
            damagePest(*target, post.damage);
        }

        if (post.slowTicks > 0) {
            // Glue trap: the target walks at half speed until slowedUntil.
            // The event is only there to clean up the flag later.
            target->slowedUntil = now_ + post.slowTicks;
            scheduler_.schedule(now_ + post.slowTicks, EventType::SlowExpires, target->id);
        }

        shot.done = true;
    }

    // Throw away all shots that hit or fizzled.
    shots_.remove_if([](const Projectile& p) { return p.done; });
    // Why is there no shots_.size()? A forward_list keeps no size counter and
    // only has a "next" pointer in each node. Counting would need a walk
    // through the whole list (O(n)), so the STL leaves it out on purpose.
}

void Game::removeStoppedPests() {
    for (auto it = enemies_.begin(); it != enemies_.end();) {
        if (it->hp <= 0) {
            budget_ += stats(it->type).reward;
            ++pestsStopped_;
            it = enemies_.erase(it);
        } else {
            ++it;
        }
    }
}

void Game::checkWaveEnd() {
    // If the library already fell in this tick, do not change that result.
    if (phase_ != Phase::Wave) return;

    // The wave is over when nobody is left to spawn AND nobody is left walking.
    if (!currentWave_.empty() || !enemies_.empty()) return;

    if (waveIndex_ >= totalWaves()) {
        phase_ = Phase::Won;
        message_ = "You saved the library! All waves are stopped";
    } else {
        phase_ = Phase::Build;
        shots_.clear();   // shots still in the air have no target any more
        message_ = "Wave " + std::to_string(waveIndex_) + " stopped! Build phase: press Space for wave " +
                   std::to_string(waveIndex_ + 1);
    }
}

}  // namespace ld
