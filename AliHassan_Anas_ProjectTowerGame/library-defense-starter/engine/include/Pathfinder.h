// Pathfinder.h — shortest walkable path on the campus grid.
#pragma once

#include <optional>

#include "Grid.h"
#include "Types.h"

namespace ld {
	
	// THIS HEADER FILES HAS NO NEED TO BE CHNAGED

// Breadth-first search (BFS) from `from` to `to`.
// Returns the cells from `from` to `to`, both included, or std::nullopt if
// `to` cannot be reached. Use a queue for the frontier and a stack to turn the
// parent chain (to -> from) into the path (from -> to).
std::optional<Path> findPath(const Grid& grid, Cell from, Cell to);

}  // namespace ld
