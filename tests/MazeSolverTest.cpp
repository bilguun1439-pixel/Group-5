#include <gtest/gtest.h>

#include <cstdlib>

#include "FakeClock.h"
#include "FileMazeSource.h"
#include "GameSession.h"
#include "MazeBuilder.h"
#include "MazeSolver.h"

namespace {

Direction directionBetween(Position from, Position to) {
    if (to.row < from.row) return Direction::Up;
    if (to.row > from.row) return Direction::Down;
    if (to.col < from.col) return Direction::Left;
    return Direction::Right;
}

// Walks the path through the real game rules; every step must be accepted.
void replay(GameSession& session, const std::vector<Position>& path) {
    for (Position next : path) {
        const Position here = session.getPlayerPosition();
        ASSERT_EQ(std::abs(here.row - next.row) + std::abs(here.col - next.col), 1)
            << "path is not a chain of neighbouring cells";
        ASSERT_EQ(session.move(directionBetween(here, next)), MoveResult::Moved)
            << "rejected step to (" << next.row << ", " << next.col << ")";
    }
}

// Row 0:  .  a  S  b  E     a, b = paid doors (cost 3); 3 coins to start
Maze makeRefundMaze() {
    MazeBuilder builder("Refund", 1, 5);
    builder.setStart({0, 2})
        .setExit({0, 4})
        .addPaidDoor({0, 1}, 3)
        .addPaidDoor({0, 3}, 3)
        .setStartingCoins(3)
        .setTimeLimitSeconds(60);
    return builder.build();
}

} // namespace

// Each shipped maze must be solvable from its start, and the solution must
// win when played through GameSession.
TEST(MazeSolverTest, SolvesEveryShippedMaze) {
    FileMazeSource source(COINPATH_MAZE_DIR);
    const auto mazes = source.listMazes();
    ASSERT_EQ(mazes.size(), 3u);
    for (const MazeInfo& info : mazes) {
        SCOPED_TRACE(info.id);
        FakeClock clock;
        GameSession session(source.loadMaze(info.id), clock);
        session.start();

        const auto path = session.findPathToExit();
        ASSERT_TRUE(path.has_value());
        replay(session, *path);
        EXPECT_EQ(session.getStatus(), GameStatus::Won);
    }
}

TEST(MazeSolverTest, UsesARefundWhenThatIsTheOnlyWayOut) {
    FakeClock clock;
    GameSession session(makeRefundMaze(), clock);
    session.start();
    session.move(Direction::Left); // pay for door a: 3 -> 0
    session.move(Direction::Left); // into the dead end, broke
    ASSERT_EQ(session.getCoins(), 0);

    const auto path = session.findPathToExit();
    ASSERT_TRUE(path.has_value());
    EXPECT_EQ(path->size(), 4u); // back through a (refund), then through b
    replay(session, *path);
    EXPECT_EQ(session.getStatus(), GameStatus::Won);
}

TEST(MazeSolverTest, FindsTheShortestRoute) {
    MazeBuilder builder("Open", 3, 3);
    builder.setStart({0, 0}).setExit({2, 2}).setStartingCoins(0).setTimeLimitSeconds(60);
    const Maze maze = builder.build();
    const auto path = MazeSolver(maze).solve({0, 0}, 0);
    ASSERT_TRUE(path.has_value());
    EXPECT_EQ(path->size(), 4u);
    EXPECT_EQ(path->back(), (Position{2, 2}));
}

TEST(MazeSolverTest, ReportsNoRouteWhenTheExitIsUnaffordable) {
    MazeBuilder builder("Too dear", 1, 3);
    builder.setStart({0, 0})
        .setExit({0, 2})
        .addPaidDoor({0, 1}, 5)
        .setStartingCoins(4)
        .setTimeLimitSeconds(60);
    const Maze maze = builder.build();
    EXPECT_FALSE(MazeSolver(maze).solve({0, 0}, 4).has_value());
    EXPECT_TRUE(MazeSolver(maze).solve({0, 0}, 5).has_value());
}

TEST(MazeSolverTest, SolvingDoesNotChangeTheGame) {
    FakeClock clock;
    GameSession session(makeRefundMaze(), clock);
    session.start();
    session.move(Direction::Left);
    ASSERT_TRUE(session.findPathToExit().has_value());
    EXPECT_EQ(session.getPlayerPosition(), (Position{0, 1}));
    EXPECT_EQ(session.getCoins(), 0);
    EXPECT_TRUE(session.getMaze().doorAt({0, 1})->isOpen());
    EXPECT_FALSE(session.getMaze().doorAt({0, 3})->isOpen());
}
