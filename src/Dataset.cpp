#include <src/Dataset.h>

#include <QDir>
#include <QImageReader>
#include <QRandomGenerator>

#include <algorithm>
#include <utility>

Dataset Dataset::load(const QString &rootDir, QStringList *skipped)
{
    Dataset dataset;
    dataset.m_rootDir = QDir(rootDir).absolutePath();

    QStringList nameFilters;
    const QList<QByteArray> formats = QImageReader::supportedImageFormats();
    for (const QByteArray &format : formats)
        nameFilters << QStringLiteral("*.") + QString::fromLatin1(format);

    const QDir root(dataset.m_rootDir);
    const QStringList subdirs = root.entryList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name);
    for (const QString &subdir : subdirs) {
        if (subdir == resultsDirName())
            continue;

        const QDir dir(root.filePath(subdir));
        const QStringList images = dir.entryList(nameFilters, QDir::Files, QDir::Name);
        if (images.size() != 2) {
            if (skipped)
                *skipped << QStringLiteral("%1 (%2 images, expected 2)").arg(subdir).arg(images.size());
            continue;
        }

        const QString first = dir.absoluteFilePath(images.at(0));
        const QString second = dir.absoluteFilePath(images.at(1));
        if (!QImageReader(first).canRead() || !QImageReader(second).canRead()) {
            if (skipped)
                *skipped << QStringLiteral("%1 (unreadable image)").arg(subdir);
            continue;
        }

        dataset.m_trials.push_back({subdir, first, second});
    }
    return dataset;
}

void Dataset::randomize()
{
    QRandomGenerator *rng = QRandomGenerator::global();
    std::shuffle(m_trials.begin(), m_trials.end(), *rng);
    for (Trial &trial : m_trials) {
        if (rng->bounded(2) == 1)
            std::swap(trial.leftImage, trial.rightImage);
    }
}
