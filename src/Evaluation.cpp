#include <src/Evaluation.h>

#include <src/Dataset.h>
#include <src/ResultsFormat.h>
#include <src/ResultsWriter.h>

#include <QDir>
#include <QFile>
#include <QMap>
#include <QVector>

#include <algorithm>
#include <cmath>
#include <random>
#include <tuple>

namespace {

// ---------------------------------------------------------------- CSV input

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

// --------------------------------------------------------------- statistics

QString number(double value, int decimals = 4)
{
    return QString::number(value, 'f', decimals);
}

double mean(const QVector<double> &values)
{
    double sum = 0.0;
    for (double value : values)
        sum += value;
    return sum / values.size();
}

// Sample standard deviation (n - 1). Needs at least two values.
double stdDev(const QVector<double> &values)
{
    const double m = mean(values);
    double squares = 0.0;
    for (double value : values)
        squares += (value - m) * (value - m);
    return std::sqrt(squares / (values.size() - 1));
}

double median(QVector<double> values)
{
    std::sort(values.begin(), values.end());
    const int n = values.size();
    return n % 2 ? values.at(n / 2) : (values.at(n / 2 - 1) + values.at(n / 2)) / 2.0;
}

// Two-sided exact binomial test against 50:50 (the sign test): probability of
// a split at least as uneven as the observed one if both outcomes were equally likely.
double binomialTestP(int countA, int countB)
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

// 95% Wilson score interval for the proportion successes / n.
void wilsonInterval(int successes, int n, double *low, double *high)
{
    const double z = 1.959964;
    const double p = double(successes) / n;
    const double denominator = 1.0 + z * z / n;
    const double centre = (p + z * z / (2.0 * n)) / denominator;
    const double half = z * std::sqrt(p * (1.0 - p) / n + z * z / (4.0 * n * n)) / denominator;
    *low = std::max(0.0, centre - half);
    *high = std::min(1.0, centre + half);
}

// Holm step-down correction for multiple comparisons. Returns adjusted
// p-values in the same order as the input.
QVector<double> holmAdjust(const QVector<double> &pValues)
{
    const int m = pValues.size();
    QVector<int> order(m);
    for (int i = 0; i < m; ++i)
        order[i] = i;
    std::sort(order.begin(), order.end(), [&](int a, int b) { return pValues.at(a) < pValues.at(b); });

    QVector<double> adjusted(m);
    double running = 0.0;
    for (int rank = 0; rank < m; ++rank) {
        const int index = order.at(rank);
        running = std::max(running, std::min(1.0, (m - rank) * pValues.at(index)));
        adjusted[index] = running;
    }
    return adjusted;
}

struct WilcoxonResult {
    int n = 0;          // observations after dropping zeros
    double wPlus = 0.0; // sum of ranks of the positive observations
    double p = 1.0;     // two-sided
    bool exact = true;
};

// Wilcoxon signed-rank test of the values against zero. Zeros are dropped and
// tied magnitudes share their average rank. Up to 20 observations the p-value
// is exact (all sign assignments are enumerated, which stays valid with
// ties); beyond that a normal approximation with tie and continuity
// correction is used.
WilcoxonResult wilcoxonSignedRank(const QVector<double> &values)
{
    const double eps = 1e-9;
    QVector<double> nonZero;
    for (double value : values) {
        if (std::abs(value) > eps)
            nonZero << value;
    }
    WilcoxonResult result;
    result.n = nonZero.size();
    const int n = result.n;
    if (n == 0)
        return result;

    std::sort(nonZero.begin(), nonZero.end(), [](double a, double b) { return std::abs(a) < std::abs(b); });
    QVector<double> ranks(n);
    double tieTerm = 0.0; // sum of t^3 - t over groups of tied magnitudes
    for (int i = 0; i < n;) {
        int j = i;
        while (j < n && std::abs(std::abs(nonZero.at(j)) - std::abs(nonZero.at(i))) <= eps)
            ++j;
        const double averageRank = (i + 1 + j) / 2.0; // ranks i+1 .. j
        for (int k = i; k < j; ++k)
            ranks[k] = averageRank;
        const double t = j - i;
        tieTerm += t * t * t - t;
        i = j;
    }

    for (int i = 0; i < n; ++i) {
        if (nonZero.at(i) > 0)
            result.wPlus += ranks.at(i);
    }
    const double expected = n * (n + 1) / 4.0;
    const double observedDeviation = std::abs(result.wPlus - expected);

    if (n <= 20) {
        quint64 asExtreme = 0;
        const quint64 total = quint64(1) << n;
        for (quint64 mask = 0; mask < total; ++mask) {
            double w = 0.0;
            for (int i = 0; i < n; ++i) {
                if (mask & (quint64(1) << i))
                    w += ranks.at(i);
            }
            if (std::abs(w - expected) >= observedDeviation - eps)
                ++asExtreme;
        }
        result.p = double(asExtreme) / double(total);
    } else {
        result.exact = false;
        const double variance = n * (n + 1) * (2.0 * n + 1) / 24.0 - tieTerm / 48.0;
        const double z = std::max(0.0, observedDeviation - 0.5) / std::sqrt(variance);
        result.p = std::erfc(z / std::sqrt(2.0));
    }
    return result;
}

// 95% percentile bootstrap interval of the mean. The seed is fixed so that
// evaluating the same results twice gives the same numbers.
void bootstrapMeanInterval(const QVector<double> &values, double *low, double *high)
{
    const int resamples = 10000;
    const int n = values.size();
    std::mt19937 rng(20261211);
    std::uniform_int_distribution<int> pick(0, n - 1);
    QVector<double> means(resamples);
    for (int r = 0; r < resamples; ++r) {
        double sum = 0.0;
        for (int i = 0; i < n; ++i)
            sum += values.at(pick(rng));
        means[r] = sum / n;
    }
    std::sort(means.begin(), means.end());
    *low = means.at(int(0.025 * (resamples - 1)));
    *high = means.at(int(std::ceil(0.975 * (resamples - 1))));
}

// ------------------------------------------------------------------ grouping

struct TrialKey {
    QString folder;
    QString otherImage; // scores -1
    QString oursImage;  // scores +1
    bool operator<(const TrialKey &other) const
    {
        return std::tie(folder, otherImage, oursImage) < std::tie(other.folder, other.otherImage, other.oursImage);
    }
};

struct Group {
    QVector<double> scores; // -1, 0 or +1 per answer
    QVector<double> times;  // decision times in ms
    int left = 0;           // answers given on the left / right screen side
    int right = 0;
    QString gender;         // participants only
    QString age;

    int count(double score) const { return scores.count(score); }
};

// Writes a whole CSV under a temporary name and then renames it, so a failure
// cannot leave a half-written file behind.
bool writeCsv(const QString &path, const QStringList &header, const QVector<QStringList> &rows, QString *error)
{
    const QString tempPath = path + QStringLiteral(".tmp");
    QFile::remove(tempPath);
    ResultsWriter writer;
    bool ok = writer.open(tempPath, header);
    for (int i = 0; ok && i < rows.size(); ++i)
        ok = writer.appendRow(rows.at(i));
    const QString writeError = writer.errorString();
    writer.close();
    if (ok) {
        QFile::remove(path);
        ok = QFile::rename(tempPath, path);
    }
    if (!ok) {
        QFile::remove(tempPath);
        if (error)
            *error = QStringLiteral("Cannot write\n%1\n%2").arg(path, writeError);
    }
    return ok;
}

}

bool Evaluation::run(const QString &datasetRoot, Summary *summary, QString *error)
{
    using namespace ResultsFormat;
    Summary result;
    const QDir root(datasetRoot);
    const QDir resultsDir(root.filePath(Dataset::resultsDirName()));

    QMap<TrialKey, Group> trials;
    QMap<QString, Group> participants;

    // ---- read every results file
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
        const int colGender = header.indexOf(kGender); // optional
        const int colAge = header.indexOf(kAge);       // optional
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
            const QString folder = fields.at(colFolder);
            const QString left = fields.at(colLeft);
            const QString right = fields.at(colRight);
            const QString side = fields.at(colSide);
            if (side != kSideLeft && side != kSideRight && side != kSideNeutral)
                continue; // unknown answer

            // Exactly one of the two images must be marked as the new method.
            const bool leftIsOurs = left.contains(oursMarker(), Qt::CaseInsensitive);
            const bool rightIsOurs = right.contains(oursMarker(), Qt::CaseInsensitive);
            if (leftIsOurs == rightIsOurs) {
                ++result.unscorableAnswers;
                if (!result.unscorableTrials.contains(folder))
                    result.unscorableTrials << folder;
                continue;
            }

            double score = 0.0;
            if (side == kSideLeft)
                score = leftIsOurs ? 1.0 : -1.0;
            else if (side == kSideRight)
                score = rightIsOurs ? 1.0 : -1.0;

            bool timeOk = false;
            const double time = fields.at(colTime).toDouble(&timeOk);

            Group &trial = trials[{folder, leftIsOurs ? right : left, leftIsOurs ? left : right}];
            Group &participant = participants[fields.at(colParticipant)];
            if (colGender >= 0 && colGender < fields.size())
                participant.gender = fields.at(colGender);
            if (colAge >= 0 && colAge < fields.size())
                participant.age = fields.at(colAge);
            for (Group *group : {&trial, &participant}) {
                group->scores << score;
                if (timeOk)
                    group->times << time;
                group->left += side == kSideLeft;
                group->right += side == kSideRight;
            }

            ++result.answers;
            result.choseOurs += score > 0;
            result.choseOther += score < 0;
            result.choseNeutral += side == kSideNeutral;
            result.choseLeft += side == kSideLeft;
            result.choseRight += side == kSideRight;
        }
    }

    if (result.answers == 0) {
        if (error) {
            *error = QStringLiteral("No answers that can be scored were found in\n%1").arg(resultsDir.absolutePath());
            if (result.unscorableAnswers > 0) {
                *error += QStringLiteral("\n\n%1 answer(s) were left out because their trial does not have exactly "
                                         "one image with \"%2\" in its file name.")
                              .arg(result.unscorableAnswers)
                              .arg(oursMarker());
            }
        }
        return false;
    }

    // ---- per trial
    QVector<double> signTestPs; // only trials where the test is defined
    for (auto it = trials.cbegin(); it != trials.cend(); ++it) {
        const int ours = it.value().count(1.0);
        const int other = it.value().count(-1.0);
        if (ours + other > 0)
            signTestPs << binomialTestP(ours, other);
    }
    const QVector<double> holmPs = holmAdjust(signTestPs);

    QVector<QStringList> trialRows;
    int testIndex = 0;
    for (auto it = trials.cbegin(); it != trials.cend(); ++it) {
        const Group &group = it.value();
        const int n = group.scores.size();
        const int ours = group.count(1.0);
        const int other = group.count(-1.0);

        QString sd, se;
        if (n > 1) {
            const double s = stdDev(group.scores);
            sd = number(s);
            se = number(s / std::sqrt(double(n)));
        }
        QString share, shareLow, shareHigh, signP, signPHolm;
        if (ours + other > 0) {
            double low = 0.0, high = 0.0;
            wilsonInterval(ours, ours + other, &low, &high);
            share = number(double(ours) / (ours + other));
            shareLow = number(low);
            shareHigh = number(high);
            signP = number(signTestPs.at(testIndex));
            signPHolm = number(holmPs.at(testIndex));
            ++testIndex;
        }
        trialRows.push_back({it.key().folder, it.key().otherImage, it.key().oursImage, QString::number(n),
                             QString::number(other), QString::number(n - ours - other), QString::number(ours),
                             number(mean(group.scores)), sd, se, number(median(group.scores)), share, shareLow,
                             shareHigh, signP, signPHolm,
                             group.times.isEmpty() ? QString() : number(mean(group.times), 1),
                             group.times.isEmpty() ? QString() : number(median(group.times), 1)});
    }

    // ---- per participant
    QVector<double> participantMeans;
    QVector<QStringList> participantRows;
    for (auto it = participants.cbegin(); it != participants.cend(); ++it) {
        const Group &group = it.value();
        const int n = group.scores.size();
        const int ours = group.count(1.0);
        const int other = group.count(-1.0);
        const double m = mean(group.scores);
        participantMeans << m;
        participantRows.push_back(
            {it.key(), group.gender, group.age, QString::number(n), QString::number(other),
             QString::number(n - ours - other), QString::number(ours), number(m),
             number(double(n - ours - other) / n),
             group.left + group.right > 0 ? number(double(group.left) / (group.left + group.right)) : QString(),
             group.times.isEmpty() ? QString() : number(median(group.times), 1)});
    }

    // ---- overall, with each participant's mean score as one observation
    result.participants = participants.size();
    result.trials = trials.size();
    result.meanParticipantScore = mean(participantMeans);
    const WilcoxonResult wilcoxon = wilcoxonSignedRank(participantMeans);
    result.hasWilcoxon = wilcoxon.n > 0;
    result.wilcoxonP = wilcoxon.p;
    result.hasInterval = participantMeans.size() > 1;
    if (result.hasInterval)
        bootstrapMeanInterval(participantMeans, &result.ciLow, &result.ciHigh);
    result.positionBiasP = binomialTestP(result.choseLeft, result.choseRight);

    const bool hasSides = result.choseLeft + result.choseRight > 0;
    const QVector<QStringList> summaryRows{
        {QStringLiteral("participants"), QString::number(result.participants)},
        {QStringLiteral("trials"), QString::number(result.trials)},
        {QStringLiteral("answers"), QString::number(result.answers)},
        {QStringLiteral("answers_other"), QString::number(result.choseOther)},
        {QStringLiteral("answers_neutral"), QString::number(result.choseNeutral)},
        {QStringLiteral("answers_ours"), QString::number(result.choseOurs)},
        {QStringLiteral("neutral_share"), number(double(result.choseNeutral) / result.answers)},
        {QStringLiteral("unscorable_answers"), QString::number(result.unscorableAnswers)},
        {QStringLiteral("mean_participant_score"), number(result.meanParticipantScore)},
        {QStringLiteral("std_dev_participant_score"), result.hasInterval ? number(stdDev(participantMeans)) : QString()},
        {QStringLiteral("mean_ci95_low"), result.hasInterval ? number(result.ciLow) : QString()},
        {QStringLiteral("mean_ci95_high"), result.hasInterval ? number(result.ciHigh) : QString()},
        {QStringLiteral("wilcoxon_n_nonzero"), QString::number(wilcoxon.n)},
        {QStringLiteral("wilcoxon_w_plus"), result.hasWilcoxon ? number(wilcoxon.wPlus, 1) : QString()},
        {QStringLiteral("wilcoxon_p"), result.hasWilcoxon ? number(wilcoxon.p) : QString()},
        {QStringLiteral("wilcoxon_method"),
         !result.hasWilcoxon ? QString() : wilcoxon.exact ? QStringLiteral("exact") : QStringLiteral("normal_approximation")},
        {QStringLiteral("screen_left"), QString::number(result.choseLeft)},
        {QStringLiteral("screen_right"), QString::number(result.choseRight)},
        {QStringLiteral("position_bias_p"), hasSides ? number(result.positionBiasP) : QString()},
    };

    // ---- write
    const QString trialsPath = root.filePath(trialsFileName());
    const QString participantsPath = root.filePath(participantsFileName());
    const QString summaryPath = root.filePath(summaryFileName());
    const bool ok =
        writeCsv(trialsPath,
                 {QStringLiteral("trial_folder"), QStringLiteral("image_other_minus1"),
                  QStringLiteral("image_ours_plus1"), QStringLiteral("n"), QStringLiteral("count_other"),
                  QStringLiteral("count_neutral"), QStringLiteral("count_ours"), QStringLiteral("mean"),
                  QStringLiteral("std_dev"), QStringLiteral("std_error"), QStringLiteral("median"),
                  QStringLiteral("ours_share"), QStringLiteral("ours_share_ci95_low"),
                  QStringLiteral("ours_share_ci95_high"), QStringLiteral("sign_test_p"),
                  QStringLiteral("sign_test_p_holm"), QStringLiteral("mean_decision_time_ms"),
                  QStringLiteral("median_decision_time_ms")},
                 trialRows, error)
        && writeCsv(participantsPath,
                    {QStringLiteral("participant_id"), QStringLiteral("gender"), QStringLiteral("age"),
                     QStringLiteral("trials_answered"), QStringLiteral("count_other"),
                     QStringLiteral("count_neutral"), QStringLiteral("count_ours"), QStringLiteral("mean_score"),
                     QStringLiteral("neutral_share"), QStringLiteral("left_share"),
                     QStringLiteral("median_decision_time_ms")},
                    participantRows, error)
        && writeCsv(summaryPath, {QStringLiteral("metric"), QStringLiteral("value")}, summaryRows, error);
    if (!ok)
        return false;

    result.outputPaths = {trialsPath, participantsPath, summaryPath};
    if (summary)
        *summary = result;
    return true;
}
