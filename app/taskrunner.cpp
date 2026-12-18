#include "taskrunner.hpp"

#include <QRegularExpression>
#include <QSet>

Command rootCommand(const QString &action, const QStringList &args)
{
    // Configuration changes live in a second helper whose polkit rule never remembers the password.
    static const QSet<QString> system{"tune-pacman", "enable-multilib", "setup-ufw",
                                      "remove-orphans", "remove-packages", "restart-unit", "rtc-local", "rtc-utc"};
    const QString helper = system.contains(action) ? QStringLiteral(HELPER_DIR "/aetherion-helper-system")
                                                   : QStringLiteral(HELPER_DIR "/aetherion-helper");
    return {"pkexec", QStringList{helper, action} + args};
}

TaskRunner::TaskRunner(QObject *parent) : QObject(parent)
{
    m_process.setProcessChannelMode(QProcess::MergedChannels);
    connect(&m_process, &QProcess::readyRead, this, &TaskRunner::readOutput);
    connect(&m_process, &QProcess::finished, this, &TaskRunner::commandFinished);
    connect(&m_process, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart)
            stop(false, {"Nie można uruchomić programu. Czy paczka jest zainstalowana?",
                         "Cannot start the program. Is the package installed?"});
    });
}

void TaskRunner::start(const QList<Task> &tasks)
{
    if (m_busy || tasks.isEmpty())
        return;
    m_tasks = tasks;
    m_task = 0;
    m_command = 0;
    m_cancel = false;
    m_busy = true;
    emit busyChanged(true);
    next();
}

void TaskRunner::cancelPending()
{
    m_cancel = true;
}

void TaskRunner::next()
{
    const int total = static_cast<int>(m_tasks.size());
    if (m_task >= total) {
        emit progress(total, total, 0);
        stop(true, {"Zakończono pomyślnie.", "Finished successfully."});
        return;
    }
    const Task &task = m_tasks.at(m_task);
    if (m_command == 0) {
        emit taskStarted(task.title, m_task + 1, total);
        emit progress(m_task, total, -1);
    }
    const Command &command = task.commands.at(m_command);
    emit output("$ " + command.program + ' ' + command.arguments.join(' '));
    m_process.start(command.program, command.arguments);
    m_process.closeWriteChannel();
}

void TaskRunner::readOutput()
{
    static const QRegularExpression escapes(QStringLiteral("\x1b\\[[0-9;?]*[A-Za-z]"));
    static const QRegularExpression counter(QStringLiteral("\\(\\s*(\\d+)/(\\d+)\\)"));

    m_buffer += m_process.readAll();
    m_buffer.replace('\r', '\n');
    qsizetype end = 0;
    while ((end = m_buffer.indexOf('\n')) >= 0) {
        QString line = QString::fromUtf8(m_buffer.left(end));
        m_buffer.remove(0, end + 1);
        line.remove(escapes);
        if (line.isEmpty())
            continue;
        emit output(line);
        const auto match = counter.match(line);
        if (match.hasMatch() && match.captured(2).toInt() > 0)
            emit progress(m_task, static_cast<int>(m_tasks.size()),
                          match.captured(1).toInt() * 100 / match.captured(2).toInt());
    }
}

void TaskRunner::commandFinished(int exitCode, QProcess::ExitStatus status)
{
    readOutput();
    if (!m_buffer.isEmpty()) {
        emit output(QString::fromUtf8(m_buffer));
        m_buffer.clear();
    }
    if (status != QProcess::NormalExit || exitCode != 0) {
        const bool pkexec = m_process.program() == "pkexec" && (exitCode == 126 || exitCode == 127);
        stop(false, pkexec ? Text{"Anulowano lub brak autoryzacji administratora.",
                                  "Administrator authorisation was cancelled or denied."}
                           : Text{"Zadanie nie powiodło się. Szczegóły w logu.",
                                  "The task failed. See the log for details."});
        return;
    }
    if (++m_command >= m_tasks.at(m_task).commands.size()) {
        m_command = 0;
        ++m_task;
    }
    if (m_cancel && m_task < m_tasks.size()) {
        stop(false, {"Przerwano kolejkę.", "Queue stopped."});
        return;
    }
    next();
}

void TaskRunner::stop(bool success, const Text &message)
{
    m_busy = false;
    emit busyChanged(false);
    emit finished(success, message);
}
