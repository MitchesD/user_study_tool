#ifndef USER_STUDY_TOOL_RESULTS_FORMAT_H
#define USER_STUDY_TOOL_RESULTS_FORMAT_H

#include <QString>
#include <QStringList>

// Column names of the per-participant results files, shared by the code that
// writes them (MainWindow) and the code that reads them back (Evaluation).
namespace ResultsFormat {
inline const QString kParticipantId = QStringLiteral("participant_id");
inline const QString kGender = QStringLiteral("gender");
inline const QString kAge = QStringLiteral("age");
inline const QString kTrialIndex = QStringLiteral("trial_index");
inline const QString kTrialFolder = QStringLiteral("trial_folder");
inline const QString kLeftImage = QStringLiteral("left_image");
inline const QString kRightImage = QStringLiteral("right_image");
inline const QString kChosenImage = QStringLiteral("chosen_image");
inline const QString kChosenSide = QStringLiteral("chosen_side");
inline const QString kDecisionTimeMs = QStringLiteral("decision_time_ms");
inline const QString kTimestamp = QStringLiteral("timestamp");

inline const QString kSideLeft = QStringLiteral("left");
inline const QString kSideRight = QStringLiteral("right");
inline const QString kSideNeutral = QStringLiteral("neutral");

inline QStringList header()
{
    return {kParticipantId, kGender,     kAge,         kTrialIndex, kTrialFolder,    kLeftImage,
            kRightImage,    kChosenImage, kChosenSide, kDecisionTimeMs, kTimestamp};
}
}

#endif // USER_STUDY_TOOL_RESULTS_FORMAT_H
