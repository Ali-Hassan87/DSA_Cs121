
#include "Pathfinder.h"
#include <queue>
#include <stack>
#include <vector>

namespace ld {

std::optional<Path> findPath(const Grid& grid, Cell from, Cell to) {
    // Dono cells map ke andar honi chahiye
    if (!grid.inside(from) || !grid.inside(to)) return std::nullopt;

    const int total = grid.width() * grid.height();

    // Parent aur visited cells ka record
    std::vector<int> parent(total, -1);
    std::vector<bool> seen(total, false);

    // BFS ke liye queue
    std::queue<Cell> frontier;
    frontier.push(from);
    seen[grid.idx(from)] = true;

    while (!frontier.empty()) {
        Cell current = frontier.front();
        frontier.pop();

        if (current == to) break;   // Target mil gaya

        for (Cell next : grid.neighbours(current)) {
            int nextIndex = grid.idx(next);
            if (seen[nextIndex]) continue;

            // Cell visit karke uska parent save karo
            seen[nextIndex] = true;
            parent[nextIndex] = grid.idx(current);
            frontier.push(next);
        }
    }

    // Target tak raasta nahi mila
    if (!seen[grid.idx(to)]) return std::nullopt;

    // Path ko ulta collect karo
    std::stack<Cell> backwards;
    int at = grid.idx(to);
    while (at != -1) {
        backwards.push(grid.cell(at));
        at = parent[at];
    }

    // Stack se path sahi order mein milega
    Path path;
    while (!backwards.empty()) {
        path.push_back(backwards.top());
        backwards.pop();
    }
    return path;

    // Time: O(V), har cell ek baar visit hota hai
    // Space: O(V), extra data structures ke liye
}

}  // namespace ld

