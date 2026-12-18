#include "notifier.hpp"

#include "i18n.hpp"
#include "widgets.hpp"

#include <QIcon>

namespace {
constexpr int FirstCheckDelayMs = 2 * 60 * 1000;
constexpr int CheckIntervalMs = 6 * 60 * 60 * 1000;
constexpr int CheckTimeoutMs = 3 * 60 * 1000;
} // namespace

UpdateNotifier::UpdateNotifier(QObject *parent) : QObject(parent)
{
    m_tray.setIcon(QIcon(":/aetherion-welcome.svg"));
    m_open = m_menu.addAction(themeIcon("go-home"), {});
    m_check = m_menu.addAction(themeIcon("view-refresh"), {});
    m_menu.addSeparator();
    m_quit = m_menu.addAction(themeIcon("application-exit"), {});
    m_tray.setContextMenu(&m_menu);

    connect(m_open, &QAction::triggered, this, &UpdateNotifier::openRequested);
    connect(m_check, &QAction::triggered, this, &UpdateNotifier::check);
    connect(m_quit, &QAction::triggered, this, &UpdateNotifier::quitRequested);
    connect(&m_tray, &QSystemTrayIcon::messageClicked, this, &UpdateNotifier::openRequested);
    connect(&m_tray, &QSystemTrayIcon::activated, this, [this](QSystemTrayIcon::ActivationReason reason) {
        if (reason == QSystemTrayIcon::Trigger)
            emit openRequested();
    });
    connect(&m_process, &QProcess::finished, this, &UpdateNotifier::finished);
    connect(&m_process, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart) {
            m_count = -1;
            retranslateUi();
        }
    });
    connect(&m_timer, &QTimer::timeout, this, &UpdateNotifier::check);
    m_watchdog.setSingleShot(true);
    connect(&m_watchdog, &QTimer::timeout, &m_process, &QProcess::kill);
    connect(&Language::instance(), &Language::changed, this, &UpdateNotifier::retranslateUi);
}

void UpdateNotifier::start()
{
    retranslateUi();
    m_tray.show();
    QTimer::singleShot(FirstCheckDelayMs, this, &UpdateNotifier::check);
    m_timer.start(CheckIntervalMs);
}

int UpdateNotifier::countUpdates(const QByteArray &output)
{
    int count = 0;
    for (const QByteArray &line : output.split('\n'))
        count += line.trimmed().isEmpty() ? 0 : 1;
    return count;
}

void UpdateNotifier::check()
{
    if (m_process.state() != QProcess::NotRunning)
        return;
    m_process.start("checkupdates", {});
    m_watchdog.start(CheckTimeoutMs);
}

void UpdateNotifier::finished(int exitCode, QProcess::ExitStatus status)
{
    m_watchdog.stop();
    const QByteArray output = m_process.readAllStandardOutput();
    // checkupdates: 0 = updates listed, 2 = none, anything else = it could not check.
    if (status == QProcess::NormalExit && exitCode == 0)
        m_count = countUpdates(output);
    else if (status == QProcess::NormalExit && exitCode == 2)
        m_count = 0;
    else
        m_count = -1;

    if (m_count == 0)
        m_notified = 0;
    if (m_count > 0 && m_count != m_notified) {
        m_notified = m_count;
        m_tray.showMessage(qs(std::string_view("Aetherion Linux")),
                           tx({"Dostępne aktualizacje: %1. Przejrzyj wiadomości Arch i zrób migawkę przed "
                               "aktualizacją.",
                               "Updates available: %1. Read the Arch news and take a snapshot before "
                               "upgrading."}).arg(m_count),
                           QSystemTrayIcon::Information, 15000);
    }
    retranslateUi();
}

void UpdateNotifier::retranslateUi()
{
    m_open->setText(tx({"Otwórz Centrum Powitalne", "Open Welcome Center"}));
    m_check->setText(tx({"Sprawdź aktualizacje teraz", "Check for updates now"}));
    m_quit->setText(tx({"Zakończ", "Quit"}));
    QString state;
    if (m_count < 0)
        state = tx({"Nie sprawdzono aktualizacji", "Updates not checked"});
    else if (m_count == 0)
        state = tx({"System jest aktualny", "The system is up to date"});
    else
        state = tx({"Dostępne aktualizacje: %1", "Updates available: %1"}).arg(m_count);
    m_tray.setToolTip("Aetherion Linux\n" + state);
}
