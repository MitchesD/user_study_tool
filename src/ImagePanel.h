#ifndef USER_STUDY_TOOL_IMAGE_PANEL_H
#define USER_STUDY_TOOL_IMAGE_PANEL_H

#include <QColor>
#include <QPixmap>
#include <QWidget>

// Shows one image scaled to fit, with an optional selection border.
// Emits clicked() when interactive and an image is shown.
class ImagePanel : public QWidget {
    Q_OBJECT
public:
    explicit ImagePanel(QWidget *parent = nullptr);

    void setImage(const QPixmap &pixmap);
    void clear();
    bool hasImage() const { return !m_pixmap.isNull(); }

    void setSelected(bool selected);
    bool isSelected() const { return m_selected; }

    void setInteractive(bool interactive);

    // Space kept free around the image (where the selection border is drawn)
    // and the colour behind it. A margin of 0 lets the image reach the edges.
    void setMargin(int margin);
    void setBackground(const QColor &color);

    QSize sizeHint() const override { return {480, 480}; }

signals:
    void clicked();

protected:
    void paintEvent(QPaintEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;

private:
    QPixmap m_pixmap;
    QPixmap m_scaled; // cache for the current widget size
    bool m_selected = false;
    bool m_interactive = false;
    int m_margin = 6;
    QColor m_background{30, 30, 30};
};

#endif // USER_STUDY_TOOL_IMAGE_PANEL_H
