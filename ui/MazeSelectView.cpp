#include "MazeSelectView.h"

#include <QGridLayout>
#include <QLabel>
#include <QVBoxLayout>
#include <chrono>

#include "GameSession.h"
#include "IClock.h"
#include "IMazeSource.h"
#include "MazeBoard.h"
#include "MazeCard.h"
#include "MazeError.h"

namespace {

constexpr int kColumns = 3;
constexpr int kPreviewCellPixels = 28;

// The previews never start a game, so their clock never needs to move.
class StoppedClock final : public IClock {
public:
    std::chrono::milliseconds now() const override { return {}; }
};

// Draws a maze exactly as the game board shows it before play starts.
QPixmap renderPreview(Maze maze) {
    const StoppedClock clock;
    const QSize size(maze.getCols() * kPreviewCellPixels, maze.getRows() * kPreviewCellPixels);
    GameSession session(std::move(maze), clock);
    MazeBoard board;
    board.setSession(&session);
    board.setFixedSize(size);
    return board.grab();
}

} // namespace

MazeSelectView::MazeSelectView(const IMazeSource& source, QWidget* parent)
    : QWidget(parent), source(source), grid(new QGridLayout) {
    auto* title = new QLabel(tr("Coin Path Dash"), this);
    QFont titleFont = title->font();
    titleFont.setPointSize(titleFont.pointSize() + 12);
    titleFont.setBold(true);
    title->setFont(titleFont);
    title->setAlignment(Qt::AlignCenter);

    auto* prompt = new QLabel(tr("Click a maze to play it:"), this);
    prompt->setAlignment(Qt::AlignCenter);

    grid->setSpacing(16);

    auto* layout = new QVBoxLayout(this);
    layout->addStretch(1);
    layout->addWidget(title);
    layout->addSpacing(12);
    layout->addWidget(prompt);
    layout->addSpacing(16);
    layout->addLayout(grid);
    layout->addStretch(2);

    refresh();
}

void MazeSelectView::refresh() {
    while (QLayoutItem* item = grid->takeAt(0)) {
        delete item->widget();
        delete item;
    }

    const auto mazes = source.listMazes();
    if (mazes.empty()) {
        grid->addWidget(new QLabel(tr("No maze files were found."), this), 0, 0, Qt::AlignCenter);
        return;
    }

    int index = 0;
    for (const MazeInfo& info : mazes) {
        const QString id = QString::fromStdString(info.id);
        const QString name = QString::fromStdString(info.displayName);
        QPixmap preview;
        QString note;
        try {
            preview = renderPreview(source.loadMaze(info.id));
        } catch (const MazeError& error) {
            note = tr("Could not load this maze:\n%1").arg(QString::fromStdString(error.what()));
        }

        auto* card = new MazeCard(id, name, preview, note, this);
        connect(card, &MazeCard::clicked, this, [this, id] { emit mazeChosen(id); });
        grid->addWidget(card, index / kColumns, index % kColumns);
        ++index;
    }
}
