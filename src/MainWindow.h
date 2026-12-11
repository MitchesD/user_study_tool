#ifndef USER_STUDY_TOOL_MAIN_WINDOW_H
#define USER_STUDY_TOOL_MAIN_WINDOW_H

#include <src/Dataset.h>
#include <src/Participant.h>
#include <src/ResultsWriter.h>

#include <QElapsedTimer>
#include <QMainWindow>
#include <QPixmap>

class ImagePanel;
class PreviewWindow;
class QLabel;
class QMenu;
class QPushButton;
class QStackedWidget;
class ToggleSwitch;

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

    // Loads the dataset, reports problems and asks for a new participant.
    void openDataset(const QString &dir);

    // Non-interactive building blocks (also used by openDataset).
    bool loadDataset(const QString &dir, QStringList *skipped = nullptr);
    bool startSession(const Participant &participant, QString *error = nullptr);

    PreviewWindow *previewWindow() const { return m_preview; }

protected:
    void closeEvent(QCloseEvent *event) override;

private:
    enum class Side { None, Left, Right, Neutral };

    void openDatasetDialog();
    void newParticipantDialog();
    void openRecentDataset(const QString &dir);
    QStringList recentDatasets() const;
    void setRecentDatasets(const QStringList &dirs);
    void addRecentDataset(const QString &dir);
    void rebuildRecentMenu();
    void select(Side side);
    void nextTrial();
    void finishEarly();
    void evaluateResults();
    void togglePreviewFullScreen();
    void setDarkMode(bool dark);
    bool recordChoice();

    void showTrial();
    void showFinished();
    void showMessage(const QString &text);
    void updateControls();
    bool sessionInProgress() const;
    bool confirmAbandonSession();

    ImagePanel *m_left;
    ImagePanel *m_right;
    PreviewWindow *m_preview;
    QStackedWidget *m_stack;
    QLabel *m_message;
    QLabel *m_status;
    QPushButton *m_openButton;
    QPushButton *m_recentButton;
    QMenu *m_recentMenu;
    QPushButton *m_participantButton;
    QPushButton *m_evaluateButton;
    QPushButton *m_fullScreenButton;
    ToggleSwitch *m_themeSwitch;
    QPushButton *m_nextButton;
    QPushButton *m_finishButton;
    QPushButton *m_neutralButton;

    Dataset m_dataset;
    Participant m_participant;
    ResultsWriter m_results;
    QPixmap m_leftPixmap;
    QPixmap m_rightPixmap;
    QElapsedTimer m_trialTimer;
    qint64 m_decisionMs = 0;   // time from trial shown to the latest selection
    int m_index = -1;          // current trial, -1 when no session is running
    Side m_selected = Side::None;
    Side m_lastImageSide = Side::None; // side to return to with Up from neutral
};

#endif // USER_STUDY_TOOL_MAIN_WINDOW_H
