#ifndef USER_STUDY_TOOL_PREVIEW_WINDOW_H
#define USER_STUDY_TOOL_PREVIEW_WINDOW_H

#include <QWidget>

class ImagePanel;
class QPixmap;
class QScreen;

// Separate top-level window (intended for a second display) that shows the
// currently selected image edge to edge on black. It can be switched to
// borderless fullscreen on a chosen screen; F11 toggles it and Esc leaves it.
class PreviewWindow : public QWidget {
    Q_OBJECT
public:
    explicit PreviewWindow(QWidget *parent = nullptr);

    void showImage(const QPixmap &pixmap);
    void clear();

    // Borderless fullscreen on the given screen (the current one if null).
    void enterFullScreen(QScreen *screen = nullptr);
    void exitFullScreen();
    void toggleFullScreen();

signals:
    void fullScreenChanged(bool fullScreen);

protected:
    void keyPressEvent(QKeyEvent *event) override;
    void changeEvent(QEvent *event) override;

private:
    ImagePanel *m_panel;
};

#endif // USER_STUDY_TOOL_PREVIEW_WINDOW_H
