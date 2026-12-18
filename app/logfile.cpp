#include "logfile.hpp"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>

namespace {
constexpr qint64 MaximumBytes = 1024 * 1024;
}

LogFile::LogFile()
{
    QString state = qEnvironmentVariable("XDG_STATE_HOME");
    if (!QDir::isAbsolutePath(state))
        state = QDir::homePath() + "/.local/state";
    m_path = state + "/aetherion-welcome/welcome.log";
    m_writer.setMaxThreadCount(1); // keeps the lines in order
}

LogFile::~LogFile()
{
    m_writer.waitForDone();
}

void LogFile::append(const QString &line)
{
    const QByteArray entry =
        (QDateTime::currentDateTime().toString(Qt::ISODate) + ' ' + line + '\n').toUtf8();
    m_writer.start([path = m_path, entry] {
        QDir().mkpath(QFileInfo(path).absolutePath());
        if (QFileInfo(path).size() > MaximumBytes) {
            QFile::remove(path + ".1");
            QFile::rename(path, path + ".1");
        }
        QFile file(path);
        if (!file.open(QIODevice::WriteOnly | QIODevice::Append))
            return;
        file.setPermissions(QFileDevice::ReadOwner | QFileDevice::WriteOwner);
        file.write(entry);
    });
}
