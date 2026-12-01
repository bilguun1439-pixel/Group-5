#include "MazeBoard.h"

#include <QPainter>
#include <algorithm>
#include <utility>

#include "GameSession.h"

namespace {
const QColor kWallColor(52, 58, 64);
const QColor kFloorColor(248, 249, 250);
const QColor kGridColor(222, 226, 230);
const QColor kStartColor(208, 235, 255);
const QColor kPaidDoorColor(168, 98, 46);    // wood
const QColor kRewardDoorColor(230, 172, 20); // gold
const QColor kDoorKnobColor(250, 210, 90);
const QColor kSignColor(255, 250, 235);
const QColor kPathColor(132, 94, 247, 170);
constexpr int kFinishSquares = 4;            // checkers per side of the finish tile
constexpr double kOpenDoorOpacity = 0.35;    // opened doors are drawn faded
const QColor kPlayerColor(34, 139, 230); // shirt
const QColor kSkinColor(255, 212, 163);
const QColor kTrousersColor(52, 58, 64);
const QColor kEyeColor(33, 37, 41);
const QColor kOverlayDimColor(0, 0, 0, 150);
const QColor kTimeUpColor(255, 107, 107);
const QColor kWinColor(105, 219, 124);
} // namespace

MazeBoard::MazeBoard(QWidget* parent) : QWidget(parent) {
    setMinimumSize(320, 240);
    setFocusPolicy(Qt::NoFocus); // keys go to GameView
}

void MazeBoard::setSession(const GameSession* newSession) {
    session = newSession;
    facingLeft = false;
    path.clear();
    update();
}

void MazeBoard::setPath(std::vector<Position> newPath) {
    path = std::move(newPath);
    update();
}

void MazeBoard::setFacingLeft(bool left) {
    if (facingLeft != left) {
        facingLeft = left;
        update();
    }
}

void MazeBoard::paintEvent(QPaintEvent* /*event*/) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.fillRect(rect(), palette().window());
    if (session == nullptr) {
        return;
    }

    const Maze& maze = session->getMaze();
    const int cell = std::max(1, std::min(width() / maze.getCols(), height() / maze.getRows()));
    const int offsetX = (width() - cell * maze.getCols()) / 2;
    const int offsetY = (height() - cell * maze.getRows()) / 2;

    for (int row = 0; row < maze.getRows(); ++row) {
        for (int col = 0; col < maze.getCols(); ++col) {
            const Position position{row, col};
            const QRect box(offsetX + col * cell, offsetY + row * cell, cell, cell);

            QColor fill = kFloorColor;
            if (maze.isWall(position)) {
                fill = kWallColor;
            } else if (position == maze.getStart()) {
                fill = kStartColor;
            }

            painter.fillRect(box, fill);
            painter.setPen(kGridColor);
            painter.drawRect(box);

            if (const Door* door = maze.doorAt(position)) {
                paintDoor(painter, box, *door);
            } else if (maze.isExit(position)) {
                paintFinishLine(painter, box);
            }
        }
    }

    paintPath(painter, cell, offsetX, offsetY);

    const Position player = session->getPlayerPosition();
    const int margin = std::max(1, cell / 12);
    const QRect playerBox(offsetX + player.col * cell + margin, offsetY + player.row * cell + margin,
                          cell - 2 * margin, cell - 2 * margin);
    paintPlayer(painter, playerBox);

    switch (session->getStatus()) {
    case GameStatus::Won:
        paintEndOverlay(painter, tr("YOU WIN!"), kWinColor,
                        tr("You reached the exit with %1 s left and %2 coins.")
                            .arg(session->getRemainingSeconds())
                            .arg(session->getCoins()));
        break;
    case GameStatus::TimedOut:
        paintEndOverlay(painter, tr("TIME'S UP!"), kTimeUpColor,
                        tr("The timer ran out before you reached the exit."));
        break;
    case GameStatus::NotStarted:
    case GameStatus::Running:
        break;
    }
}

// The exit, drawn as a black-and-white chequered finish line.
void MazeBoard::paintFinishLine(QPainter& painter, const QRect& box) {
    painter.fillRect(box, Qt::white);
    for (int row = 0; row < kFinishSquares; ++row) {
        for (int col = 0; col < kFinishSquares; ++col) {
            if ((row + col) % 2 == 0) {
                continue;
            }
            // Integer edges so neighbouring squares meet without gaps.
            const int left = box.left() + col * box.width() / kFinishSquares;
            const int right = box.left() + (col + 1) * box.width() / kFinishSquares;
            const int top = box.top() + row * box.height() / kFinishSquares;
            const int bottom = box.top() + (row + 1) * box.height() / kFinishSquares;
            painter.fillRect(QRect(left, top, right - left, bottom - top), Qt::black);
        }
    }
}

// The highlighted route: a line through the cell centres from the player to
// the exit, with a dot on every cell.
void MazeBoard::paintPath(QPainter& painter, int cell, int offsetX, int offsetY) const {
    if (path.empty()) {
        return;
    }
    auto centre = [&](Position p) {
        return QPointF(offsetX + (p.col + 0.5) * cell, offsetY + (p.row + 0.5) * cell);
    };

    QPolygonF line;
    line << centre(session->getPlayerPosition());
    for (Position p : path) {
        line << centre(p);
    }

    painter.save();
    painter.setPen(QPen(kPathColor, std::max(2, cell / 7), Qt::SolidLine, Qt::RoundCap,
                        Qt::RoundJoin));
    painter.setBrush(Qt::NoBrush);
    painter.drawPolyline(line);
    painter.setPen(Qt::NoPen);
    painter.setBrush(kPathColor);
    const double dot = std::max(2.5, cell / 7.0);
    for (Position p : path) {
        painter.drawEllipse(centre(p), dot, dot);
    }
    painter.restore();
}

// Draws a door filling its cell, in a 100 x 100 design space scaled to `box`:
// a frame, a slab with two panels and a handle, and a sign with the coin
// change. Brown wood costs coins, gold gives coins. An opened door is drawn
// faded, with its sign still readable.
void MazeBoard::paintDoor(QPainter& painter, const QRect& box, const Door& door) {
    const int change = door.getCoinChange();
    const QColor wood = change > 0 ? kRewardDoorColor : kPaidDoorColor;
    const QColor dark = wood.darker(150);

    painter.save();
    painter.translate(box.topLeft());
    painter.scale(box.width() / 100.0, box.height() / 100.0);
    if (door.isOpen()) {
        painter.setOpacity(kOpenDoorOpacity);
    }

    // Frame and slab.
    painter.setPen(Qt::NoPen);
    painter.setBrush(dark);
    painter.drawRect(QRectF(14, 6, 72, 94));
    painter.setBrush(wood);
    painter.drawRect(QRectF(20, 12, 60, 88));

    // Two recessed panels.
    painter.setBrush(Qt::NoBrush);
    painter.setPen(QPen(dark, 2.5));
    painter.drawRect(QRectF(28, 20, 44, 26));
    painter.drawRect(QRectF(28, 56, 44, 36));

    // Handle.
    painter.setPen(QPen(dark, 1.5));
    painter.setBrush(kDoorKnobColor);
    painter.drawEllipse(QPointF(71, 53), 4.5, 4.5);

    // Coin sign over the upper panel, kept readable on an opened door.
    if (door.isOpen()) {
        painter.setOpacity(0.7);
    }
    const QRectF sign(22, 22, 56, 22);
    painter.setPen(QPen(dark, 1.5));
    painter.setBrush(kSignColor);
    painter.drawRoundedRect(sign, 4, 4);

    QFont font = painter.font();
    font.setPixelSize(18);
    font.setBold(true);
    painter.setFont(font);
    painter.setPen(Qt::black);
    painter.drawText(sign, Qt::AlignCenter,
                     (change > 0 ? QString("+%1") : QString("%1")).arg(change));

    painter.restore();
}

// Draws the character as a person seen from the side, in a 100 x 100 design
// space scaled to `box`. It is drawn facing right and mirrored to face left.
void MazeBoard::paintPlayer(QPainter& painter, const QRect& box) const {
    painter.save();
    painter.translate(box.topLeft());
    painter.scale(box.width() / 100.0, box.height() / 100.0);
    if (facingLeft) {
        painter.translate(100, 0);
        painter.scale(-1, 1);
    }

    QPen limb(kSkinColor, 7, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);

    // Back arm and back leg first, so the body overlaps them.
    painter.setPen(limb);
    painter.drawLine(QPointF(50, 42), QPointF(37, 58));
    limb.setColor(kTrousersColor);
    painter.setPen(limb);
    painter.drawLine(QPointF(50, 64), QPointF(40, 90));

    // Front leg, with a shoe pointing the way the character faces.
    painter.drawLine(QPointF(50, 64), QPointF(60, 90));
    painter.setPen(Qt::NoPen);
    painter.setBrush(kEyeColor);
    painter.drawRoundedRect(QRectF(56, 87, 13, 6), 3, 3);
    painter.drawRoundedRect(QRectF(35, 87, 11, 6), 3, 3);

    // Body (shirt).
    painter.setBrush(kPlayerColor);
    painter.drawRoundedRect(QRectF(41, 36, 18, 31), 7, 7);

    // Front arm, swinging forward.
    limb.setColor(kSkinColor);
    painter.setPen(limb);
    painter.drawLine(QPointF(51, 42), QPointF(65, 55));

    // Head, with a nose on the side the character faces.
    painter.setPen(Qt::NoPen);
    painter.setBrush(kSkinColor);
    painter.drawEllipse(QPointF(50, 21), 14, 14);
    painter.drawEllipse(QPointF(64, 23), 3.5, 3);

    // Eyes, both toward the front of the face.
    painter.setBrush(kEyeColor);
    painter.drawEllipse(QPointF(54, 18), 2.2, 2.6);
    painter.drawEllipse(QPointF(60, 18), 2.2, 2.6);

    painter.restore();
}

void MazeBoard::paintEndOverlay(QPainter& painter, const QString& headline, const QColor& color,
                                const QString& subtitle) {
    painter.fillRect(rect(), kOverlayDimColor);

    // Headline sized to the board, with a smaller line underneath.
    const int headlineSize = std::max(24, std::min(width() / 7, height() / 4));
    QRect headlineBox = rect();
    headlineBox.setBottom(height() / 2 + headlineSize / 4);

    QFont font = painter.font();
    font.setPixelSize(headlineSize);
    font.setBold(true);
    painter.setFont(font);
    painter.setPen(color);
    painter.drawText(headlineBox, Qt::AlignHCenter | Qt::AlignBottom, headline);

    QRect subtitleBox = rect();
    subtitleBox.setTop(headlineBox.bottom() + headlineSize / 4);
    font.setPixelSize(std::max(12, headlineSize / 4));
    font.setBold(false);
    painter.setFont(font);
    painter.setPen(Qt::white);
    painter.drawText(subtitleBox, Qt::AlignHCenter | Qt::AlignTop | Qt::TextWordWrap, subtitle);
}
