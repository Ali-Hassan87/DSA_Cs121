// Grid.h — the campus map. Provided complete; you may extend it.
#pragma once

#include <string>
#include <utility>
#include <vector>

#include "Types.h"

namespace ld {

class Grid {
public:
    // Reads the map-file format (see data/qau_campus.txt).
    // Throws std::runtime_error with a readable message on a bad file.
    static Grid loadFromFile(const std::string& path);

    // Builds a grid from rows of characters; handy in tests.
    static Grid fromRows(const std::vector<std::string>& rows);

    int width() const { return W_; }
    int height() const { return H_; }

    bool inside(Cell c) const { return c.r >= 0 && c.r < H_ && c.c >= 0 && c.c < W_; }
    int idx(Cell c) const { return c.r * W_ + c.c; }      // row-major index into tiles
    Cell cell(int i) const { return {i / W_, i % W_}; }   // inverse of idx()

    Tile at(Cell c) const { return tiles_[idx(c)]; }
    void set(Cell c, Tile t) { tiles_[idx(c)] = t; }
    char glyph(Cell c) const { return glyphs_[idx(c)]; } // original map character

    bool walkable(Cell c) const;   // Open, Spawn or Door
    bool buildable(Cell c) const;  // Open only

    // Walkable 4-neighbours, always in the order up, right, down, left,
    // so that BFS results are deterministic.
    std::vector<Cell> neighbours(Cell c) const;

    Cell spawn() const { return spawn_; }
    Cell door() const { return door_; }

    // "Department of Physics" for 'P', or "" if the letter is not in the legend.
    std::string buildingName(char letter) const;

private:
    int W_ = 0;
    int H_ = 0;
    std::vector<Tile> tiles_;
    std::vector<char> glyphs_;
    Cell spawn_;
    Cell door_;
    std::vector<std::pair<char, std::string>> legend_;
};

}  // namespace ld
