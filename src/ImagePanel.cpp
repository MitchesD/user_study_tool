#include <src/ImagePanel.h>

#include <QMouseEvent>
#include <QPainter>

namespace {
const int kBorder = 6; // selection border width
const QColor kSelection(46, 160, 255);
}

ImagePanel::ImagePanel(QWidget *parent) : QWidget(parent)
{
    setMinimumSize(160, 160);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
}

void ImagePanel::setImage(const QPixmap &pixmap)
{
    m_pixmap = pixmap;
    m_scaled = QPixmap();
    update();
}

void ImagePanel::clear()
{
    setImage(QPixmap());
}

void ImagePanel::setSelected(bool selected)
{
    if (m_selected == selected)
        return;
    m_selected = selected;
    update();
}

void ImagePanel::setInteractive(bool interactive)
{
    m_interactive = interactive;
    setCursor(interactive ? Qt::PointingHandCursor : Qt::ArrowCursor);
}

void ImagePanel::setMargin(int margin)
{
    m_margin = margin;
    m_scaled = QPixmap();
    update();
}

void ImagePanel::setBackground(const QColor &color)
{
    m_background = color;
    update();
}

void ImagePanel::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.fillRect(rect(), m_background);

    const QRect area = rect().adjusted(m_margin, m_margin, -m_margin, -m_margin);
    if (!m_pixmap.isNull() && area.isValid()) {
        const qreal dpr = devicePixelRatioF();
        const QSize target = m_pixmap.size().scaled(area.size() * dpr, Qt::KeepAspectRatio);
        if (m_scaled.size() != target) {
            m_scaled = m_pixmap.scaled(target, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
            m_scaled.setDevicePixelRatio(dpr);
        }
        const QSizeF logical = QSizeF(m_scaled.size()) / dpr;
        const QPointF topLeft(area.x() + (area.width() - logical.width()) / 2.0,
                              area.y() + (area.height() - logical.height()) / 2.0);
        painter.drawPixmap(topLeft, m_scaled);
    }

    if (m_selected) {
        QPen pen(kSelection, kBorder);
        pen.setJoinStyle(Qt::MiterJoin);
        painter.setPen(pen);
        const qreal half = kBorder / 2.0;
        painter.drawRect(QRectF(rect()).adjusted(half, half, -half, -half));
    }
}

void ImagePanel::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    m_scaled = QPixmap();
}

void ImagePanel::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton && m_interactive && hasImage())
        emit clicked();
    else
        QWidget::mousePressEvent(event);
}
