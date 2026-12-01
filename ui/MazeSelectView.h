#ifndef COINPATH_UI_MAZESELECTVIEW_H
#define COINPATH_UI_MAZESELECTVIEW_H

#include <QString>
#include <QWidget>

class IMazeSource;
class QGridLayout;

// MazeSelectView - the start screen (FR8). Shows every available maze as a
// card with a picture of its layout; clicking a card emits mazeChosen with
// that maze's id.
class MazeSelectView : public QWidget {
    Q_OBJECT

public:
    // The source must outlive the view.
    explicit MazeSelectView(const IMazeSource& source, QWidget* parent = nullptr);

    // Re-reads the mazes from the source and redraws their pictures.
    void refresh();

signals:
    void mazeChosen(const QString& mazeId);

private:
    const IMazeSource& source;
    QGridLayout* grid;
};

#endif // COINPATH_UI_MAZESELECTVIEW_H
