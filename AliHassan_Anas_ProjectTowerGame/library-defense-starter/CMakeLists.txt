cmake_minimum_required(VERSION 3.24)
project(LibraryDefense LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(BUILD_GAME "Build the SFML game (turn OFF to build only the engine and tests)" ON)
option(ENABLE_ASAN "Build with AddressSanitizer (GCC/Clang only)" OFF)
option(USE_OWN_CONTAINERS "Milestone 3: use your own lab containers (see Types.h)" OFF)
set(LD_TEST_MILESTONE 1 CACHE STRING "Run tests up to this milestone (1, 2 or 3)")

# Warnings on our own code only
function(ld_warnings target)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /permissive-)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    if(ENABLE_ASAN AND NOT MSVC)
        target_compile_options(${target} PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(${target} PRIVATE -fsanitize=address,undefined)
    endif()
endfunction()

# ---------------------------------------------------------------------------
# Engine: pure C++17, no SFML. Everything you are graded on lives here.
# ---------------------------------------------------------------------------
add_library(engine STATIC
    engine/src/Grid.cpp
    engine/src/Pathfinder.cpp
    engine/src/Waves.cpp
    engine/src/Scheduler.cpp
    engine/src/Leaderboard.cpp
    engine/src/Game.cpp
)
target_include_directories(engine PUBLIC engine/include)
if(USE_OWN_CONTAINERS)
    target_compile_definitions(engine PUBLIC USE_OWN_CONTAINERS)
endif()
ld_warnings(engine)

# ---------------------------------------------------------------------------
# Tests: link the engine only, so they run headless (no window needed).
# ---------------------------------------------------------------------------
enable_testing()
add_executable(engine_tests tests/test_main.cpp)
target_link_libraries(engine_tests PRIVATE engine)
target_compile_definitions(engine_tests PRIVATE LD_TEST_MILESTONE=${LD_TEST_MILESTONE})
ld_warnings(engine_tests)
add_test(NAME engine_tests COMMAND engine_tests WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})

# ---------------------------------------------------------------------------
# Game: the SFML front end. SFML is downloaded and built on first configure.
# ---------------------------------------------------------------------------
if(BUILD_GAME)
    include(FetchContent)
    set(SFML_BUILD_AUDIO OFF CACHE BOOL "" FORCE)
    set(SFML_BUILD_NETWORK OFF CACHE BOOL "" FORCE)
    FetchContent_Declare(SFML
        GIT_REPOSITORY https://github.com/SFML/SFML.git
        GIT_TAG 3.1.0
        GIT_SHALLOW ON)
    FetchContent_MakeAvailable(SFML)

    add_executable(library_defense app/main.cpp app/SfmlView.cpp)
    target_link_libraries(library_defense PRIVATE engine SFML::Graphics)
    ld_warnings(library_defense)

    # Copy data/ and assets/ next to the executable after every build
    add_custom_command(TARGET library_defense POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory ${CMAKE_SOURCE_DIR}/data $<TARGET_FILE_DIR:library_defense>/data
        COMMAND ${CMAKE_COMMAND} -E copy_directory ${CMAKE_SOURCE_DIR}/assets $<TARGET_FILE_DIR:library_defense>/assets)
endif()
