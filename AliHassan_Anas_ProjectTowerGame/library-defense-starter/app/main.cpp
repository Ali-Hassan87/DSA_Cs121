// main.cpp — window, input and the fixed-timestep loop. Provided complete.
//
// Usage: library_defense [player-name]
//
// The engine advances in fixed ticks (10 per second); the window redraws at
// 60 frames per second and interpolates pest movement between ticks.
#include <filesystem>
#include <iostream>
#include <optional>
#include <string>

#include <SFML/Graphics.hpp>

#include "Game.h"
#include "Grid.h"
#include "Leaderboard.h"
#include "SfmlView.h"
#include "Waves.h"

namespace {

// Finds data/ and assets/ whether you run from the build folder, from
// build/Debug (Visual Studio) or from the project root.
std::string locate(const std::string& relative) {
    for (const char* prefix : {"", "../", "../../"}) {
        std::string candidate = std::string(prefix) + relative;
        if (std::filesystem::exists(candidate)) return candidate;
    }
    return relative;
}

}  // namespace

int main(int argc, char* argv[]) {
    const std::string player = argc > 1 ? argv[1] : "Player";
    const std::string scoresPath = locate("data/scores.txt");

    std::optional<ld::Game> maybeGame;
    try {
        maybeGame.emplace(ld::Grid::loadFromFile(locate("data/qau_campus.txt")),
                          ld::loadWaves(locate("data/waves.txt")));
    } catch (const std::exception& ex) {
        std::cerr << "Could not start: " << ex.what() << '\n';
        return 1;
    }
    ld::Game& game = *maybeGame;

    ld::Leaderboard board;
    board.load(scoresPath);

    sf::Font font;
    if (!font.openFromFile(locate("assets/DejaVuSans.ttf"))) {
        std::cerr << "Could not load assets/DejaVuSans.ttf\n";
        return 1;
    }

    SfmlView view(game, font, 30.f);
    sf::RenderWindow window(sf::VideoMode(view.windowSize()), "Save the Central Library - QAU");
    window.setFramerateLimit(60);

    const float tickSeconds = 1.f / ld::rules::kTicksPerSecond;
    float accumulator = 0.f;
    int speed = 1;              // F toggles 1x / 4x
    bool scoreRecorded = false;
    sf::Clock clock;

    while (window.isOpen()) {
        // ---- Input -----------------------------------------------------------
        while (const std::optional event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>()) {
                window.close();
            } else if (const auto* moved = event->getIf<sf::Event::MouseMoved>()) {
                view.setHover(view.cellAt(moved->position));
            } else if (const auto* click = event->getIf<sf::Event::MouseButtonPressed>()) {
                std::optional<ld::Cell> cell = view.cellAt(click->position);
                if (!cell) continue;
                if (click->button == sf::Mouse::Button::Left) game.tryPlace(*cell, view.selected());
                else if (click->button == sf::Mouse::Button::Right) game.trySell(*cell);
            } else if (const auto* key = event->getIf<sf::Event::KeyPressed>()) {
                switch (key->code) {
                    case sf::Keyboard::Key::Num1: view.setSelected(ld::PostType::Spray); break;
                    case sf::Keyboard::Key::Num2: view.setSelected(ld::PostType::Fogger); break;
                    case sf::Keyboard::Key::Num3: view.setSelected(ld::PostType::Glue); break;
                    case sf::Keyboard::Key::U: game.undo(); break;
                    case sf::Keyboard::Key::Space: game.startWave(); break;
                    case sf::Keyboard::Key::F: speed = speed == 1 ? 4 : 1; break;
                    case sf::Keyboard::Key::Escape: window.close(); break;
                    default: break;
                }
            }
        }

        // ---- Fixed-timestep update ------------------------------------------
        accumulator += clock.restart().asSeconds() * speed;
        if (accumulator > 1.f) accumulator = 1.f;   // don't spiral after a stall
        while (accumulator >= tickSeconds) {
            game.tick();
            accumulator -= tickSeconds;
        }

        bool over = game.phase() == ld::Phase::Won || game.phase() == ld::Phase::Lost;
        if (over && !scoreRecorded) {
            board.add(player, game.score());
            board.save(scoresPath);
            scoreRecorded = true;
        }

        // ---- Draw -------------------------------------------------------------
        float alpha = game.phase() == ld::Phase::Wave ? accumulator / tickSeconds : 0.f;
        window.clear();
        view.draw(window, alpha, board);
        window.display();
    }
    return 0;
}
