#include <src/MainWindow.h>

#include <QApplication>
#include <QTimer>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    // Organization and application name decide where QSettings stores the recent-datasets list.
    QApplication::setOrganizationName(QStringLiteral("user_study_tool"));
    QApplication::setApplicationName(QStringLiteral("user_study_tool"));

    MainWindow window;
    window.show();

    // Optional: dataset folder as the first command-line argument.
    const QStringList args = QApplication::arguments();
    if (args.size() > 1) {
        const QString dir = args.at(1);
        QTimer::singleShot(0, &window, [&window, dir] { window.openDataset(dir); });
    }

    return QApplication::exec();
}
