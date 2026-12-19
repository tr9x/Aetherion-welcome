#include "preview.hpp"

#include "widgets.hpp"

#include <QCheckBox>
#include <QFrame>
#include <QToolButton>
#include <QDir>
#include <QFile>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QStorageInfo>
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
    if (action == "restart-unit")
        return tx({"Naprawa usług z błędem (reset znacznika i ponowne uruchomienie): ",
                   "Repair failed units (clear the failure and restart): "}) + rest;
    if (action == "remove-packages")
        return tx({"Usunięcie pakietów (z niepotrzebnymi zależnościami): ", "Remove packages (with unneeded dependencies): "}) + rest;
    if (action == "setup-printing")
        return tx({"Instalacja CUPS i włączenie drukowania", "Install CUPS and enable printing"});
    if (action == "setup-bluetooth")
        return tx({"Instalacja BlueZ i włączenie Bluetooth", "Install BlueZ and enable Bluetooth"});
    if (action == "setup-power")
        return tx({"Instalacja i włączenie power-profiles-daemon", "Install and enable power-profiles-daemon"});
    if (action == "snapshot")
        return tx({"Migawka systemu w Timeshift", "System snapshot with Timeshift"});
    if (action == "snapshot-list")
        return tx({"Lista migawek Timeshift", "List of Timeshift snapshots"});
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

// Battery warning text, or empty when on mains power or without a battery.
QString batteryWarning()
{
    const QDir supplies("/sys/class/power_supply");
    for (const QString &name : supplies.entryList({"BAT*"}, QDir::Dirs | QDir::NoDotAndDotDot)) {
        const auto read = [&](const char *file) {
            QFile f(supplies.filePath(name + '/' + file));
            return f.open(QIODevice::ReadOnly) ? QString::fromUtf8(f.readAll()).trimmed() : QString();
        };
        const int capacity = read("capacity").toInt();
        if (read("status") == "Discharging" && capacity < 30)
            return tx({"Bateria ma %1% i nie jest ładowana. Podłącz zasilacz: przerwana aktualizacja może "
                       "uszkodzić system.",
                       "Battery is at %1% and not charging. Plug in the charger: an interrupted upgrade can "
                       "break the system."}).arg(capacity);
    }
    return {};
}

void showAurPkgbuild(QWidget *parent)
{
    auto *dialog = new ui::StyledDialog("PKGBUILD: yay (AUR)",
                                        tx({"Przepis, według którego zbudowany zostanie pakiet. Przeczytaj go, "
                                            "zanim zaufasz autorowi.",
                                            "The recipe the package will be built from. Read it before you trust "
                                            "its author."}),
                                        "text-x-script", ui::Tone::Warning, parent);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    dialog->resize(780, 540);
    auto *text = new QPlainTextEdit(tx({"Pobieram…", "Loading…"}), dialog);
    text->setReadOnly(true);
    text->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    dialog->body()->addWidget(text, 1);
    dialog->addButtonStretch();
    dialog->addButton(tx({"Zamknij", "Close"}), ui::StyledDialog::Role::Accept, {}, true);
    auto *network = new QNetworkAccessManager(dialog);
    QNetworkRequest request(QUrl("https://aur.archlinux.org/cgit/aur.git/plain/PKGBUILD?h=yay"));
    request.setTransferTimeout(10000);
    QNetworkReply *reply = network->get(request);
    QObject::connect(reply, &QNetworkReply::finished, dialog, [reply, text] {
        reply->deleteLater();
        text->setPlainText(reply->error() == QNetworkReply::NoError
                               ? QString::fromUtf8(reply->read(512 * 1024))
                               : tx({"Nie udało się pobrać pliku.", "Could not load the file."}));
    });
    dialog->show();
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
    : ui::StyledDialog(tx({"Przed wykonaniem", "Before running"}),
                       tx({"Sprawdź, co program zaraz zrobi. Nic nie zmieni się w systemie, dopóki nie klikniesz "
                           "„Wykonaj”.",
                           "Check what the program is about to do. Nothing changes on the system until you click "
                           "“Run”."}),
                       "dialog-information", ui::Tone::Info, parent)
{
    resize(680, 560);

    QStringList commands;
    bool upgrades = false;
    // What will happen: one card, a heading per task and a bullet per step.
    auto *what = new Card(this);
    auto *whatLayout = new QVBoxLayout(what);
    whatLayout->setContentsMargins(16, 12, 16, 12);
    whatLayout->setSpacing(4);
    for (const Task &task : tasks) {
        auto *heading = new QLabel("<b>" + tx(task.title).toHtmlEscaped() + "</b>", what);
        whatLayout->addWidget(heading);
        for (const Command &command : task.commands) {
            auto *step = new QLabel("•  " + explain(command), what);
            step->setWordWrap(true);
            step->setContentsMargins(12, 0, 0, 0);
            whatLayout->addWidget(step);
            commands << command.program + ' ' + command.arguments.join(' ');
            const QString action = actionOf(command);
            upgrades = upgrades || action == "install" || action == "full-upgrade" || action == "enable-multilib"
                       || action == "refresh-mirrors" || action == "setup-ufw" || action == "enable-flathub";
        }
    }
    body()->addWidget(what);

    if (upgrades && !newsWarningHtml.isEmpty()) {
        auto *news = new ui::Callout(ui::Tone::Warning, newsWarningHtml, this);
        body()->addWidget(news);
    }

    const bool buildsYay = std::any_of(tasks.begin(), tasks.end(), [](const Task &task) {
        return std::any_of(task.commands.begin(), task.commands.end(),
                           [](const Command &c) { return c.program.endsWith("aetherion-build-yay"); });
    });
    if (buildsYay) {
        auto *notice = new ui::Callout(ui::Tone::Warning,
                                       tx({"Pakiety z AUR tworzą użytkownicy i nikt ich oficjalnie nie sprawdza. "
                                           "Przejrzyj plik PKGBUILD przed instalacją.",
                                           "AUR packages are made by users and not officially vetted. "
                                           "Read the PKGBUILD before installing."}), this);
        auto *show = new QPushButton(tx({"Pokaż PKGBUILD", "Show PKGBUILD"}), notice);
        connect(show, &QPushButton::clicked, this, [this] { showAurPkgbuild(this); });
        notice->actions()->addWidget(show);
        body()->addWidget(notice);
    }

    bool blocked = false;
    if (upgrades) {
        const qint64 freeBytes = QStorageInfo::root().bytesAvailable();
        if (freeBytes < 1024LL * 1024 * 1024) {
            body()->addWidget(new ui::Callout(
                ui::Tone::Danger,
                tx({"<b>Na dysku zostało mniej niż 1 GiB.</b> Zwolnij miejsce (zakładka Rozwiązywanie problemów).",
                    "<b>Less than 1 GiB is free.</b> Free some space first (Troubleshooting tab)."}), this));
            blocked = true;
        } else if (freeBytes < 3LL * 1024 * 1024 * 1024) {
            body()->addWidget(new ui::Callout(
                ui::Tone::Warning,
                tx({"<b>Na dysku jest mało miejsca (%1).</b> Duża aktualizacja może się nie zmieścić.",
                    "<b>Disk space is low (%1).</b> A large upgrade might not fit."})
                    .arg(QLocale().formattedDataSize(freeBytes, 1)), this));
        }
        const QString battery = batteryWarning();
        if (!battery.isEmpty())
            body()->addWidget(new ui::Callout(ui::Tone::Warning, battery, this));
    }

    m_size = new QLabel(this);
    m_size->setWordWrap(true);
    m_size->hide();
    body()->addWidget(m_size);

    if (upgrades && snapshotAvailable) {
        m_snapshot = new QCheckBox(tx({"Najpierw utwórz migawkę Timeshift (zalecane, może chwilę potrwać)",
                                       "Create a Timeshift snapshot first (recommended, may take a while)"}),
                                   this);
        m_snapshot->setChecked(true);
        body()->addWidget(m_snapshot);
    }

    // Technical details are folded away: a newcomer does not need them, an expert can open them.
    auto *toggle = new QToolButton(this);
    toggle->setText(tx({"Szczegóły techniczne", "Technical details"}));
    toggle->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    toggle->setArrowType(Qt::RightArrow);
    toggle->setAutoRaise(true);
    toggle->setCheckable(true);
    auto *details = new QPlainTextEdit(commands.join('\n'), this);
    details->setReadOnly(true);
    details->setLineWrapMode(QPlainTextEdit::WidgetWidth);
    details->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    details->setMaximumHeight(140);
    details->hide();
    connect(toggle, &QToolButton::toggled, this, [toggle, details](bool open) {
        toggle->setArrowType(open ? Qt::DownArrow : Qt::RightArrow);
        details->setVisible(open);
    });
    body()->addWidget(toggle, 0, Qt::AlignLeft);
    body()->addWidget(details);
    body()->addStretch(1);

    addButton(tx({"Anuluj", "Cancel"}), Role::Reject);
    addButtonStretch();
    auto *run = addButton(tx({"Wykonaj", "Run"}), Role::Accept, "dialog-ok-apply", true);
    run->setEnabled(!blocked);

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

    m_size->show();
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
