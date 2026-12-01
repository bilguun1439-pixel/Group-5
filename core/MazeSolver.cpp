#include "MazeSolver.h"

#include <cstdint>
#include <queue>
#include <unordered_map>

namespace {

constexpr Direction kDirections[] = {Direction::Up, Direction::Down, Direction::Left,
                                     Direction::Right};

// Door states in the search: closed, or open and entered from the neighbour
// in kDirections[state - 1].
constexpr int kClosed = 0;
constexpr int kDoorStates = 5;

struct DoorInfo {
    Position position;
    int coinChange;
};

struct State {
    Position position;
    std::vector<int> doors; // one entry per DoorInfo
    int coins;
};

struct Visit {
    std::uint64_t parent;
    Position position;
};

} // namespace

MazeSolver::MazeSolver(const Maze& maze) : maze(maze) {}

std::optional<std::vector<Position>> MazeSolver::solve(Position from, int coins) const {
    if (maze.isWall(from)) {
        return std::nullopt;
    }

    // Collect the doors and their current states.
    std::vector<DoorInfo> doorInfo;
    std::vector<int> doorIndexAt(maze.getRows() * maze.getCols(), -1);
    State start{from, {}, coins};
    for (int row = 0; row < maze.getRows(); ++row) {
        for (int col = 0; col < maze.getCols(); ++col) {
            const Position position{row, col};
            const Door* door = maze.doorAt(position);
            if (door == nullptr) {
                continue;
            }
            int state = kClosed;
            if (door->isOpen()) {
                for (int d = 0; d < 4; ++d) {
                    if (step(position, kDirections[d]) == door->getOpenedFrom()) {
                        state = d + 1;
                    }
                }
            }
            doorIndexAt[maze.getCellIndex(position)] = static_cast<int>(doorInfo.size());
            doorInfo.push_back({position, door->getCoinChange()});
            start.doors.push_back(state);
        }
    }

    auto keyOf = [&](const State& state) {
        std::uint64_t key = static_cast<std::uint64_t>(maze.getCellIndex(state.position));
        for (int door : state.doors) {
            key = key * kDoorStates + static_cast<std::uint64_t>(door);
        }
        return key;
    };

    // One move under GameSession's rules; false if the move is rejected.
    auto tryMove = [&](const State& state, int d, State& next) {
        const Position destination = step(state.position, kDirections[d]);
        if (maze.isWall(destination)) {
            return false;
        }
        next = state;

        // Walking off a door back onto the side it was opened from undoes it.
        const int leaving = doorIndexAt[maze.getCellIndex(state.position)];
        if (leaving >= 0 && next.doors[leaving] != kClosed &&
            step(state.position, kDirections[next.doors[leaving] - 1]) == destination) {
            next.coins -= doorInfo[leaving].coinChange;
            if (next.coins < 0) {
                return false; // a spent reward cannot be paid back
            }
            next.doors[leaving] = kClosed;
        }

        // A closed door must be opened, which needs the coins for it.
        const int entering = doorIndexAt[maze.getCellIndex(destination)];
        if (entering >= 0 && next.doors[entering] == kClosed) {
            next.coins += doorInfo[entering].coinChange;
            if (next.coins < 0) {
                return false;
            }
            for (int back = 0; back < 4; ++back) {
                if (step(destination, kDirections[back]) == state.position) {
                    next.doors[entering] = back + 1;
                }
            }
        }

        next.position = destination;
        return true;
    };

    const std::uint64_t startKey = keyOf(start);
    std::unordered_map<std::uint64_t, Visit> visited{{startKey, {startKey, from}}};
    std::queue<State> frontier;
    frontier.push(start);

    while (!frontier.empty()) {
        const State current = std::move(frontier.front());
        frontier.pop();
        const std::uint64_t currentKey = keyOf(current);

        if (maze.isExit(current.position)) {
            std::vector<Position> path;
            for (std::uint64_t key = currentKey; key != startKey; key = visited[key].parent) {
                path.push_back(visited[key].position);
            }
            return std::vector<Position>(path.rbegin(), path.rend());
        }

        for (int d = 0; d < 4; ++d) {
            State next;
            if (!tryMove(current, d, next)) {
                continue;
            }
            const std::uint64_t nextKey = keyOf(next);
            if (visited.emplace(nextKey, Visit{currentKey, next.position}).second) {
                frontier.push(std::move(next));
            }
        }
    }
    return std::nullopt;
}
