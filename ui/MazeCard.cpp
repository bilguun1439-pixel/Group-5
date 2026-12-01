#include "MazeCard.h"

#include <QPainter>
#include <QFocusEvent>
#include <QPainterPath>
#include <utility>

namespace {
constexpr double kHoverScale = 1.12;
constexpr int kAnimationMs = 140;
constexpr int kNameHeight = 34;
constexpr int kPadding = 10;
const QColor kHoverBackground(34, 139, 230, 28);
const QColor kHoverBorder(34, 139, 230);
} // namespace

MazeCard::MazeCard(QString mazeId, QString name, QPixmap preview, QString note, QWidget* parent)
    : QAbstractButton(parent),
      mazeId(std::move(mazeId)),
      preview(std::move(preview)),
      note(std::move(note)) {
    setText(name);
    setToolTip(tr("Play %1").arg(name));
    setCursor(Qt::PointingHandCursor);
    setFocusPolicy(Qt::StrongFocus);
    setAttribute(Qt::WA_Hover);

    scaleAnimation.setDuration(kAnimationMs);
    scaleAnimation.setEasingCurve(QEasingCurve::OutCubic);
    connect(&scaleAnimation, &QVariantAnimation::valueChanged, this, [this](const QVariant& value) {
        scale = value.toDouble();
        update();
    });
}

const QString& MazeCard::getMazeId() const {
    return mazeId;
}

QSize MazeCard::sizeHint() const {
    return {260, 250};
}

QSize MazeCard::minimumSizeHint() const {
    return {180, 170};
}

void MazeCard::paintEvent(QPaintEvent* /*event*/) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setRenderHint(QPainter::SmoothPixmapTransform);

    // How far the hover animation has got, from 0 (resting) to 1 (grown).
    const double grown = (scale - 1.0) / (kHoverScale - 1.0);

    if (grown > 0.0) {
        QColor background = kHoverBackground;
        background.setAlphaF(background.alphaF() * grown);
        QColor border = kHoverBorder;
        border.setAlphaF(grown);
        painter.setPen(QPen(border, 2));
        painter.setBrush(background);
        painter.drawRoundedRect(QRectF(rect()).adjusted(1, 1, -1, -1), 12, 12);
    }

    // The picture area leaves room for the picture to grow to kHoverScale.
    const QRectF area = QRectF(rect()).adjusted(kPadding, kPadding, -kPadding,
                                                 -kPadding - kNameHeight);
    const QPointF centre = area.center();

    if (!preview.isNull()) {
        QSizeF resting = QSizeF(preview.size()) / preview.devicePixelRatio();
        resting.scale(area.size() / kHoverScale, Qt::KeepAspectRatio);
        const QSizeF size = resting * scale;
        const QRectF target(centre.x() - size.width() / 2, centre.y() - size.height() / 2,
                            size.width(), size.height());

        QPainterPath clip;
        clip.addRoundedRect(target, 8, 8);
        painter.save();
        painter.setClipPath(clip);
        painter.drawPixmap(target, preview, QRectF(preview.rect()));
        painter.restore();
    } else {
        painter.setPen(palette().color(QPalette::PlaceholderText));
        painter.drawText(area, Qt::AlignCenter | Qt::TextWordWrap, note);
    }

    // Name underneath, bolder and a little larger when hovered.
    QFont font = this->font();
    font.setBold(true);
    font.setPointSizeF(font.pointSizeF() + 2 + 2 * grown);
    painter.setFont(font);
    painter.setPen(palette().color(QPalette::WindowText));
    const QRectF nameBox(0, height() - kPadding - kNameHeight, width(), kNameHeight);
    painter.drawText(nameBox, Qt::AlignCenter, text());

    if (keyboardFocus && !underMouse()) {
        painter.setPen(QPen(kHoverBorder, 1, Qt::DashLine));
        painter.setBrush(Qt::NoBrush);
        painter.drawRoundedRect(QRectF(rect()).adjusted(4, 4, -4, -4), 10, 10);
    }
}

void MazeCard::enterEvent(QEnterEvent* event) {
    QAbstractButton::enterEvent(event);
    animateTo(kHoverScale);
}

void MazeCard::leaveEvent(QEvent* event) {
    QAbstractButton::leaveEvent(event);
    if (!keyboardFocus) {
        animateTo(1.0);
    }
}

void MazeCard::focusInEvent(QFocusEvent* event) {
    QAbstractButton::focusInEvent(event);
    keyboardFocus = event->reason() == Qt::TabFocusReason ||
                    event->reason() == Qt::BacktabFocusReason;
    updateScaleTarget();
}

void MazeCard::focusOutEvent(QFocusEvent* event) {
    QAbstractButton::focusOutEvent(event);
    keyboardFocus = false;
    updateScaleTarget();
}

void MazeCard::updateScaleTarget() {
    animateTo(underMouse() || keyboardFocus ? kHoverScale : 1.0);
}

void MazeCard::animateTo(double target) {
    scaleAnimation.stop();
    scaleAnimation.setStartValue(scale);
    scaleAnimation.setEndValue(target);
    scaleAnimation.start();
}
