#pragma once

#include <QString>
#include <QThreadPool>

// Appends to ~/.local/state/aetherion-welcome/welcome.log off the UI thread.
class LogFile {
public:
    LogFile();
    ~LogFile();
    LogFile(const LogFile &) = delete;
    LogFile &operator=(const LogFile &) = delete;

    void append(const QString &line);
    const QString &path() const { return m_path; }

private:
    QString m_path;
    QThreadPool m_writer;
};
