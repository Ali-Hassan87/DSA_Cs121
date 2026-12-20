// Waves.h — reads data/waves.txt into one queue per wave.
#pragma once

#include <string>
#include <vector>

#include "Types.h"

namespace ld {

// Returns waves[0] = wave 1, waves[1] = wave 2, ...
// Throws std::runtime_error on an unknown pest letter.
std::vector<WaveQueue> loadWaves(const std::string& path);

}  // namespace ld
