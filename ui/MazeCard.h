#ifndef COINPATH_UI_MAZECARD_H
#define COINPATH_UI_MAZECARD_H

#include <QAbstractButton>
#include <QPixmap>
#include <QString>
#include <QVariantAnimation>

// MazeCard - one clickable maze on the selection screen (FR8): a picture of
// the maze with its name underneath. The card grows smoothly while the mouse
// is over it (or the player has tabbed to it) and shrinks back afterwards.
// Clicking it emits clicked(), as for any button.
class MazeCard : public QAbstractButton {
public:
    // `preview` may be null, in which case `note` is shown in its place.
    MazeCard(QString mazeId, QString name, QPixmap preview, QString note = {},
             QWidget* parent = nullptr);

    const QString& getMazeId() const;

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

protected:
    void paintEvent(QPaintEvent* event) override;
    void enterEvent(QEnterEvent* event) override;
    void leaveEvent(QEvent* event) override;
    void focusInEvent(QFocusEvent* event) override;
    void focusOutEvent(QFocusEvent* event) override;

private:
    // Grown while hovered or tabbed to, resting otherwise.
    void updateScaleTarget();
    void animateTo(double target);

    QString mazeId;
    QPixmap preview;
    QString note;
    double scale = 1.0;
    bool keyboardFocus = false; // focus came from Tab, not from the window opening
    QVariantAnimation scaleAnimation;
};

#endif // COINPATH_UI_MAZECARD_H
