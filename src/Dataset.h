#ifndef USER_STUDY_TOOL_DATASET_H
#define USER_STUDY_TOOL_DATASET_H

#include <QString>
#include <QStringList>
#include <QVector>

// One comparison: a subfolder holding exactly two images.
struct Trial {
    QString name;       // subfolder name
    QString leftImage;  // absolute path
    QString rightImage; // absolute path
};

class Dataset {
public:
    // Name of the subfolder (inside the dataset root) where results are stored.
    // It is ignored when scanning for trials.
    static QString resultsDirName() { return QStringLiteral("results"); }

    // Scans the immediate subfolders of rootDir. Subfolders that do not hold
    // exactly two readable images are described in *skipped.
    static Dataset load(const QString &rootDir, QStringList *skipped = nullptr);

    // Shuffles the trial order and randomly swaps left/right within each trial.
    void randomize();

    const QString &rootDir() const { return m_rootDir; }
    const QVector<Trial> &trials() const { return m_trials; }
    int size() const { return m_trials.size(); }
    bool isEmpty() const { return m_trials.isEmpty(); }

private:
    QString m_rootDir;
    QVector<Trial> m_trials;
};

#endif // USER_STUDY_TOOL_DATASET_H
