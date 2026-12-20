# Save the Central Library — starter code

CS-211 / CS-291 Data Structures group project, Quaid-i-Azam University.

Pests crawl out of Jinnah Stream and head for the door of Dr. Raziuddin
Siddiqi Memorial Library. You place pest-control posts on the campus to steer
and stop them. The game is written in C++17 with **SFML 3**.

The SFML front end (window, drawing, mouse and keyboard) is **complete**.
The engine compiles and runs, but its data-structure work is left as
`TODO(M1)`, `TODO(M2)` and `TODO(M3)` comments. That work is what you are graded on.

When you first run the starter you will see the campus map and the message
*"No path from Jinnah Stream to the library door (TODO M1: findPath)"*.
That is expected.

---

## 1. Build and run

The first configure downloads and builds SFML 3.1.0 from GitHub, so you need
**git** and an internet connection, and it takes a few minutes. Later builds
are quick.

### Windows — Visual Studio 2022 (recommended)
1. Install Visual Studio 2022 with the **Desktop development with C++** workload
   (it includes CMake and git).
2. *File → Open → Folder…* and choose this folder. Wait for "CMake generation finished".
3. Pick **library_defense.exe** in the start-up item drop-down and press **F5**.

### Windows / macOS / Linux — command line
```
cmake -S . -B build
cmake --build build --config Debug
```
Run `build/library_defense` (Linux/macOS) or `build\Debug\library_defense.exe` (Windows).
Optional: `library_defense "Group 7"` records your scores under that name.

### Linux packages
```
sudo apt install build-essential cmake git libxrandr-dev libxcursor-dev libxi-dev \
    libudev-dev libfreetype-dev libharfbuzz-dev libgl1-mesa-dev libegl1-mesa-dev
```
### macOS
Install the Xcode command-line tools and CMake (`brew install cmake`).

### VS Code
Install the *C/C++* and *CMake Tools* extensions, open the folder, choose a kit,
then *CMake: Build* and *CMake: Run Without Debugging*.

---

## 2. Controls

| Input | Action |
| --- | --- |
| 1 / 2 / 3 | Choose Spray post / Fogger / Glue trap |
| Left-click | Place the chosen post |
| Right-click | Sell a post (70% refund) |
| U | Undo the last place or sell (build phase only) |
| Space | Start the next wave |
| F | Fast-forward ×4 |
| Esc | Quit |

Hover over a building to see its name. The white dots are the pests' current path.

---

## 3. Tests

The tests use the engine only, with no window and no SFML, so they run anywhere.
```
cmake -S . -B build -DLD_TEST_MILESTONE=1      # 1, 2 or 3
cmake --build build --target engine_tests
ctest --test-dir build -C Debug --output-on-failure
```
At milestone 1, only the map test and the "no path" test pass until you finish
the M1 TODOs (the stub `findPath` always answers "no path", so that test
passes for the wrong reason: it only means something once BFS works). Raise `LD_TEST_MILESTONE` as you reach each milestone; the M2
tests will not even **compile** until `Cell` has an `operator<`. The project
brief lists further required tests: add them to `tests/test_main.cpp`.

To build tests without downloading SFML: `cmake -S . -B build -DBUILD_GAME=OFF`.
To hunt memory bugs (GCC/Clang): `cmake -S . -B build-asan -DENABLE_ASAN=ON`.

---

## 4. What is where

```
CMakeLists.txt            builds engine (no SFML), engine_tests, library_defense
engine/include/Types.h    constants, game objects, and ALL container aliases
engine/include/Grid.h     campus map                         (provided)
engine/include/Pathfinder.h   BFS                            TODO M1
engine/include/Waves.h    wave file -> one queue per wave    TODO M1
engine/include/Game.h     the engine: commands + read-only state
engine/include/Leaderboard.h  top-10 set                     TODO M2
engine/include/Scheduler.h    priority_queue of events       TODO M3
engine/src/*.cpp          implementations (look for TODO)
app/main.cpp              window, input, fixed-timestep loop (provided)
app/SfmlView.*            all drawing                        (provided)
tests/test_main.cpp       headless tests, grouped by milestone
data/qau_campus.txt       the campus map (+ building legend)
data/waves.txt            10 waves
assets/DejaVuSans.ttf     font (free licence in DejaVu-LICENSE.txt)
```

## 5. Your TODO list

| Milestone | File | What to implement | Container |
| --- | --- | --- | --- |
| M1 | `Pathfinder.cpp` | `findPath`: BFS, then rebuild the path | `queue`, `stack`, `vector` |
| M1 | `Waves.cpp` | push each pest onto its wave | `queue` |
| M1 | `Game.cpp` | `tryPlace`, `trySell`, `undo` | `stack`, `vector` |
| M2 | `Types.h` | `operator<` for `Cell`; `ByScoreDesc` | `set` |
| M2 | `Leaderboard.cpp` | `add`: insert, trim to 10 | `set` |
| M2 | `Game.cpp` | `startWave`, `spawnIfDue`, `moveEnemies`, `towersFire`, `moveShots`, `removeStoppedPests`, `checkWaveEnd`; `occupied_` + `hasPost` | `list`, `forward_list`, `set` |
| M3 | `Types.h` | `LaterFirst` (earliest tick on top) | `priority_queue` |
| M3 | `Scheduler.cpp` | `schedule`, `hasDue`, `popNext` | `priority_queue` |
| M3 | `Game.cpp` | replace counters with events + lazy deletion; Glue trap slow | `priority_queue` |
| M3 | `Types.h` | `USE_OWN_CONTAINERS`: swap in two of your lab containers | yours |

## 6. Rules

- The engine (`engine/`) must never include an SFML header. The tests prove it:
  they link the engine without SFML.
- Containers are named only through the aliases in `Types.h`.
- You may change `app/` freely (better art, sounds, menus), but marks come from the engine,
  the report and the viva.
