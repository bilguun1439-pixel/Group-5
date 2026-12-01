#ifndef COINPATH_MAZESOLVER_H
#define COINPATH_MAZESOLVER_H

#include <optional>
#include <vector>

#include "Maze.h"
#include "Position.h"

// MazeSolver - finds the shortest route from a game position to the exit
// that the player can actually walk (FR6).
//
// A plain shortest path through the maze graph is not enough: whether a door
// can be passed depends on the coins in hand, and those depend on which doors
// are open and on walking back through doors for refunds (FR4, FR7). So the
// solver searches over whole game states - the player's cell plus, for every
// door, whether it is closed or which side it was opened from - with a
// breadth-first search, applying the same move rules as GameSession. The coin
// balance follows from the door states, so it is not part of the state key.
//
// The solver only reads the maze; it never changes doors or coins.
class MazeSolver {
public:
    explicit MazeSolver(const Maze& maze);

    // The cells to step through, in order, from `from` (not included) to the
    // exit (included), using the maze's current door states and `coins` as
    // the starting balance. Empty if `from` is the exit. std::nullopt if the
    // exit cannot be reached under the game's rules.
    std::optional<std::vector<Position>> solve(Position from, int coins) const;

private:
    const Maze& maze;
};

#endif // COINPATH_MAZESOLVER_H
