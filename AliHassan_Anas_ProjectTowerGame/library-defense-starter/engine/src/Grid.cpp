// Grid.cpp — provided complete.
#include "Grid.h"

#include <cctype>
#include <fstream>
#include <sstream>
#include <stdexcept>

namespace ld {

namespace {

Tile tileFor(char ch) {
    switch (ch) {
        case '.': return Tile::Open;
        case '~': return Tile::Water;
        case 'S': return Tile::Spawn;
        case 'G': return Tile::Door;
        case 'L': return Tile::LibraryWall;
        case '#': return Tile::Building;   // an unnamed wall or building
        default:
            if (std::isupper(static_cast<unsigned char>(ch))) return Tile::Building;
            throw std::runtime_error(std::string("unknown map character '") + ch + "'");
    }
}

}  // namespace

Grid Grid::fromRows(const std::vector<std::string>& rows) {
    if (rows.empty() || rows[0].empty()) throw std::runtime_error("map is empty");

    Grid g;
    g.H_ = static_cast<int>(rows.size());
    g.W_ = static_cast<int>(rows[0].size());
    g.tiles_.reserve(static_cast<std::size_t>(g.W_) * g.H_);
    g.glyphs_.reserve(g.tiles_.capacity());

    int spawns = 0;
    int doors = 0;
    for (int r = 0; r < g.H_; ++r) {
        if (static_cast<int>(rows[r].size()) != g.W_) {
            throw std::runtime_error("map row " + std::to_string(r + 1) + " has " +
                                     std::to_string(rows[r].size()) + " characters, expected " +
                                     std::to_string(g.W_));
        }
        for (int c = 0; c < g.W_; ++c) {
            char ch = rows[r][c];
            Tile t = tileFor(ch);
            if (t == Tile::Spawn) { g.spawn_ = {r, c}; ++spawns; }
            if (t == Tile::Door) { g.door_ = {r, c}; ++doors; }
            g.tiles_.push_back(t);
            g.glyphs_.push_back(ch);
        }
    }
    if (spawns != 1) throw std::runtime_error("map needs exactly one S (found " + std::to_string(spawns) + ")");
    if (doors != 1) throw std::runtime_error("map needs exactly one G (found " + std::to_string(doors) + ")");
    return g;
}

Grid Grid::loadFromFile(const std::string& path) {
    std::ifstream in(path);
    if (!in) throw std::runtime_error("cannot open map file: " + path);

    int w = 0;
    int h = 0;
    std::string line;
    if (!std::getline(in, line)) throw std::runtime_error("map file is empty: " + path);
    std::istringstream header(line);
    if (!(header >> w >> h) || w <= 0 || h <= 0) {
        throw std::runtime_error("first line of " + path + " must be 'W H'");
    }

    std::vector<std::string> rows;
    for (int r = 0; r < h; ++r) {
        if (!std::getline(in, line)) throw std::runtime_error("map file ends after row " + std::to_string(r));
        if (!line.empty() && line.back() == '\r') line.pop_back();  // Windows line endings
        rows.push_back(line);
    }

    Grid g = fromRows(rows);
    if (g.W_ != w) throw std::runtime_error("map rows are not " + std::to_string(w) + " wide");

    // Legend: "P Department of Physics"
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.size() >= 3 && line[1] == ' ') g.legend_.emplace_back(line[0], line.substr(2));
    }
    return g;
}

bool Grid::walkable(Cell c) const {
    if (!inside(c)) return false;
    Tile t = at(c);
    return t == Tile::Open || t == Tile::Spawn || t == Tile::Door;
}

bool Grid::buildable(Cell c) const {
    return inside(c) && at(c) == Tile::Open;
}

std::vector<Cell> Grid::neighbours(Cell c) const {
    static const int dr[] = {-1, 0, 1, 0};  // up, right, down, left
    static const int dc[] = {0, 1, 0, -1};
    std::vector<Cell> out;
    out.reserve(4);
    for (int k = 0; k < 4; ++k) {
        Cell n{c.r + dr[k], c.c + dc[k]};
        if (walkable(n)) out.push_back(n);
    }
    return out;
}

std::string Grid::buildingName(char letter) const {
    for (const auto& entry : legend_) {
        if (entry.first == letter) return entry.second;
    }
    return "";
}

}  // namespace ld
