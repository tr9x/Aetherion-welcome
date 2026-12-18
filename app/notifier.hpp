#pragma once

#include <QMenu>
#include <QObject>
#include <QProcess>
#include <QSystemTrayIcon>
#include <QTimer>

// Tray icon that checks for updates every few hours with `checkupdates` (pacman-contrib).
// checkupdates works on a private copy of the database, so it needs no privileges
// and never leaves the system half-synchronised.
class UpdateNotifier final : public QObject {
    Q_OBJECT
public:
    explicit UpdateNotifier(QObject *parent = nullptr);
    void start();

    // Pure parsing, kept separate for the tests: the number of non-empty lines.
    static int countUpdates(const QByteArray &output);

signals:
    void openRequested();
    void quitRequested();

private:
    void check();
    void finished(int exitCode, QProcess::ExitStatus status);
    void retranslateUi();

    QSystemTrayIcon m_tray;
    QMenu m_menu;
    QAction *m_open = nullptr;
    QAction *m_check = nullptr;
    QAction *m_quit = nullptr;
    QTimer m_timer;
    QTimer m_watchdog;
    QProcess m_process;
    int m_count = -1;    // -1: not checked yet or last check failed
    int m_notified = 0;  // the count the person was last told about
};
