#include <src/Theme.h>

#include <QApplication>
#include <QPalette>
#include <QSettings>
#include <QStyle>
#include <QStyleFactory>
#include <QStyleHints>

namespace {
const QString kDarkKey = QStringLiteral("darkMode");

struct Colors {
    QColor window, base, button, text, disabledText, highlight, highlightedText;
    QColor light, midlight, mid, dark, disabledHighlight;
};

// Both palettes are spelled out in full. Fusion's own "standard" palette is
// not used because it follows the desktop's colour scheme, which would make
// light mode come out dark on a dark desktop.
const Colors kLight{QColor(239, 239, 239), QColor(255, 255, 255), QColor(239, 239, 239), QColor(0, 0, 0),
                    QColor(160, 160, 160), QColor(48, 140, 198),  QColor(255, 255, 255),
                    QColor(255, 255, 255), QColor(247, 247, 247), QColor(184, 184, 184),
                    QColor(159, 159, 159), QColor(190, 190, 190)};
const Colors kDark{QColor(45, 45, 48),    QColor(30, 30, 32),    QColor(60, 60, 64), QColor(225, 225, 225),
                   QColor(125, 125, 125), QColor(46, 160, 255),  QColor(0, 0, 0),
                   QColor(78, 78, 83),    QColor(69, 69, 74),    QColor(40, 40, 42),
                   QColor(28, 28, 30),    QColor(80, 80, 84)};

QPalette makePalette(const Colors &c)
{
    QPalette palette;
    palette.setColor(QPalette::Window, c.window);
    palette.setColor(QPalette::WindowText, c.text);
    palette.setColor(QPalette::Base, c.base);
    palette.setColor(QPalette::AlternateBase, c.window);
    palette.setColor(QPalette::Text, c.text);
    palette.setColor(QPalette::Button, c.button);
    palette.setColor(QPalette::ButtonText, c.text);
    palette.setColor(QPalette::BrightText, Qt::white);
    palette.setColor(QPalette::ToolTipBase, c.base);
    palette.setColor(QPalette::ToolTipText, c.text);
    palette.setColor(QPalette::PlaceholderText, c.disabledText);
    palette.setColor(QPalette::Highlight, c.highlight);
    palette.setColor(QPalette::HighlightedText, c.highlightedText);
    palette.setColor(QPalette::Link, c.highlight);
    // Shades the Fusion style uses for frames and bevels.
    palette.setColor(QPalette::Light, c.light);
    palette.setColor(QPalette::Midlight, c.midlight);
    palette.setColor(QPalette::Mid, c.mid);
    palette.setColor(QPalette::Dark, c.dark);
    palette.setColor(QPalette::Shadow, Qt::black);

    for (QPalette::ColorRole role : {QPalette::WindowText, QPalette::Text, QPalette::ButtonText})
        palette.setColor(QPalette::Disabled, role, c.disabledText);
    palette.setColor(QPalette::Disabled, QPalette::Highlight, c.disabledHighlight);
    return palette;
}
}

void Theme::setDark(bool dark)
{
    // Fusion draws everything from the palette, so both schemes look the same
    // on every desktop regardless of the system theme.
    if (!qApp->style() || qApp->style()->name().compare(QLatin1String("fusion"), Qt::CaseInsensitive) != 0)
        QApplication::setStyle(QStyleFactory::create(QStringLiteral("Fusion")));

    // Tell the platform too, so parts Qt does not paint from the palette
    // (such as window title bars it draws itself) match.
    QGuiApplication::styleHints()->setColorScheme(dark ? Qt::ColorScheme::Dark : Qt::ColorScheme::Light);
    QApplication::setPalette(makePalette(dark ? kDark : kLight));
    QSettings().setValue(kDarkKey, dark);
}

bool Theme::savedIsDark()
{
    return QSettings().value(kDarkKey, false).toBool();
}
