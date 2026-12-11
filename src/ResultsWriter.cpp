#include <src/ResultsWriter.h>

namespace {
QString escapeField(QString field)
{
    if (field.contains(QLatin1Char(',')) || field.contains(QLatin1Char('"'))
        || field.contains(QLatin1Char('\n')) || field.contains(QLatin1Char('\r'))) {
        field.replace(QLatin1Char('"'), QStringLiteral("\"\""));
        field = QLatin1Char('"') + field + QLatin1Char('"');
    }
    return field;
}
}

bool ResultsWriter::open(const QString &path, const QStringList &header)
{
    close();
    m_file.setFileName(path);
    if (!m_file.open(QIODevice::WriteOnly | QIODevice::NewOnly | QIODevice::Text))
        return false;
    return appendRow(header);
}

bool ResultsWriter::appendRow(const QStringList &fields)
{
    if (!m_file.isOpen())
        return false;
    QStringList escaped;
    for (const QString &field : fields)
        escaped << escapeField(field);
    const QByteArray line = escaped.join(QLatin1Char(',')).toUtf8() + '\n';
    return m_file.write(line) == line.size() && m_file.flush();
}

void ResultsWriter::close()
{
    if (m_file.isOpen())
        m_file.close();
}
