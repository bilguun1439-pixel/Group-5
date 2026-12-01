#ifndef COINPATH_UI_MAZEBOARD_H
#define COINPATH_UI_MAZEBOARD_H

#include <QWidget>
#include <vector>

#include "Position.h"

class QColor;
class QPainter;
class QRect;
class QString;

class Door;
class GameSession;

// MazeBoard - draws the maze, doors and player of a GameSession.
// Pure presentation: it reads the session and never changes it. When the
// game is over, it dims the maze and draws a large banner over it: "You win!"
// when the player reached the exit, "Time's up!" when the timer ran out.
class MazeBoard : public QWidget {
public:
    explicit MazeBoard(QWidget* parent = nullptr);

    // The session to draw, or nullptr for an empty board. Not owned.
    void setSession(const GameSession* session);

    // Which way the character faces. It starts facing right.
    void setFacingLeft(bool facingLeft);

    // A route to highlight, drawn from the player through these cells in
    // order. Pass an empty list to hide it.
    void setPath(std::vector<Position> path);

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    void paintPlayer(QPainter& painter, const QRect& box) const;
    void paintPath(QPainter& painter, int cell, int offsetX, int offsetY) const;
    static void paintFinishLine(QPainter& painter, const QRect& box);
    static void paintDoor(QPainter& painter, const QRect& box, const Door& door);
    void paintEndOverlay(QPainter& painter, const QString& headline, const QColor& color,
                         const QString& subtitle);

    const GameSession* session = nullptr;
    bool facingLeft = false;
    std::vector<Position> path;
};

#endif // COINPATH_UI_MAZEBOARD_H
