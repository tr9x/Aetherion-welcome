#include "preview.hpp"

#include <QDialogButtonBox>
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
        return tx({"Ponowne uruchomienie usługi z błędem: ", "Restart the failed service: "}) + rest;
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
    auto *dialog = new QDialog(parent);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    dialog->setWindowTitle("PKGBUILD: yay (AUR)");
    dialog->resize(760, 520);
    auto *layout = new QVBoxLayout(dialog);
    auto *text = new QPlainTextEdit(tx({"Pobieram…", "Loading…"}), dialog);
    text->setReadOnly(true);
    text->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    layout->addWidget(text);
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

    const bool buildsYay = std::any_of(tasks.begin(), tasks.end(), [](const Task &task) {
        return std::any_of(task.commands.begin(), task.commands.end(),
                           [](const Command &c) { return c.program.endsWith("aetherion-build-yay"); });
    });
    if (buildsYay) {
        auto *notice = new QLabel(tx({"Pakiety z AUR tworzą użytkownicy i nikt ich oficjalnie nie sprawdza. "
                                      "Przejrzyj plik PKGBUILD przed instalacją.",
                                      "AUR packages are made by users and not officially vetted. "
                                      "Read the PKGBUILD before installing."}), this);
        notice->setWordWrap(true);
        layout->addWidget(notice);
        auto *show = new QPushButton(tx({"Pokaż PKGBUILD z AUR", "Show the PKGBUILD from the AUR"}), this);
        connect(show, &QPushButton::clicked, this, [this] { showAurPkgbuild(this); });
        layout->addWidget(show, 0, Qt::AlignLeft);
    }

    QString warnings;
    bool blocked = false;
    if (upgrades) {
        const qint64 freeBytes = QStorageInfo::root().bytesAvailable();
        if (freeBytes < 1024LL * 1024 * 1024) {
            warnings += tx({"Na dysku zostało mniej niż 1 GiB. Zwolnij miejsce (zakładka Rozwiązywanie problemów).",
                            "Less than 1 GiB is free. Free some space first (Troubleshooting tab)."}) + "<br>";
            blocked = true;
        } else if (freeBytes < 3LL * 1024 * 1024 * 1024) {
            warnings += tx({"Na dysku jest mało miejsca (%1). Duża aktualizacja może się nie zmieścić.",
                            "Disk space is low (%1). A large upgrade might not fit."})
                            .arg(QLocale().formattedDataSize(freeBytes, 1)) + "<br>";
        }
        const QString battery = batteryWarning();
        if (!battery.isEmpty())
            warnings += battery;
    }
    if (!warnings.isEmpty()) {
        auto *label = new QLabel("<b>" + warnings + "</b>", this);
        label->setWordWrap(true);
        layout->addWidget(label);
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
    run->setEnabled(!blocked);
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
