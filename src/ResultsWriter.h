#ifndef USER_STUDY_TOOL_RESULTS_WRITER_H
#define USER_STUDY_TOOL_RESULTS_WRITER_H

#include <QFile>
#include <QString>
#include <QStringList>

// Appends rows to a CSV file, flushing after every row so that nothing is
// lost if the application is closed mid-session.
class ResultsWriter {
public:
    // Creates a new file and writes the header. Fails if the file exists.
    bool open(const QString &path, const QStringList &header);
    bool appendRow(const QStringList &fields);
    void close();

    bool isOpen() const { return m_file.isOpen(); }
    QString path() const { return m_file.fileName(); }
    QString errorString() const { return m_file.errorString(); }

private:
    QFile m_file;
};

#endif // USER_STUDY_TOOL_RESULTS_WRITER_H
