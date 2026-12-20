// SfmlView.cpp — provided complete. Written for SFML 3.
#include "SfmlView.h"

#include <algorithm>
#include <cmath>
#include <string>

using ld::Cell;
using ld::Tile;

namespace {

const sf::Color kLawn(196, 224, 182);
const sf::Color kLawnAlt(188, 218, 174);
const sf::Color kWater(116, 186, 228);
const sf::Color kBuilding(196, 198, 210);
const sf::Color kLibrary(150, 108, 66);
const sf::Color kDoor(236, 182, 58);
const sf::Color kSpawn(70, 130, 200);
const sf::Color kInk(30, 34, 40);
const sf::Color kHud(36, 40, 48);
const sf::Color kHudText(232, 234, 238);
const sf::Color kHudDim(150, 156, 168);
const sf::Color kGood(80, 200, 120);
const sf::Color kBad(230, 80, 70);

sf::Color postColour(ld::PostType t) {
    switch (t) {
        case ld::PostType::Spray: return {60, 120, 220};
        case ld::PostType::Fogger: return {140, 90, 170};
        case ld::PostType::Glue: return {210, 150, 40};
    }
    return sf::Color::White;
}

const char* postLetter(ld::PostType t) {
    switch (t) {
        case ld::PostType::Spray: return "SP";
        case ld::PostType::Fogger: return "FG";
        case ld::PostType::Glue: return "GT";
    }
    return "?";
}

sf::Color pestColour(ld::PestType t) {
    switch (t) {
        case ld::PestType::Termite: return {214, 178, 116};
        case ld::PestType::Cockroach: return {112, 62, 30};
        case ld::PestType::Rat: return {110, 110, 116};
    }
    return sf::Color::Black;
}

float pestRadius(ld::PestType t, float tile) {
    return t == ld::PestType::Rat ? tile * 0.36f : tile * 0.24f;
}

}  // namespace

SfmlView::SfmlView(const ld::Game& game, const sf::Font& font, float tileSize)
    : game_(game), font_(font), tile_(tileSize) {}

sf::Vector2u SfmlView::windowSize() const {
    const ld::Grid& g = game_.grid();
    return {static_cast<unsigned>(g.width() * tile_),
            static_cast<unsigned>(g.height() * tile_ + hudHeight_)};
}

std::optional<Cell> SfmlView::cellAt(sf::Vector2i pixel) const {
    if (pixel.x < 0 || pixel.y < 0) return std::nullopt;
    Cell c{static_cast<int>(pixel.y / tile_), static_cast<int>(pixel.x / tile_)};
    if (!game_.grid().inside(c)) return std::nullopt;
    return c;
}

sf::Vector2f SfmlView::centreOf(Cell c) const {
    return {(c.c + 0.5f) * tile_, (c.r + 0.5f) * tile_};
}

void SfmlView::drawText(sf::RenderTarget& target, const std::string& s, sf::Vector2f pos,
                        unsigned size, sf::Color color, bool centred) const {
    sf::Text text(font_, s, size);
    text.setFillColor(color);
    if (centred) {
        sf::FloatRect b = text.getLocalBounds();
        text.setOrigin({b.position.x + b.size.x / 2.f, b.position.y + b.size.y / 2.f});
    }
    text.setPosition(pos);
    target.draw(text);
}

void SfmlView::draw(sf::RenderTarget& target, float alpha, const ld::Leaderboard& board) const {
    drawTiles(target);
    drawPath(target);
    drawPosts(target);
    drawHover(target);
    drawPests(target, alpha);
    drawShots(target);
    drawHud(target);
    if (game_.phase() == ld::Phase::Won || game_.phase() == ld::Phase::Lost) drawGameOver(target, board);
}

void SfmlView::drawTiles(sf::RenderTarget& target) const {
    const ld::Grid& g = game_.grid();
    sf::RectangleShape rect({tile_, tile_});
    for (int r = 0; r < g.height(); ++r) {
        for (int c = 0; c < g.width(); ++c) {
            Cell cell{r, c};
            Tile t = g.at(cell);
            sf::Color fill = ((r + c) % 2 == 0) ? kLawn : kLawnAlt;
            switch (t) {
                case Tile::Water: fill = kWater; break;
                case Tile::Building: fill = kBuilding; break;
                case Tile::LibraryWall: fill = kLibrary; break;
                case Tile::Door: fill = kDoor; break;
                case Tile::Spawn: fill = kSpawn; break;
                case Tile::Open:
                case Tile::Post: break;
            }
            rect.setPosition({c * tile_, r * tile_});
            rect.setFillColor(fill);
            target.draw(rect);

            unsigned size = static_cast<unsigned>(tile_ * 0.5f);
            if (t == Tile::Building) {
                drawText(target, std::string(1, g.glyph(cell)), centreOf(cell), size, kInk, true);
            } else if (t == Tile::Spawn) {
                drawText(target, "S", centreOf(cell), size, sf::Color::White, true);
            }
        }
    }
    // Label the library once, centred on its walls
    Cell door = g.door();
    sf::Vector2f lib = centreOf({door.r - 1, door.c});
    drawText(target, "LIB", lib, static_cast<unsigned>(tile_ * 0.42f), sf::Color::White, true);
}

void SfmlView::drawPath(sf::RenderTarget& target) const {
    sf::CircleShape dot(tile_ * 0.1f);
    dot.setOrigin({tile_ * 0.1f, tile_ * 0.1f});
    dot.setFillColor(sf::Color(255, 255, 255, 170));
    for (const Cell& c : game_.path()) {
        dot.setPosition(centreOf(c));
        target.draw(dot);
    }
}

void SfmlView::drawPosts(sf::RenderTarget& target) const {
    float inset = tile_ * 0.12f;
    sf::RectangleShape body({tile_ - 2 * inset, tile_ - 2 * inset});
    body.setOutlineThickness(1.f);
    body.setOutlineColor(kInk);
    for (const ld::Tower& t : game_.towers()) {
        body.setPosition({t.cell.c * tile_ + inset, t.cell.r * tile_ + inset});
        body.setFillColor(postColour(t.type));
        target.draw(body);
        drawText(target, postLetter(t.type), centreOf(t.cell), static_cast<unsigned>(tile_ * 0.34f),
                 sf::Color::White, true);
    }
}

void SfmlView::drawHover(sf::RenderTarget& target) const {
    if (!hover_) return;
    Cell c = *hover_;
    const ld::PostStats& s = ld::stats(selected_);
    bool canBuild = game_.phase() == ld::Phase::Build && game_.grid().buildable(c) &&
                    game_.budget() >= s.cost;

    sf::RectangleShape frame({tile_ - 2.f, tile_ - 2.f});
    frame.setPosition({c.c * tile_ + 1.f, c.r * tile_ + 1.f});
    frame.setFillColor(sf::Color::Transparent);
    frame.setOutlineThickness(2.f);
    frame.setOutlineColor(canBuild ? kGood : kBad);
    target.draw(frame);

    if (canBuild || game_.hasPost(c)) {
        float range = s.range * tile_;
        if (game_.hasPost(c)) {
            for (const ld::Tower& t : game_.towers()) {
                if (t.cell == c) range = ld::stats(t.type).range * tile_;
            }
        }
        sf::CircleShape ring(range);
        ring.setOrigin({range, range});
        ring.setPosition(centreOf(c));
        ring.setFillColor(sf::Color(255, 255, 255, 30));
        ring.setOutlineThickness(1.f);
        ring.setOutlineColor(sf::Color(255, 255, 255, 140));
        target.draw(ring);
    }
}

void SfmlView::drawPests(sf::RenderTarget& target, float alpha) const {
    const ld::Path& path = game_.path();
    if (path.empty()) return;

    for (const ld::Enemy& e : game_.enemies()) {
        std::size_t i = std::min(e.pathIndex, path.size() - 1);
        std::size_t j = std::min(i + 1, path.size() - 1);
        float t = (e.stepTicks + alpha) / static_cast<float>(game_.ticksPerCell(e));
        t = std::clamp(t, 0.f, 1.f);
        sf::Vector2f a = centreOf(path[i]);
        sf::Vector2f b = centreOf(path[j]);
        sf::Vector2f pos = a + (b - a) * t;

        float rad = pestRadius(e.type, tile_);
        sf::CircleShape body(rad);
        body.setOrigin({rad, rad});
        body.setPosition(pos);
        body.setFillColor(pestColour(e.type));
        body.setOutlineThickness(e.slowedUntil > game_.now() ? 2.f : 1.f);
        body.setOutlineColor(e.slowedUntil > game_.now() ? sf::Color(240, 200, 60) : kInk);
        target.draw(body);

        // health bar
        float w = tile_ * 0.8f;
        float frac = std::max(0.f, static_cast<float>(e.hp) / ld::stats(e.type).hp);
        sf::RectangleShape back({w, 4.f});
        back.setPosition({pos.x - w / 2.f, pos.y - rad - 7.f});
        back.setFillColor(kBad);
        target.draw(back);
        sf::RectangleShape front({w * frac, 4.f});
        front.setPosition(back.getPosition());
        front.setFillColor(kGood);
        target.draw(front);
    }
}

void SfmlView::drawShots(sf::RenderTarget& target) const {
    sf::CircleShape dot(3.f);
    dot.setOrigin({3.f, 3.f});
    for (const ld::Projectile& p : game_.shots()) {
        dot.setPosition({(p.c + 0.5f) * tile_, (p.r + 0.5f) * tile_});
        dot.setFillColor(postColour(p.from));
        target.draw(dot);
    }
}

void SfmlView::drawHud(sf::RenderTarget& target) const {
    const ld::Grid& g = game_.grid();
    float top = g.height() * tile_;
    float width = g.width() * tile_;

    sf::RectangleShape panel({width, hudHeight_});
    panel.setPosition({0.f, top});
    panel.setFillColor(kHud);
    target.draw(panel);

    const char* phase = "Build phase";
    switch (game_.phase()) {
        case ld::Phase::Build: phase = "Build phase"; break;
        case ld::Phase::Wave: phase = "Wave in progress"; break;
        case ld::Phase::Won: phase = "Library saved!"; break;
        case ld::Phase::Lost: phase = "The library has fallen"; break;
    }
    std::string status = "Wave " + std::to_string(game_.currentWave()) + "/" +
                         std::to_string(game_.totalWaves()) + "   " + phase + "   Budget Rs " +
                         std::to_string(game_.budget()) + "   Shelves " + std::to_string(game_.shelves()) +
                         "/" + std::to_string(ld::rules::kStartShelves) + "   Score " +
                         std::to_string(game_.score());
    drawText(target, status, {12.f, top + 8.f}, 17, kHudText);

    // Post picker
    float x = 12.f;
    const ld::PostType types[] = {ld::PostType::Spray, ld::PostType::Fogger, ld::PostType::Glue};
    for (int k = 0; k < 3; ++k) {
        const ld::PostStats& s = ld::stats(types[k]);
        std::string label = "[" + std::to_string(k + 1) + "] " + s.name + "  Rs " + std::to_string(s.cost);
        bool on = types[k] == selected_;
        drawText(target, label, {x, top + 36.f}, 15, on ? postColour(types[k]) : kHudDim);
        x += 230.f;
    }

    // Hover info: building name or tile
    std::string where;
    if (hover_) {
        char ch = g.glyph(*hover_);
        Tile t = g.at(*hover_);
        if (t == Tile::Building) where = g.buildingName(ch);
        else if (t == Tile::LibraryWall || t == Tile::Door) where = "Dr. Raziuddin Siddiqi Memorial Library";
        else if (t == Tile::Water) where = "Jinnah Stream";
        else if (t == Tile::Spawn) where = "Stream bank (pests start here)";
    }
    drawText(target, game_.message() + (where.empty() ? "" : "   |   " + where), {12.f, top + 60.f}, 15,
             kHudText);
    drawText(target,
             "Left-click place   Right-click sell   1/2/3 choose post   U undo   Space start wave   "
             "F fast-forward   Esc quit",
             {12.f, top + 84.f}, 13, kHudDim);
}

void SfmlView::drawGameOver(sf::RenderTarget& target, const ld::Leaderboard& board) const {
    sf::Vector2u size = windowSize();
    sf::RectangleShape shade({static_cast<float>(size.x), static_cast<float>(size.y)});
    shade.setFillColor(sf::Color(0, 0, 0, 170));
    target.draw(shade);

    float cx = size.x / 2.f;
    bool won = game_.phase() == ld::Phase::Won;
    drawText(target, won ? "The Central Library is safe!" : "The pests overran the library",
             {cx, 60.f}, 30, won ? kGood : kBad, true);
    drawText(target, "Score " + std::to_string(game_.score()), {cx, 100.f}, 20, kHudText, true);
    drawText(target, "Top scores", {cx, 140.f}, 18, kHudDim, true);

    float y = 170.f;
    int rank = 1;
    for (const ld::ScoreEntry& e : board.entries()) {
        drawText(target, std::to_string(rank++) + ".  " + e.name + "   " + std::to_string(e.score), {cx, y}, 16,
                 kHudText, true);
        y += 24.f;
    }
    if (board.entries().empty()) drawText(target, "(TODO M2: Leaderboard::add)", {cx, y}, 16, kHudDim, true);
}
