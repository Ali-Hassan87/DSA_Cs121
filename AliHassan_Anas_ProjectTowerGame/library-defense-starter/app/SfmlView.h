// SfmlView.h — draws the engine's state with SFML. Provided complete.
// It only READS the Game; every change goes through Game's commands.
#pragma once

#include <optional>

#include <SFML/Graphics.hpp>

#include "Game.h"
#include "Leaderboard.h"

class SfmlView {
public:
    SfmlView(const ld::Game& game, const sf::Font& font, float tileSize);

    sf::Vector2u windowSize() const;

    // alpha in [0, 1): how far we are between two engine ticks, for smooth motion
    void draw(sf::RenderTarget& target, float alpha, const ld::Leaderboard& board) const;

    // Which grid cell is under this pixel, if any
    std::optional<ld::Cell> cellAt(sf::Vector2i pixel) const;

    void setHover(std::optional<ld::Cell> cell) { hover_ = cell; }
    void setSelected(ld::PostType type) { selected_ = type; }
    ld::PostType selected() const { return selected_; }

private:
    void drawTiles(sf::RenderTarget& target) const;
    void drawPath(sf::RenderTarget& target) const;
    void drawPosts(sf::RenderTarget& target) const;
    void drawHover(sf::RenderTarget& target) const;
    void drawPests(sf::RenderTarget& target, float alpha) const;
    void drawShots(sf::RenderTarget& target) const;
    void drawHud(sf::RenderTarget& target) const;
    void drawGameOver(sf::RenderTarget& target, const ld::Leaderboard& board) const;

    void drawText(sf::RenderTarget& target, const std::string& s, sf::Vector2f pos,
                  unsigned size, sf::Color color, bool centred = false) const;
    sf::Vector2f centreOf(ld::Cell c) const;   // pixel centre of a cell

    const ld::Game& game_;
    const sf::Font& font_;
    float tile_;
    float hudHeight_ = 112.f;
    std::optional<ld::Cell> hover_;
    ld::PostType selected_ = ld::PostType::Spray;
};
