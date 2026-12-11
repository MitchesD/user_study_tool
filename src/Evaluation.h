#ifndef USER_STUDY_TOOL_EVALUATION_H
#define USER_STUDY_TOOL_EVALUATION_H

#include <QString>
#include <QStringList>

// Aggregates all per-participant results of a dataset into per-trial statistics.
//
// Left/right placement is randomised for every participant, so answers are
// scored by image, not by screen side: within a trial the image whose file
// name sorts first is "A" and scores -1, the other is "B" and scores +1,
// "no preference" scores 0.
namespace Evaluation {

struct Summary {
    QString outputPath;
    int filesRead = 0;
    QStringList filesSkipped; // files in the results folder that are not results files
    int participants = 0;
    int trials = 0;
    int answers = 0;
    // Screen-side totals over all answers, useful to spot a position bias.
    int choseLeft = 0;
    int choseRight = 0;
    int choseNeutral = 0;
};

// File written into the dataset root. It lives outside the results folder, so
// it is never read back as input.
inline QString outputFileName() { return QStringLiteral("evaluation.csv"); }

// Reads <datasetRoot>/results/*.csv and writes <datasetRoot>/evaluation.csv,
// replacing a previous evaluation. Returns false and sets *error on failure.
bool run(const QString &datasetRoot, Summary *summary, QString *error);

}

#endif // USER_STUDY_TOOL_EVALUATION_H
