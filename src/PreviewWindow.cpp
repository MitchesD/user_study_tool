#include <src/PreviewWindow.h>

#include <src/ImagePanel.h>

#include <QKeyEvent>
#include <QScreen>
#include <QVBoxLayout>
#include <QWindow>

PreviewWindow::PreviewWindow(QWidget *parent) : QWidget(parent, Qt::Window)
{
    setWindowTitle(tr("Selected image"));
    // Closing the main window should quit the app even if this one is open.
    setAttribute(Qt::WA_QuitOnClose, false);

    m_panel = new ImagePanel(this);
    m_panel->setMargin(0);
    m_panel->setBackground(Qt::black);
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(m_panel);
    resize(800, 800);
}

void PreviewWindow::showImage(const QPixmap &pixmap)
{
    m_panel->setImage(pixmap);
}

void PreviewWindow::clear()
{
    m_panel->clear();
}

void PreviewWindow::enterFullScreen(QScreen *screen)
{
    if (screen && screen != this->screen()) {
        // Re-map the window on the target screen: a mapped window cannot be
        // moved between outputs on Wayland, and on X11 the geometry decides
        // which screen fullscreen applies to.
        hide();
        winId(); // make sure the native window handle exists
        windowHandle()->setScreen(screen);
        setGeometry(screen->geometry());
    }
    showFullScreen();
}

void PreviewWindow::exitFullScreen()
{
    if (isFullScreen())
        showNormal();
}

void PreviewWindow::toggleFullScreen()
{
    if (isFullScreen())
        exitFullScreen();
    else
        enterFullScreen();
}

void PreviewWindow::keyPressEvent(QKeyEvent *event)
{
    if (event->key() == Qt::Key_F11) {
        toggleFullScreen();
    } else if (event->key() == Qt::Key_Escape && isFullScreen()) {
        exitFullScreen();
    } else {
        QWidget::keyPressEvent(event);
    }
}

void PreviewWindow::changeEvent(QEvent *event)
{
    QWidget::changeEvent(event);
    if (event->type() == QEvent::WindowStateChange) {
        // No mouse pointer over the image while it fills the display.
        if (isFullScreen())
            setCursor(Qt::BlankCursor);
        else
            unsetCursor();
        emit fullScreenChanged(isFullScreen());
    }
}
