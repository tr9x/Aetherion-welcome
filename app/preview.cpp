#include "preview.hpp"

#include <QDialogButtonBox>
#include <QFontDatabase>
#include <QLocale>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QVBoxLayout>

#include <algorithm>

namespace {

bool isPrivileged(const Command &command)
{
    return command.program == "pkexec" || command.program.endsWith("aetherion-build-yay");
}

// pkexec <helper> <action> ...
QString actionOf(const Command &command)
{
    return command.program == "pkexec" && command.arguments.size() > 1 ? command.arguments.at(1) : QString();
}

QString explain(const Command &command)
{
    const QString action = actionOf(command);
    const QString rest = command.arguments.mid(2).join(' ');
    if (command.program.endsWith("aetherion-build-yay"))
        return tx({"Pobranie i kompilacja yay z AUR", "Download and build yay from the AUR"});
    if (action == "install")
        return tx({"Aktualizacja systemu i instalacja: ", "System upgrade and install: "}) + rest;
    if (action == "full-upgrade")
        return tx({"Aktualizacja kluczy i wszystkich pakietów", "Upgrade of keys and all packages"});
    if (action == "tune-pacman")
        return tx({"Zmiana /etc/pacman.conf i listy serwerów (z kopią zapasową)",
                   "Edit /etc/pacman.conf and the mirror list (with backups)"});
    if (action == "enable-multilib")
        return tx({"Włączenie multilib i aktualizacja systemu", "Enable multilib and upgrade the system"});
    if (action == "setup-ufw")
        return tx({"Instalacja i włączenie zapory ufw", "Install and enable the ufw firewall"});
    if (action == "enable-flathub")
        return tx({"Instalacja Flatpak i dodanie Flathub", "Install Flatpak and add Flathub"});
    if (action == "fix-keyring")
        return tx({"Odbudowa kluczy pakietów", "Rebuild the package keyring"});
    if (action == "remove-lock")
        return tx({"Usunięcie blokady bazy pacmana", "Remove the pacman database lock"});
    if (action == "refresh-mirrors")
        return tx({"Nowe serwery i pełna synchronizacja z aktualizacją",
                   "New mirrors, forced sync and upgrade"});
    if (action == "enable-network")
        return tx({"Włączenie usług sieci i Bluetooth", "Enable network and Bluetooth services"});
    if (action == "rtc-local")
        return tx({"Zegar sprzętowy w czasie lokalnym", "Hardware clock in local time"});
    if (action == "rtc-utc")
        return tx({"Zegar sprzętowy w UTC", "Hardware clock in UTC"});
    if (action == "clean-cache")
        return tx({"Usunięcie starych pakietów z pamięci podręcznej", "Remove old cached packages"});
    if (action == "remove-orphans")
        return tx({"Usunięcie pakietów: ", "Remove packages: "}) + rest;
    return command.program + ' ' + command.arguments.join(' ');
}

} // namespace

bool PreviewDialog::isNeeded(const QList<Task> &tasks)
{
    return std::any_of(tasks.begin(), tasks.end(), [](const Task &task) {
        return std::any_of(task.commands.begin(), task.commands.end(), isPrivileged);
    });
}

PreviewDialog::PreviewDialog(const QList<Task> &tasks, bool snapshotAvailable, const QString &newsWarningHtml,
                             QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle(tx({"Przed wykonaniem", "Before running"}));
    resize(640, 480);
    auto *layout = new QVBoxLayout(this);

    QStringList summary;
    QStringList commands;
    bool upgrades = false;
    for (const Task &task : tasks) {
        summary << tx(task.title).toHtmlEscaped();
        for (const Command &command : task.commands) {
            summary << "&nbsp;&nbsp;• " + explain(command).toHtmlEscaped();
            commands << command.program + ' ' + command.arguments.join(' ');
            const QString action = actionOf(command);
            upgrades = upgrades || action == "install" || action == "full-upgrade" || action == "enable-multilib"
                       || action == "refresh-mirrors" || action == "setup-ufw" || action == "enable-flathub";
        }
    }

    auto *what = new QLabel(summary.join("<br>"), this);
    what->setWordWrap(true);
    layout->addWidget(what);

    if (upgrades && !newsWarningHtml.isEmpty()) {
        auto *news = new QLabel(newsWarningHtml, this);
        news->setWordWrap(true);
        news->setOpenExternalLinks(true);
        layout->addWidget(news);
    }

    auto *details = new QPlainTextEdit(commands.join('\n'), this);
    details->setReadOnly(true);
    details->setLineWrapMode(QPlainTextEdit::WidgetWidth);
    details->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    layout->addWidget(details, 1);

    m_size = new QLabel(this);
    m_size->setWordWrap(true);
    layout->addWidget(m_size);

    if (upgrades && snapshotAvailable) {
        m_snapshot = new QCheckBox(tx({"Najpierw utwórz migawkę Timeshift (zalecane, może chwilę potrwać)",
                                       "Create a Timeshift snapshot first (recommended, may take a while)"}),
                                   this);
        m_snapshot->setChecked(true);
        layout->addWidget(m_snapshot);
    }

    auto *buttons = new QDialogButtonBox(this);
    auto *run = buttons->addButton(tx({"Wykonaj", "Run"}), QDialogButtonBox::AcceptRole);
    buttons->addButton(tx({"Anuluj", "Cancel"}), QDialogButtonBox::RejectRole);
    run->setDefault(true);
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    layout->addWidget(buttons);

    estimateDownload(tasks);
}

PreviewDialog::~PreviewDialog()
{
    // The size query may still be running; it must not call back into a dying dialog.
    m_query.disconnect(this);
    if (m_query.state() != QProcess::NotRunning) {
        m_query.kill();
        m_query.waitForFinished(1000);
    }
}

bool PreviewDialog::wantsSnapshot() const
{
    return m_snapshot && m_snapshot->isChecked();
}

// pacman -Sp only reads the local databases, so it needs no privileges.
void PreviewDialog::estimateDownload(const QList<Task> &tasks)
{
    QStringList packages;
    bool upgrade = false;
    for (const Task &task : tasks) {
        for (const Command &command : task.commands) {
            if (actionOf(command) == "install")
                packages += command.arguments.mid(2);
            upgrade = upgrade || actionOf(command) == "full-upgrade";
        }
    }
    if (packages.isEmpty() && !upgrade)
        return;

    m_size->setText(tx({"Szacuję rozmiar pobierania…", "Estimating download size…"}));
    connect(&m_query, &QProcess::finished, this, [this](int exitCode, QProcess::ExitStatus status) {
        qint64 bytes = 0;
        const auto lines = m_query.readAllStandardOutput().split('\n');
        for (const QByteArray &line : lines)
            bytes += line.trimmed().toLongLong();
        if (status != QProcess::NormalExit || exitCode != 0)
            m_size->setText(tx({"Rozmiar pobierania: nieznany (nieaktualna baza pakietów).",
                                "Download size: unknown (package database is out of date)."}));
        else
            m_size->setText(tx({"Do pobrania około %1 (według ostatniej synchronizacji).",
                                "About %1 to download (as of the last sync)."})
                                .arg(QLocale().formattedDataSize(bytes, 1)));
    });
    QStringList arguments{upgrade ? "-Sup" : "-Sp", "--print-format", "%s"};
    if (!packages.isEmpty())
        arguments << "--needed" << "--" << packages;
    m_query.start("pacman", arguments);
}
