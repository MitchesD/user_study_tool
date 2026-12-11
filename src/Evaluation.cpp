#include <src/Evaluation.h>

#include <src/Dataset.h>
#include <src/ResultsFormat.h>
#include <src/ResultsWriter.h>

#include <QDir>
#include <QFile>
#include <QMap>
#include <QSet>
#include <QVector>

#include <algorithm>
#include <cmath>
#include <tuple>

namespace {

// Splits one CSV line, honouring double-quoted fields with "" as an escaped quote.
QStringList parseCsvLine(const QString &line)
{
    QStringList fields;
    QString field;
    bool quoted = false;
    for (int i = 0; i < line.size(); ++i) {
        const QChar c = line.at(i);
        if (quoted) {
            if (c == QLatin1Char('"')) {
                if (i + 1 < line.size() && line.at(i + 1) == QLatin1Char('"')) {
                    field += c;
                    ++i;
                } else {
                    quoted = false;
                }
            } else {
                field += c;
            }
        } else if (c == QLatin1Char('"')) {
            quoted = true;
        } else if (c == QLatin1Char(',')) {
            fields << field;
            field.clear();
        } else {
            field += c;
        }
    }
    fields << field;
    return fields;
}

struct TrialKey {
    QString folder;
    QString imageA; // scores -1
    QString imageB; // scores +1
    bool operator<(const TrialKey &other) const
    {
        return std::tie(folder, imageA, imageB) < std::tie(other.folder, other.imageA, other.imageB);
    }
};

struct TrialData {
    QVector<int> scores; // -1, 0 or +1 per answer
    QVector<double> decisionTimes;
};

QString number(double value)
{
    return QString::number(value, 'f', 4);
}

// Two-sided exact sign test: probability, if A and B were equally likely, of a
// split at least as uneven as the observed one. Neutral answers are left out.
double signTestP(int countA, int countB)
{
    const int n = countA + countB;
    const int k = std::min(countA, countB);
    double tail = 0.0;
    for (int i = 0; i <= k; ++i) {
        const double logBinomial = std::lgamma(n + 1.0) - std::lgamma(i + 1.0) - std::lgamma(n - i + 1.0);
        tail += std::exp(logBinomial - n * std::log(2.0));
    }
    return std::min(1.0, 2.0 * tail);
}

}

bool Evaluation::run(const QString &datasetRoot, Summary *summary, QString *error)
{
    using namespace ResultsFormat;
    Summary result;
    const QDir root(datasetRoot);
    const QDir resultsDir(root.filePath(Dataset::resultsDirName()));

    QMap<TrialKey, TrialData> trials;
    QSet<QString> participants;

    const QStringList files = resultsDir.entryList({QStringLiteral("*.csv")}, QDir::Files, QDir::Name);
    for (const QString &fileName : files) {
        QFile file(resultsDir.filePath(fileName));
        if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
            result.filesSkipped << fileName;
            continue;
        }
        const QStringList lines = QString::fromUtf8(file.readAll()).split(QLatin1Char('\n'), Qt::SkipEmptyParts);

        // Columns are located by name; a file without them is not a results file.
        const QStringList header = lines.isEmpty() ? QStringList() : parseCsvLine(lines.first());
        const int colParticipant = header.indexOf(kParticipantId);
        const int colFolder = header.indexOf(kTrialFolder);
        const int colLeft = header.indexOf(kLeftImage);
        const int colRight = header.indexOf(kRightImage);
        const int colSide = header.indexOf(kChosenSide);
        const int colTime = header.indexOf(kDecisionTimeMs);
        const int lastNeeded = std::max({colParticipant, colFolder, colLeft, colRight, colSide, colTime});
        if (std::min({colParticipant, colFolder, colLeft, colRight, colSide, colTime}) < 0) {
            result.filesSkipped << fileName;
            continue;
        }
        ++result.filesRead;

        for (int i = 1; i < lines.size(); ++i) {
            const QStringList fields = parseCsvLine(lines.at(i));
            if (fields.size() <= lastNeeded)
                continue;
            const QString left = fields.at(colLeft);
            const QString right = fields.at(colRight);
            const QString side = fields.at(colSide);

            const bool leftIsA = left < right;
            int score = 0;
            if (side == kSideLeft) {
                score = leftIsA ? -1 : 1;
                ++result.choseLeft;
            } else if (side == kSideRight) {
                score = leftIsA ? 1 : -1;
                ++result.choseRight;
            } else if (side == kSideNeutral) {
                ++result.choseNeutral;
            } else {
                continue; // unknown answer
            }

            TrialData &data = trials[{fields.at(colFolder), leftIsA ? left : right, leftIsA ? right : left}];
            data.scores << score;
            bool timeOk = false;
            const double time = fields.at(colTime).toDouble(&timeOk);
            if (timeOk)
                data.decisionTimes << time;
            participants.insert(fields.at(colParticipant));
            ++result.answers;
        }
    }

    if (result.answers == 0) {
        if (error)
            *error = QStringLiteral("No answers were found in\n%1").arg(resultsDir.absolutePath());
        return false;
    }

    // Write to a temporary name first so a failure cannot leave a half-written evaluation.
    const QString outputPath = root.filePath(outputFileName());
    const QString tempPath = outputPath + QStringLiteral(".tmp");
    QFile::remove(tempPath);
    ResultsWriter writer;
    bool ok = writer.open(tempPath,
                          {QStringLiteral("trial_folder"), QStringLiteral("image_a_minus1"),
                           QStringLiteral("image_b_plus1"), QStringLiteral("n"), QStringLiteral("count_a"),
                           QStringLiteral("count_neutral"), QStringLiteral("count_b"), QStringLiteral("mean"),
                           QStringLiteral("std_dev"), QStringLiteral("std_error"), QStringLiteral("median"),
                           QStringLiteral("sign_test_p"), QStringLiteral("mean_decision_time_ms")});

    for (auto it = trials.cbegin(); ok && it != trials.cend(); ++it) {
        QVector<int> scores = it.value().scores;
        const int n = scores.size();
        const int countA = scores.count(-1);
        const int countB = scores.count(1);

        double sum = 0.0;
        for (int score : scores)
            sum += score;
        const double mean = sum / n;

        // Sample standard deviation (n - 1); undefined for a single answer.
        QString stdDev, stdError;
        if (n > 1) {
            double squares = 0.0;
            for (int score : scores)
                squares += (score - mean) * (score - mean);
            const double sd = std::sqrt(squares / (n - 1));
            stdDev = number(sd);
            stdError = number(sd / std::sqrt(double(n)));
        }

        std::sort(scores.begin(), scores.end());
        const double median = n % 2 ? scores.at(n / 2) : (scores.at(n / 2 - 1) + scores.at(n / 2)) / 2.0;

        const QVector<double> &times = it.value().decisionTimes;
        QString meanTime;
        if (!times.isEmpty()) {
            double total = 0.0;
            for (double time : times)
                total += time;
            meanTime = QString::number(total / times.size(), 'f', 1);
        }

        ok = writer.appendRow({it.key().folder, it.key().imageA, it.key().imageB, QString::number(n),
                               QString::number(countA), QString::number(n - countA - countB),
                               QString::number(countB), number(mean), stdDev, stdError, number(median),
                               countA + countB > 0 ? number(signTestP(countA, countB)) : QString(), meanTime});
    }
    const QString writeError = writer.errorString();
    writer.close();

    if (ok) {
        QFile::remove(outputPath);
        ok = QFile::rename(tempPath, outputPath);
    }
    if (!ok) {
        QFile::remove(tempPath);
        if (error)
            *error = QStringLiteral("Cannot write\n%1\n%2").arg(outputPath, writeError);
        return false;
    }

    result.outputPath = outputPath;
    result.participants = participants.size();
    result.trials = trials.size();
    if (summary)
        *summary = result;
    return true;
}
