// Waves.cpp — Milestone 1.
#include "Waves.h"

#include <fstream>
#include <sstream>
#include <stdexcept>

namespace ld {

namespace {

PestType pestFor(char letter) {
    switch (letter) {
        case 'T': return PestType::Termite;
        case 'C': return PestType::Cockroach;
        case 'R': return PestType::Rat;
        default: throw std::runtime_error(std::string("unknown pest letter '") + letter + "' in waves file");
    }
}

}  // namespace

std::vector<WaveQueue> loadWaves(const std::string& path) {
    std::ifstream in(path);
    if (!in) throw std::runtime_error("cannot open waves file: " + path);

    std::vector<WaveQueue> waves;
    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        auto colon = line.find(':');
        if (line.empty() || line[0] == '#' || colon == std::string::npos) continue;

        WaveQueue wave;
        std::istringstream tokens(line.substr(colon + 1));
        std::string token;
        while (tokens >> token) {
            PestType type = pestFor(token[0]);
            wave.push(SpawnOrder{type});   // back of the queue, so pests keep the file order
        }
        waves.push_back(std::move(wave));
    }
    return waves;
}

}  // namespace ld
