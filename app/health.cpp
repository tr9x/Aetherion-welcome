#include "health.hpp"

#include "logdialog.hpp"
#include "servicesdialog.hpp"
#include "targets.hpp"

#include <QFontDatabase>
#include <QHBoxLayout>
#include "dialogs.hpp"
#include <QProcess>
#include <QSettings>
#include <QSignalBlocker>
#include <QtConcurrent>

HealthPage::HealthPage(QWidget *parent)
    : Page({"Zdrowie systemu", "System health"},
           {"Szybki przegląd stanu systemu, migawki, powiadomienia o aktualizacjach i historia zmian pakietów.",
            "A quick look at the state of the system, snapshots, update notifications and package history."},
           parent)
{
    m_refresh = new QPushButton(themeIcon("view-refresh"), {}, m_content);
    bindText(m_refresh, {"Odśwież", "Refresh"}, {"Sprawdź system ponownie (F5 odświeża cały program)",
                                                 "Check the system again"});
    connect(m_refresh, &QPushButton::clicked, this, &HealthPage::refresh);
    m_layout->addWidget(m_refresh, 0, Qt::AlignLeft);

    m_services = addRow("preferences-system-services", {"Usługi systemowe", "System services"},
                        {"Pokaż usługi", "Show services"}, [this] { openServices(); });
    m_journal = addRow("dialog-warning", {"Błędy w dzienniku od startu", "Journal errors since boot"},
                       {"Pokaż błędy", "Show errors"}, [this] { showJournal(); });
    m_reboot = addRow("system-reboot", {"Restart systemu", "System restart"},
                      {"Uruchom ponownie", "Restart now"}, [this] { restartSystem(); });
    m_disk = addRow("drive-harddisk", {"Miejsce na dysku", "Disk space"}, {"Zwolnij miejsce", "Free up space"},
                    [this] { emit navigateTo(page::Troubleshoot, target::DiskFull); });
    m_upgrade = addRow("system-software-update", {"Ostatnia aktualizacja", "Last upgrade"},
                       {"Aktualizuj", "Upgrade"}, [this] { emit navigateTo(page::FirstSteps, target::Upgrade); });
    m_config = addRow("document-edit", {"Pliki .pacnew", ".pacnew files"}, {"Przejrzyj", "Review"},
                      [this] { emit navigateTo(page::Troubleshoot, target::Pacnew); });
    m_orphans = addRow("edit-clear-all", {"Osierocone pakiety", "Orphaned packages"}, {"Usuń", "Remove"},
                       [this] { emit navigateTo(page::Troubleshoot, target::DiskFull); });

    QVBoxLayout *snapshots = addSection(
        "document-save", {"Migawki (Timeshift)", "Snapshots (Timeshift)"},
        {"Utwórz migawkę przed większą zmianą albo przejrzyj istniejące. Przywracanie wykonaj w oknie "
         "Timeshift: wymaga restartu i wyboru migawki.",
         "Create a snapshot before a big change, or list the existing ones. Restore from the Timeshift "
         "window: it needs a restart and a choice of snapshot."});
    auto *buttons = new QHBoxLayout;
    const auto addButton = [&](const QString &icon, const Text &label, const std::function<void()> &action) {
        auto *button = new QPushButton(themeIcon(icon), {}, m_content);
        bindText(button, label, label);
        connect(button, &QPushButton::clicked, this, action);
        buttons->addWidget(button);
        m_snapshotButtons.append(button);
    };
    addButton("list-add", {"Utwórz migawkę", "Create snapshot"}, [this] {
        emit runRequested({Task{{"Migawka systemu", "System snapshot"}, {rootCommand("snapshot")}}});
    });
    addButton("view-list-details", {"Pokaż listę", "Show list"}, [this] {
        emit runRequested({Task{{"Lista migawek", "Snapshot list"}, {rootCommand("snapshot-list")}}});
    });
    addButton("document-open", {"Otwórz Timeshift", "Open Timeshift"}, [this] {
        if (!QProcess::startDetached("timeshift-launcher", {}))
            ui::inform(this, ui::Tone::Warning, tx({"Brak programu", "Not installed"}),
                       tx({"Nie znaleziono Timeshift. Zainstaluj go w „Pierwszych krokach”.",
                           "Timeshift was not found. Install it in First Steps."}));
    });
    buttons->addStretch();
    snapshots->addLayout(buttons);

    QVBoxLayout *notices = addSection(
        "preferences-desktop-notification", {"Powiadomienia o aktualizacjach", "Update notifications"},
        {"Ikona w zasobniku sprawdza co 6 godzin, czy są aktualizacje, i uruchamia się po zalogowaniu. "
         "Zamknięcie okna chowa je do zasobnika. Aktualizacje nigdy nie instalują się same.",
         "A tray icon checks every 6 hours for updates and starts at login. Closing the window hides "
         "it to the tray. Updates are never installed automatically."});
    m_notify = new QCheckBox(m_content);
    bind([this] { m_notify->setText(tx({"Powiadamiaj o dostępnych aktualizacjach", "Notify about available updates"})); });
    m_notify->setChecked(QSettings().value("notifyUpdates", false).toBool());
    connect(m_notify, &QCheckBox::toggled, this, &HealthPage::notificationsToggled);
    notices->addWidget(m_notify);

    QVBoxLayout *history = addSection(
        "view-history", {"Historia zmian pakietów", "Package history"},
        {"Ostatnie instalacje, aktualizacje i usunięcia z logu pacmana (najnowsze na górze). "
         "Program nie cofa ich sam: do przywrócenia stanu użyj migawki.",
         "Recent installs, upgrades and removals from the pacman log (newest first). The program does not "
         "undo them: restore a snapshot to go back."});
    m_history = new QPlainTextEdit(m_content);
    m_history->setReadOnly(true);
    m_history->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    m_history->setMinimumHeight(220);
    m_history->setLineWrapMode(QPlainTextEdit::NoWrap);
    history->addWidget(m_history);

    m_layout->addStretch();
    connect(&m_watcher, &QFutureWatcher<HealthReport>::finished, this, [this] { show(m_watcher.result()); });
    bind([this] {
        if (m_known)
            show(m_report);
    });
}

HealthPage::Row HealthPage::addRow(const QString &icon, const Text &title, const Text &actionLabel,
                                   const std::function<void()> &action)
{
    auto *card = new Card(m_content);
    card->setClickable(true);
    auto *layout = new QHBoxLayout(card);
    layout->setContentsMargins(14, 10, 14, 10);
    layout->setSpacing(14);
    layout->addWidget(makeIcon(icon, 28, card), 0, Qt::AlignVCenter);
    auto *texts = new QVBoxLayout;
    texts->setSpacing(0);
    auto *heading = makeLabel(card, 1.0, true);
    bindText(heading, title);
    auto *detail = makeLabel(card);
    texts->addWidget(heading);
    texts->addWidget(detail);
    layout->addLayout(texts, 1);
    auto *badge = new Badge(card);
    layout->addWidget(badge, 0, Qt::AlignVCenter);
    auto *button = new QPushButton(card);
    bindText(button, actionLabel, actionLabel);
    layout->addWidget(button, 0, Qt::AlignVCenter);
    connect(button, &QPushButton::clicked, this, action);
    connect(card, &Card::clicked, this, [button, action] {
        if (button->isEnabled())
            action();
    });
    m_layout->addWidget(card);
    attachHelp(card, title);
    m_entries.append({title, title, icon, card});
    return {card, badge, detail, button};
}

void HealthPage::openServices()
{
    ServicesDialog dialog(this);
    if (dialog.exec() != QDialog::Accepted || dialog.repairs().isEmpty())
        return;
    // One task: all system units in a single privileged call (one password prompt), then user units.
    QStringList systemUnits;
    QStringList userUnits;
    for (const auto &repair : dialog.repairs())
        (repair.user ? userUnits : systemUnits) << repair.unit;
    QList<Command> commands;
    if (!systemUnits.isEmpty())
        commands.append(rootCommand("restart-unit", systemUnits));
    if (!userUnits.isEmpty()) {
        commands.append({"systemctl", QStringList{"--user", "reset-failed"} + userUnits});
        commands.append({"systemctl", QStringList{"--user", "restart"} + userUnits});
    }
    emit runRequested({Task{{"Naprawa usług", "Repairing services"}, commands}});
}

void HealthPage::showJournal()
{
    LogViewDialog(tx({"Błędy w dzienniku od startu", "Journal errors since boot"}),
                  tx({"Wpisy o poziomie „błąd” i wyższym z bieżącego uruchomienia systemu.",
                      "Entries of level “error” or higher from the current boot."}),
                  "journalctl",
                  {"-b", "-p", "3", "-n", "300", "--no-pager", "-o", "short-iso"}, this)
        .exec();
}

void HealthPage::restartSystem()
{
    if (!ui::confirm(this, tx({"Uruchomić ponownie?", "Restart now?"}),
                     tx({"Komputer uruchomi się ponownie od razu. Zapisz otwarte dokumenty i zamknij programy.",
                         "The computer restarts right away. Save your open documents and close your programs."}),
                     tx({"Uruchom ponownie", "Restart"}), ui::Tone::Warning))
        return;
    if (!QProcess::startDetached("systemctl", {"reboot"}))
        ui::inform(this, ui::Tone::Danger, tx({"Nie udało się", "Failed"}),
                   tx({"Nie można zlecić restartu. Uruchom ponownie z menu Plasmy.",
                       "Could not ask for a restart. Restart from the Plasma menu."}));
}

QVBoxLayout *HealthPage::addSection(const QString &icon, const Text &title, const Text &description)
{
    auto *card = new Card(m_content);
    auto *layout = new QHBoxLayout(card);
    layout->setContentsMargins(16, 14, 16, 14);
    layout->setSpacing(14);
    layout->addWidget(makeIcon(icon, 32, card), 0, Qt::AlignTop);
    auto *texts = new QVBoxLayout;
    auto *heading = makeLabel(card, 1.05, true);
    bindText(heading, title);
    auto *text = makeLabel(card);
    bindText(text, description);
    texts->addWidget(heading);
    texts->addWidget(text);
    layout->addLayout(texts, 1);
    m_layout->addWidget(card);
    attachHelp(card, title);
    m_entries.append({title, description, icon, card});
    return texts;
}

void HealthPage::showEvent(QShowEvent *event)
{
    Page::showEvent(event);
    refresh();
}

void HealthPage::refresh()
{
    if (m_watcher.isRunning())
        return;
    m_refresh->setEnabled(false);
    m_watcher.setFuture(QtConcurrent::run(probeHealth));
}

void HealthPage::setBusy(bool busy)
{
    for (QPushButton *button : std::as_const(m_snapshotButtons))
        button->setEnabled(!busy);
    if (!busy && isVisible())
        refresh(); // a finished task may have changed the picture
}

void HealthPage::setNotificationsChecked(bool checked)
{
    const QSignalBlocker blocker(m_notify);
    m_notify->setChecked(checked);
}

void HealthPage::show(const HealthReport &report)
{
    m_report = report;
    m_known = true;
    m_refresh->setEnabled(true);
    using Kind = Badge::Kind;
    const auto set = [](const Row &row, Kind kind, const QString &badge, const QString &detail) {
        row.badge->setState(kind, badge);
        row.detail->setText(detail);
        row.detail->setVisible(!detail.isEmpty());
    };
    const QString ok = tx({"W porządku", "OK"});

    if (report.failedUnits.isEmpty())
        set(m_services, Kind::Success, ok, tx({"Żadna usługa nie zgłasza błędu.", "No service reports a failure."}));
    else
        set(m_services, Kind::Warning, tx({"Błędy: %1", "Failed: %1"}).arg(report.failedUnits.size()),
            report.failedUnits.size() <= 3
                ? report.failedUnits.join(", ")
                : report.failedUnits.mid(0, 3).join(", ")
                      + tx({" i %1 innych", " and %1 more"}).arg(report.failedUnits.size() - 3));

    if (report.journalErrors == 0)
        set(m_journal, Kind::Success, ok, tx({"Brak wpisów o poziomie „błąd”.", "No entries of level “error”."}));
    else
        set(m_journal, Kind::Warning, QString::number(report.journalErrors) + (report.journalErrors >= 500 ? "+" : ""),
            tx({"Szczegóły: journalctl -b -p 3 albo raport w Narzędziach.",
                "Details: journalctl -b -p 3, or the report in Tools."}));

    if (report.rebootNeeded)
        set(m_reboot, Kind::Warning, tx({"Zalecany", "Recommended"}),
            tx({"Działa jądro %1, które zostało już zastąpione nowszym.",
                "Kernel %1 is running but has been replaced by a newer one."}).arg(report.runningKernel));
    else
        set(m_reboot, Kind::Success, ok, tx({"Działa jądro %1.", "Running kernel %1."}).arg(report.runningKernel));

    const QString free = QLocale().formattedDataSize(report.diskFreeBytes, 1);
    set(m_disk, report.diskUsedPercent >= 90 ? Kind::Warning : Kind::Success, QString("%1%").arg(report.diskUsedPercent),
        tx({"Wolne: %1.", "Free: %1."}).arg(free));

    if (report.daysSinceUpgrade < 0)
        set(m_upgrade, Kind::Neutral, "?", tx({"Brak wpisu w logu pacmana.", "No entry in the pacman log."}));
    else
        set(m_upgrade, report.daysSinceUpgrade >= 14 ? Kind::Warning : Kind::Success,
            tx({"%1 dni temu", "%1 days ago"}).arg(report.daysSinceUpgrade),
            report.daysSinceUpgrade >= 14 ? tx({"Rolling release lubi regularne aktualizacje.",
                                                "A rolling release prefers regular upgrades."})
                                          : QString());

    if (report.pacnew.isEmpty())
        set(m_config, Kind::Success, ok, QString());
    else
        set(m_config, Kind::Warning, QString::number(report.pacnew.size()),
            tx({"Przejrzyj je w Rozwiązywaniu problemów.", "Review them in Troubleshooting."}));

    if (report.orphans == 0)
        set(m_orphans, Kind::Success, ok, QString());
    else
        set(m_orphans, Kind::Neutral, QString::number(report.orphans),
            tx({"Nic ich nie wymaga. Usuniesz je w Rozwiązywaniu problemów.",
                "Nothing depends on them. Remove them in Troubleshooting."}));

    m_services.action->setEnabled(true);
    m_journal.action->setEnabled(report.journalErrors > 0);
    m_reboot.action->setEnabled(report.rebootNeeded);
    m_config.action->setEnabled(!report.pacnew.isEmpty());
    m_orphans.action->setEnabled(report.orphans > 0);
    m_disk.action->setEnabled(true);
    m_upgrade.action->setEnabled(true);

    // Rows that turned bad breathe once when the page shows them; they do not repeat on every refresh.
    const QList<std::pair<const Row *, bool>> problems = {
        {&m_services, !report.failedUnits.isEmpty()}, {&m_journal, report.journalErrors > 0},
        {&m_reboot, report.rebootNeeded},
        {&m_disk, report.diskUsedPercent >= 90},
        {&m_upgrade, report.daysSinceUpgrade >= 14},
        {&m_config, !report.pacnew.isEmpty()}};
    for (const auto &[row, bad] : problems) {
        if (!bad)
            m_pulsed.remove(row->card);
        else if (!m_pulsed.contains(row->card) && isVisible()) {
            m_pulsed.insert(row->card);
            pulse(row->card, Card::Attention::Problem);
        }
    }

    m_history->setPlainText(report.history.isEmpty()
                                ? tx({"Brak wpisów lub brak dostępu do /var/log/pacman.log.",
                                      "No entries, or /var/log/pacman.log is not readable."})
                                : report.history.join('\n'));
}
