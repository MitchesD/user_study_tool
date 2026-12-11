#include <src/ToggleSwitch.h>

#include <QPainter>

namespace {
const int kTrackWidth = 40;
const int kTrackHeight = 20;
const int kKnobMargin = 3;
const int kTextGap = 8;
}

ToggleSwitch::ToggleSwitch(const QString &text, QWidget *parent) : QAbstractButton(parent)
{
    setText(text);
    setCheckable(true);
    setCursor(Qt::PointingHandCursor);
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
}

QSize ToggleSwitch::sizeHint() const
{
    const QFontMetrics metrics = fontMetrics();
    return {kTrackWidth + kTextGap + metrics.horizontalAdvance(text()), qMax(kTrackHeight, metrics.height()) + 4};
}

void ToggleSwitch::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    // Track: accent colour when on, a neutral grey that reads on both the
    // light and the dark window background when off.
    const QRectF track(0, (height() - kTrackHeight) / 2.0, kTrackWidth, kTrackHeight);
    painter.setPen(Qt::NoPen);
    painter.setBrush(isChecked() ? palette().color(QPalette::Highlight) : QColor(140, 140, 140));
    painter.drawRoundedRect(track, kTrackHeight / 2.0, kTrackHeight / 2.0);

    // Knob: left when off, right when on.
    const qreal diameter = kTrackHeight - 2 * kKnobMargin;
    const qreal x = isChecked() ? track.right() - kKnobMargin - diameter : track.left() + kKnobMargin;
    painter.setBrush(Qt::white);
    painter.drawEllipse(QRectF(x, track.top() + kKnobMargin, diameter, diameter));

    painter.setPen(palette().color(QPalette::WindowText));
    painter.drawText(QRect(kTrackWidth + kTextGap, 0, width() - kTrackWidth - kTextGap, height()),
                     Qt::AlignVCenter | Qt::AlignLeft, text());
}
