#pragma once

#include "i18n.hpp"

#include <QList>
#include <QObject>
#include <QProcess>
#include <QStringList>

struct Command {
    QString program;
    QStringList arguments;
};

struct Task {
    Text title;
    QList<Command> commands;
};

// pkexec <helper> <action> [args...]
Command rootCommand(const QString &action, const QStringList &args = {});

// Runs queued tasks one command at a time; stops the whole queue on the first failure.
class TaskRunner final : public QObject {
    Q_OBJECT
public:
    explicit TaskRunner(QObject *parent = nullptr);

    bool isBusy() const { return m_busy; }
    void start(const QList<Task> &tasks);
    void cancelPending();

signals:
    void output(const QString &line);
    void taskStarted(const Text &title, int index, int total);
    void progress(int done, int total, int percentOfCurrent);
    void busyChanged(bool busy);
    void finished(bool success, const Text &message);

private:
    void next();
    void readOutput();
    void commandFinished(int exitCode, QProcess::ExitStatus status);
    void stop(bool success, const Text &message);

    QProcess m_process;
    QList<Task> m_tasks;
    QByteArray m_buffer;
    int m_task = 0;
    int m_command = 0;
    bool m_busy = false;
    bool m_cancel = false;
};
