#ifndef USER_STUDY_TOOL_EVALUATION_H
#define USER_STUDY_TOOL_EVALUATION_H

#include <QString>
#include <QStringList>

// Aggregates all per-participant results of a dataset into statistics.
//
// Every trial compares the new method against an old one. The new method's
// image is the one whose file name contains "ours" (case-insensitive).
// Answers are scored by image, not by screen side (which is randomised):
//   chose "ours" = +1, no preference = 0, chose the other image = -1.
// A positive mean therefore means the new method was preferred.
namespace Evaluation {

struct Summary {
    QStringList outputPaths;
    int filesRead = 0;
    QStringList filesSkipped; // files in the results folder that are not results files
    int participants = 0;
    int trials = 0;
    int answers = 0;
    // Answers left out because the trial did not have exactly one "ours" image.
    int unscorableAnswers = 0;
    QStringList unscorableTrials;

    int choseOurs = 0;
    int choseOther = 0;
    int choseNeutral = 0;

    // Overall preference, with each participant's mean score as one observation.
    double meanParticipantScore = 0.0;
    bool hasInterval = false; // needs at least two participants
    double ciLow = 0.0;       // 95% bootstrap interval of the mean
    double ciHigh = 0.0;
    bool hasWilcoxon = false; // needs at least one participant with a non-zero mean
    double wilcoxonP = 1.0;

    // Screen-side totals over all answers, to spot a position bias.
    int choseLeft = 0;
    int choseRight = 0;
    double positionBiasP = 1.0;
};

// Marker that identifies the new method's image within a trial.
inline QString oursMarker() { return QStringLiteral("ours"); }

// Files written into the dataset root. They live outside the results folder,
// so they are never read back as input.
inline QString trialsFileName() { return QStringLiteral("evaluation.csv"); }
inline QString participantsFileName() { return QStringLiteral("evaluation_participants.csv"); }
inline QString summaryFileName() { return QStringLiteral("evaluation_summary.csv"); }

// Reads <datasetRoot>/results/*.csv and writes the three evaluation files,
// replacing previous ones. Returns false and sets *error on failure.
bool run(const QString &datasetRoot, Summary *summary, QString *error);

}

#endif // USER_STUDY_TOOL_EVALUATION_H
