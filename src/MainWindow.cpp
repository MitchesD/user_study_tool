#include <src/MainWindow.h>

#include <src/Evaluation.h>
#include <src/ImagePanel.h>
#include <src/ParticipantDialog.h>
#include <src/PreviewWindow.h>
#include <src/ResultsFormat.h>
#include <src/Theme.h>
#include <src/ToggleSwitch.h>

#include <QCloseEvent>
#include <QDateTime>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QImageReader>
#include <QLabel>
#include <QMenu>
#include <QMessageBox>
#include <QPushButton>
#include <QScreen>
#include <QSettings>
#include <QShortcut>
#include <QStackedWidget>
#include <QStatusBar>
#include <QVBoxLayout>

namespace {
const int kMaxRecentDatasets = 10;
const QString kRecentKey = QStringLiteral("recentDatasets");

QPixmap loadPixmap(const QString &path)
{
    QImageReader reader(path);
    reader.setAutoTransform(true); // honour EXIF orientation
    return QPixmap::fromImage(reader.read());
}
}

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent)
{
    setWindowTitle(tr("User study"));

    m_openButton = new QPushButton(tr("Open dataset…"), this);
    m_openButton->setObjectName(QStringLiteral("openButton"));
    m_recentButton = new QPushButton(tr("Recent"), this);
    m_recentButton->setObjectName(QStringLiteral("recentButton"));
    m_recentMenu = new QMenu(this);
    m_recentButton->setMenu(m_recentMenu);
    m_participantButton = new QPushButton(tr("New participant…"), this);
    m_participantButton->setObjectName(QStringLiteral("participantButton"));
    m_evaluateButton = new QPushButton(tr("Evaluate results"), this);
    m_evaluateButton->setObjectName(QStringLiteral("evaluateButton"));
    m_fullScreenButton = new QPushButton(tr("Fullscreen preview"), this);
    m_fullScreenButton->setObjectName(QStringLiteral("fullScreenButton"));
    m_themeSwitch = new ToggleSwitch(tr("Dark mode"), this);
    m_themeSwitch->setObjectName(QStringLiteral("themeSwitch"));
    m_themeSwitch->setFocusPolicy(Qt::NoFocus);
    m_nextButton = new QPushButton(tr("Next"), this);
    m_nextButton->setObjectName(QStringLiteral("nextButton"));
    m_finishButton = new QPushButton(tr("Finish now"), this);
    m_finishButton->setObjectName(QStringLiteral("finishButton"));
    // Keep keyboard focus off the buttons so Space/Enter only act via the shortcuts below.
    for (QPushButton *button : {m_openButton, m_recentButton, m_participantButton, m_evaluateButton,
                                m_fullScreenButton, m_nextButton, m_finishButton})
        button->setFocusPolicy(Qt::NoFocus);

    m_status = new QLabel(this);

    m_left = new ImagePanel(this);
    m_left->setObjectName(QStringLiteral("leftPanel"));
    m_right = new ImagePanel(this);
    m_right->setObjectName(QStringLiteral("rightPanel"));

    // Third option, below the two images. Styled to match the image panels:
    // dark box, blue border when selected.
    m_neutralButton = new QPushButton(tr("No preference"), this);
    m_neutralButton->setObjectName(QStringLiteral("neutralButton"));
    m_neutralButton->setCheckable(true);
    m_neutralButton->setFocusPolicy(Qt::NoFocus);
    m_neutralButton->setCursor(Qt::PointingHandCursor);
    m_neutralButton->setFixedSize(280, 52);
    m_neutralButton->setStyleSheet(QStringLiteral(
        "QPushButton { background: rgb(30,30,30); color: white; border: 6px solid rgb(30,30,30);"
        " font-size: 15pt; }"
        "QPushButton:hover { background: rgb(55,55,55); border-color: rgb(55,55,55); }"
        "QPushButton:checked { border-color: rgb(46,160,255); }"));

    auto *panelsRow = new QHBoxLayout;
    panelsRow->addWidget(m_left, 1);
    panelsRow->addWidget(m_right, 1);

    auto *images = new QWidget(this);
    auto *imagesLayout = new QVBoxLayout(images);
    imagesLayout->setContentsMargins(0, 0, 0, 0);
    imagesLayout->addLayout(panelsRow, 1);
    imagesLayout->addWidget(m_neutralButton, 0, Qt::AlignHCenter);

    m_message = new QLabel(this);
    m_message->setAlignment(Qt::AlignCenter);
    m_message->setWordWrap(true);
    QFont messageFont = m_message->font();
    messageFont.setPointSizeF(messageFont.pointSizeF() * 1.6);
    m_message->setFont(messageFont);

    m_stack = new QStackedWidget(this);
    m_stack->addWidget(m_message);
    m_stack->addWidget(images);

    auto *topRow = new QHBoxLayout;
    topRow->addWidget(m_openButton);
    topRow->addWidget(m_recentButton);
    topRow->addWidget(m_participantButton);
    topRow->addWidget(m_evaluateButton);
    topRow->addWidget(m_fullScreenButton);
    topRow->addSpacing(8);
    topRow->addWidget(m_themeSwitch);
    topRow->addStretch(1);
    topRow->addWidget(m_status);

    auto *bottomRow = new QHBoxLayout;
    bottomRow->addWidget(m_finishButton);
    bottomRow->addStretch(1);
    bottomRow->addWidget(m_nextButton);

    auto *central = new QWidget(this);
    auto *layout = new QVBoxLayout(central);
    layout->addLayout(topRow);
    layout->addWidget(m_stack, 1);
    layout->addLayout(bottomRow);
    setCentralWidget(central);
    resize(1200, 720);

    m_preview = new PreviewWindow;
    m_preview->show();

    connect(m_openButton, &QPushButton::clicked, this, &MainWindow::openDatasetDialog);
    connect(m_participantButton, &QPushButton::clicked, this, &MainWindow::newParticipantDialog);
    connect(m_nextButton, &QPushButton::clicked, this, &MainWindow::nextTrial);
    connect(m_finishButton, &QPushButton::clicked, this, &MainWindow::finishEarly);
    connect(m_evaluateButton, &QPushButton::clicked, this, &MainWindow::evaluateResults);
    connect(m_fullScreenButton, &QPushButton::clicked, this, &MainWindow::togglePreviewFullScreen);
    connect(m_themeSwitch, &ToggleSwitch::toggled, this, &MainWindow::setDarkMode);
    connect(m_preview, &PreviewWindow::fullScreenChanged, this, [this](bool fullScreen) {
        m_fullScreenButton->setText(fullScreen ? tr("Exit fullscreen") : tr("Fullscreen preview"));
    });
    connect(m_left, &ImagePanel::clicked, this, [this] { select(Side::Left); });
    connect(m_right, &ImagePanel::clicked, this, [this] { select(Side::Right); });
    connect(m_neutralButton, &QPushButton::clicked, this, [this] { select(Side::Neutral); });

    auto addShortcut = [this](const QKeySequence &keys, auto slot) {
        connect(new QShortcut(keys, this), &QShortcut::activated, this, slot);
    };
    addShortcut(Qt::Key_Left, [this] { select(Side::Left); });
    addShortcut(Qt::Key_Right, [this] { select(Side::Right); });
    addShortcut(Qt::Key_Down, [this] { select(Side::Neutral); });
    // Up leaves neutral and returns to the image that was selected before it.
    addShortcut(Qt::Key_Up, [this] {
        if (m_selected == Side::Neutral && m_lastImageSide != Side::None)
            select(m_lastImageSide);
    });
    addShortcut(Qt::Key_Return, [this] { nextTrial(); });
    addShortcut(Qt::Key_Enter, [this] { nextTrial(); });
    addShortcut(Qt::Key_Space, [this] { nextTrial(); });
    addShortcut(Qt::Key_F11, [this] { togglePreviewFullScreen(); });

    setDarkMode(Theme::savedIsDark());
    rebuildRecentMenu();
    showMessage(tr("Open a dataset to begin."));
}

MainWindow::~MainWindow()
{
    delete m_preview;
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    if (!confirmAbandonSession()) {
        event->ignore();
        return;
    }
    m_preview->close();
    event->accept();
}

bool MainWindow::sessionInProgress() const
{
    return m_index >= 0 && m_index < m_dataset.size();
}

bool MainWindow::confirmAbandonSession()
{
    if (!sessionInProgress())
        return true;
    const auto answer = QMessageBox::question(
        this, tr("Session in progress"),
        tr("The current participant has not finished. Abandon this session?\n"
           "Answers given so far stay in the results file."));
    return answer == QMessageBox::Yes;
}

void MainWindow::openDatasetDialog()
{
    if (!confirmAbandonSession())
        return;
    // Start where the experimenter last worked.
    QString startDir = m_dataset.rootDir();
    if (startDir.isEmpty())
        startDir = recentDatasets().value(0);
    const QString dir = QFileDialog::getExistingDirectory(this, tr("Open dataset"), startDir);
    if (!dir.isEmpty())
        openDataset(dir);
}

void MainWindow::openRecentDataset(const QString &dir)
{
    if (!QDir(dir).exists()) {
        QMessageBox::warning(this, tr("Open dataset"),
                             tr("The folder no longer exists and was removed from the list:\n%1").arg(dir));
        QStringList dirs = recentDatasets();
        dirs.removeAll(dir);
        setRecentDatasets(dirs);
        return;
    }
    if (confirmAbandonSession())
        openDataset(dir);
}

QStringList MainWindow::recentDatasets() const
{
    return QSettings().value(kRecentKey).toStringList();
}

void MainWindow::setRecentDatasets(const QStringList &dirs)
{
    QSettings().setValue(kRecentKey, dirs);
    rebuildRecentMenu();
}

// Moves dir to the top of the list, keeping at most kMaxRecentDatasets entries.
void MainWindow::addRecentDataset(const QString &dir)
{
    QStringList dirs = recentDatasets();
    dirs.removeAll(dir);
    dirs.prepend(dir);
    while (dirs.size() > kMaxRecentDatasets)
        dirs.removeLast();
    setRecentDatasets(dirs);
}

void MainWindow::rebuildRecentMenu()
{
    const QStringList dirs = recentDatasets();
    m_recentMenu->clear();
    for (const QString &dir : dirs) {
        // "&&" keeps a literal ampersand from being read as a mnemonic.
        QAction *action = m_recentMenu->addAction(QString(dir).replace(QLatin1Char('&'), QLatin1String("&&")));
        connect(action, &QAction::triggered, this, [this, dir] { openRecentDataset(dir); });
    }
    m_recentMenu->addSeparator();
    connect(m_recentMenu->addAction(tr("Clear list")), &QAction::triggered, this,
            [this] { setRecentDatasets({}); });
    m_recentButton->setEnabled(!dirs.isEmpty());
}

void MainWindow::openDataset(const QString &dir)
{
    QStringList skipped;
    if (!loadDataset(dir, &skipped)) {
        QString text = tr("No subfolder with exactly two images was found in\n%1").arg(dir);
        if (!skipped.isEmpty())
            text += tr("\n\nSkipped:\n") + skipped.join(QLatin1Char('\n'));
        QMessageBox::warning(this, tr("Open dataset"), text);
        return;
    }
    if (!skipped.isEmpty()) {
        QMessageBox::warning(this, tr("Open dataset"),
                             tr("%n subfolder(s) were skipped:\n", nullptr, skipped.size())
                                 + skipped.join(QLatin1Char('\n')));
    }
    newParticipantDialog();
}

bool MainWindow::loadDataset(const QString &dir, QStringList *skipped)
{
    Dataset dataset = Dataset::load(dir, skipped);
    if (dataset.isEmpty())
        return false;

    m_dataset = dataset;
    addRecentDataset(m_dataset.rootDir());
    m_results.close();
    m_index = -1;
    showMessage(tr("Dataset loaded: %n trial(s).\nStart a new participant to begin.", nullptr,
                   m_dataset.size()));
    return true;
}

void MainWindow::newParticipantDialog()
{
    if (m_dataset.isEmpty() || !confirmAbandonSession())
        return;
    ParticipantDialog dialog(this);
    if (dialog.exec() != QDialog::Accepted)
        return;
    QString error;
    if (!startSession(dialog.participant(), &error))
        QMessageBox::critical(this, tr("New participant"), error);
}

bool MainWindow::startSession(const Participant &participant, QString *error)
{
    if (m_dataset.isEmpty()) {
        if (error)
            *error = tr("No dataset is loaded.");
        return false;
    }

    QDir resultsDir(QDir(m_dataset.rootDir()).filePath(Dataset::resultsDirName()));
    const QString path = resultsDir.filePath(participant.id + QStringLiteral(".csv"));
    if (!resultsDir.mkpath(QStringLiteral(".")) || !m_results.open(path, ResultsFormat::header())) {
        if (error)
            *error = tr("Cannot create the results file\n%1\n%2").arg(path, m_results.errorString());
        return false;
    }

    m_participant = participant;
    m_dataset.randomize();
    m_index = 0;
    showTrial();
    return true;
}

void MainWindow::showTrial()
{
    const Trial &trial = m_dataset.trials().at(m_index);
    m_leftPixmap = loadPixmap(trial.leftImage);
    m_rightPixmap = loadPixmap(trial.rightImage);

    m_selected = Side::None;
    m_lastImageSide = Side::None;
    m_neutralButton->setChecked(false);
    m_left->setImage(m_leftPixmap);
    m_right->setImage(m_rightPixmap);
    m_left->setSelected(false);
    m_right->setSelected(false);
    m_preview->clear();
    m_stack->setCurrentIndex(1);

    // File and folder names are deliberately not shown to the participant.
    m_status->setText(tr("Participant %1  ·  Trial %2 / %3")
                          .arg(m_participant.id)
                          .arg(m_index + 1)
                          .arg(m_dataset.size()));
    statusBar()->clearMessage();
    updateControls();
    m_trialTimer.start();
}

void MainWindow::select(Side side)
{
    if (!sessionInProgress())
        return;
    m_selected = side;
    m_decisionMs = m_trialTimer.elapsed();
    m_left->setSelected(side == Side::Left);
    m_right->setSelected(side == Side::Right);
    // Set explicitly: a click on the checkable button would otherwise toggle it off.
    m_neutralButton->setChecked(side == Side::Neutral);
    if (side == Side::Neutral) {
        m_preview->clear();
    } else {
        m_lastImageSide = side;
        m_preview->showImage(side == Side::Left ? m_leftPixmap : m_rightPixmap);
        if (!m_preview->isVisible())
            m_preview->show();
    }
    updateControls();
}

// Writes the current selection to the results file. The choice becomes final
// only here, when the participant moves on.
bool MainWindow::recordChoice()
{
    const Trial &trial = m_dataset.trials().at(m_index);
    QString chosenImage; // stays empty for neutral
    QString chosenSide = ResultsFormat::kSideNeutral;
    if (m_selected == Side::Left) {
        chosenImage = QFileInfo(trial.leftImage).fileName();
        chosenSide = ResultsFormat::kSideLeft;
    } else if (m_selected == Side::Right) {
        chosenImage = QFileInfo(trial.rightImage).fileName();
        chosenSide = ResultsFormat::kSideRight;
    }
    const QStringList row{
        m_participant.id,
        m_participant.gender,
        QString::number(m_participant.age),
        QString::number(m_index + 1),
        trial.name,
        QFileInfo(trial.leftImage).fileName(),
        QFileInfo(trial.rightImage).fileName(),
        chosenImage,
        chosenSide,
        QString::number(m_decisionMs),
        QDateTime::currentDateTime().toString(Qt::ISODateWithMs)};
    if (m_results.appendRow(row))
        return true;
    QMessageBox::critical(this, tr("Next"),
                          tr("Cannot write to the results file\n%1\n%2")
                              .arg(m_results.path(), m_results.errorString()));
    return false;
}

void MainWindow::nextTrial()
{
    if (!sessionInProgress() || m_selected == Side::None || !recordChoice())
        return;
    ++m_index;
    if (m_index < m_dataset.size())
        showTrial();
    else
        showFinished();
}

// Ends the study before all trials are done. Answers already given with Next
// stay in the results file; the trial on screen is not recorded.
void MainWindow::finishEarly()
{
    if (!sessionInProgress())
        return;
    const auto answer = QMessageBox::question(
        this, tr("Finish now"),
        tr("Finish the study now?\n%1 of %2 trials have been answered.")
            .arg(m_index)
            .arg(m_dataset.size()));
    if (answer != QMessageBox::Yes)
        return;
    m_index = m_dataset.size(); // marks the session as no longer in progress
    showFinished();
}

void MainWindow::evaluateResults()
{
    if (m_dataset.isEmpty())
        return;
    Evaluation::Summary summary;
    QString error;
    if (!Evaluation::run(m_dataset.rootDir(), &summary, &error)) {
        QMessageBox::warning(this, tr("Evaluate results"), error);
        return;
    }
    QString text = tr("Evaluated %1 answers from %2 participant(s) over %3 trial(s).\n"
                      "Chose ours %4, other %5, no preference %6.\n\n")
                       .arg(summary.answers)
                       .arg(summary.participants)
                       .arg(summary.trials)
                       .arg(summary.choseOurs)
                       .arg(summary.choseOther)
                       .arg(summary.choseNeutral);

    // Headline: is the new method preferred overall? (+1 = always ours, -1 = always other)
    text += tr("Mean participant score: %1").arg(summary.meanParticipantScore, 0, 'f', 3, QLatin1Char(' '));
    if (summary.hasInterval)
        text += tr("  (95% CI %1 to %2)").arg(summary.ciLow, 0, 'f', 3).arg(summary.ciHigh, 0, 'f', 3);
    if (summary.hasWilcoxon)
        text += tr("\nWilcoxon signed-rank test: p = %1").arg(summary.wilcoxonP, 0, 'f', 4);
    text += tr("\n\nChosen on screen: left %1, right %2 (position bias p = %3).")
                .arg(summary.choseLeft)
                .arg(summary.choseRight)
                .arg(summary.positionBiasP, 0, 'f', 4);

    if (summary.unscorableAnswers > 0) {
        text += tr("\n\n%1 answer(s) were left out: these trials do not have exactly one image with "
                   "\"%2\" in its file name:\n%3")
                    .arg(summary.unscorableAnswers)
                    .arg(Evaluation::oursMarker(), summary.unscorableTrials.join(QLatin1String(", ")));
    }
    if (!summary.filesSkipped.isEmpty())
        text += tr("\n\nIgnored files in the results folder:\n") + summary.filesSkipped.join(QLatin1Char('\n'));
    text += tr("\n\nSaved to\n") + summary.outputPaths.join(QLatin1Char('\n'));
    QMessageBox::information(this, tr("Evaluate results"), text);
}

// Puts the preview window into borderless fullscreen, or takes it back out.
// With several displays connected, a menu asks which one to use.
void MainWindow::togglePreviewFullScreen()
{
    if (m_preview->isFullScreen()) {
        m_preview->exitFullScreen();
        return;
    }

    const QList<QScreen *> screens = QGuiApplication::screens();
    QScreen *target = nullptr;
    if (screens.size() > 1) {
        QMenu menu(this);
        for (QScreen *candidate : screens) {
            QString label = tr("%1  (%2 × %3)")
                                .arg(candidate->name())
                                .arg(candidate->size().width())
                                .arg(candidate->size().height());
            if (candidate == screen())
                label += tr("  – this display");
            menu.addAction(label)->setData(QVariant::fromValue(candidate));
        }
        const QAction *chosen = menu.exec(m_fullScreenButton->mapToGlobal(QPoint(0, m_fullScreenButton->height())));
        if (!chosen)
            return;
        target = chosen->data().value<QScreen *>();
    }
    m_preview->show();
    m_preview->enterFullScreen(target);
}

void MainWindow::setDarkMode(bool dark)
{
    Theme::setDark(dark);
    // Keep the switch in step when called directly (at startup).
    const QSignalBlocker blocker(m_themeSwitch);
    m_themeSwitch->setChecked(dark);
}

void MainWindow::showFinished()
{
    const QString path = m_results.path();
    m_results.close();
    showMessage(tr("The study is finished.\nThank you!"));
    m_status->setText(tr("Participant %1  ·  finished").arg(m_participant.id));
    statusBar()->showMessage(tr("Results saved to %1").arg(path));
}

void MainWindow::showMessage(const QString &text)
{
    m_leftPixmap = QPixmap();
    m_rightPixmap = QPixmap();
    m_left->clear();
    m_right->clear();
    m_left->setSelected(false);
    m_right->setSelected(false);
    m_preview->clear();
    m_selected = Side::None;
    m_lastImageSide = Side::None;
    m_neutralButton->setChecked(false);
    m_message->setText(text);
    m_stack->setCurrentIndex(0);
    m_status->clear();
    statusBar()->clearMessage();
    updateControls();
}

void MainWindow::updateControls()
{
    const bool running = sessionInProgress();
    m_participantButton->setEnabled(!m_dataset.isEmpty());
    m_evaluateButton->setEnabled(!m_dataset.isEmpty());
    m_nextButton->setEnabled(running && m_selected != Side::None);
    m_finishButton->setEnabled(running);
    m_nextButton->setText(running && m_index == m_dataset.size() - 1 ? tr("Finish") : tr("Next"));
    m_left->setInteractive(running);
    m_right->setInteractive(running);
}
