#include "pages.hpp"

#include "targets.hpp"

#include "config.hpp"

#include <QDesktopServices>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLocale>
#include <QMessageBox>
#include <QProcess>
#include <QSysInfo>
#include <QToolButton>
#include <QTimer>
#include <QUrl>

#include <algorithm>

namespace {

// Horizontal card: icon, title + description, then whatever the caller appends.
struct Row {
    Card *card;
    QHBoxLayout *layout;
    QLabel *title;
    QLabel *description;
};

Row makeRow(const QString &icon, QWidget *parent)
{
    auto *card = new Card(parent);
    auto *layout = new QHBoxLayout(card);
    layout->setContentsMargins(14, 12, 14, 12);
    layout->setSpacing(14);
    layout->addWidget(makeIcon(icon, 32, card), 0, Qt::AlignTop);
    auto *texts = new QVBoxLayout;
    auto *title = makeLabel(card, 1.05, true);
    auto *description = makeLabel(card);
    texts->addWidget(title);
    texts->addWidget(description);
    layout->addLayout(texts, 1);
    return {card, layout, title, description};
}

} // namespace

// ---------------------------------------------------------------- Page

void Page::attachHelp(Card *card, const Text &title, const Text &body)
{
    addHelpButton(qobject_cast<QHBoxLayout *>(card->layout()), card, title, body);
}

QStringList Page::optionsWithoutHelp() const
{
    QStringList missing;
    for (const SearchEntry &entry : m_entries)
        if (!entry.card->findChild<HelpButton *>())
            missing << QString::fromUtf8(entry.title.pl);
    return missing;
}

Page::Page(const Text &title, const Text &subtitle, QWidget *parent) : QScrollArea(parent)
{
    setWidgetResizable(true);
    setFrameShape(QFrame::NoFrame);
    m_content = new QWidget;
    m_layout = new QVBoxLayout(m_content);
    m_layout->setContentsMargins(24, 18, 24, 18);
    m_layout->setSpacing(10);
    setWidget(m_content);

    auto *heading = makeLabel(m_content, 1.6, true);
    auto *lead = makeLabel(m_content);
    bindText(heading, title);
    bindText(lead, subtitle);
    m_layout->addWidget(heading);
    m_layout->addWidget(lead);
    m_layout->addSpacing(6);
}

void Page::bind(const std::function<void()> &setter)
{
    m_bindings.append(setter);
    setter();
}

void Page::bindText(QLabel *label, const Text &text)
{
    bind([label, text] { label->setText(tx(text)); });
}

void Page::bindText(QAbstractButton *button, const Text &text, const Text &tooltip)
{
    bind([button, text, tooltip] {
        button->setText(tx(text));
        button->setToolTip(tx(tooltip));
    });
}

void Page::retranslateUi()
{
    for (const auto &setter : std::as_const(m_bindings))
        setter();
}

void Page::reveal(Card *card, Card::Attention kind)
{
    // Let the stacked widget lay the page out and finish its fade-in before scrolling and pulsing.
    QTimer::singleShot(0, this, [this, card, kind] {
        ensureWidgetVisible(card, 0, 80);
        pulse(card, kind);
    });
}

void Page::pulse(Card *card, Card::Attention kind)
{
    QTimer::singleShot(220, card, [card, kind] { card->pulse(kind); });
}

const SearchEntry *Page::findOption(const QString &title) const
{
    // Titles are UTF-8 literals; QLatin1String here would break every title with a Polish letter.
    for (const SearchEntry &entry : m_entries)
        if (title == QString::fromUtf8(entry.title.pl))
            return &entry;
    return nullptr;
}

bool Page::revealOption(const QString &title, Card::Attention kind)
{
    if (const SearchEntry *entry = findOption(title)) {
        reveal(entry->card, kind);
        return true;
    }
    qWarning("No option called \"%s\" on this page", qPrintable(title));
    return false;
}

void Page::applyState(const SystemState &) {}
void Page::setBusy(bool) {}

// ---------------------------------------------------------------- Welcome

WelcomePage::WelcomePage(QWidget *parent)
    : Page({"Powitanie", "Start"},
           {"Stan systemu i najważniejsze skróty.", "System status and the main shortcuts."}, parent)
{
    auto *hero = new Card(m_content, Card::Style::Accent);
    auto *heroLayout = new QHBoxLayout(hero);
    heroLayout->setContentsMargins(22, 20, 22, 20);
    heroLayout->setSpacing(20);
    // The logo has thin, light strokes, so it sits on a plate that follows the theme (white or dark).
    auto *logoPlate = new Card(hero);
    logoPlate->setFixedSize(100, 100);
    auto *plateLayout = new QVBoxLayout(logoPlate);
    plateLayout->setContentsMargins(0, 0, 0, 0);
    auto *logo = new QLabel(logoPlate);
    logo->setPixmap(QIcon(":/aetherion-welcome.svg").pixmap(QSize(80, 80), logo->devicePixelRatioF()));
    logo->setAlignment(Qt::AlignCenter);
    plateLayout->addWidget(logo);
    heroLayout->addWidget(logoPlate, 0, Qt::AlignTop);
    auto *texts = new QVBoxLayout;
    texts->setSpacing(8);
    auto *name = makeLabel(hero, 1.8, true);
    bindText(name, {"Witaj w Aetherion Linux", "Welcome to Aetherion Linux"});
    auto *intro = makeLabel(hero);
    m_live = isLiveSession();
    if (m_live)
        bindText(intro, {"Działasz z nośnika Live. Zmiany znikną po restarcie, dopóki nie zainstalujesz systemu.",
                         "You are running the Live medium. Changes are lost on reboot until you install."});
    else
        bindText(intro, {"System oparty na Arch Linuxie, z zawsze świeżymi pakietami.",
                         "An Arch Linux based system with always-fresh packages."});
    m_progressText = makeLabel(hero, 1.0, true);
    for (QLabel *label : {name, intro, m_progressText})
        label->setForegroundRole(QPalette::HighlightedText);
    m_progress = new QProgressBar(hero);
    m_progress->setTextVisible(false);
    m_progress->setFixedHeight(8);
    // Inverted colours keep the bar visible on top of the accent background.
    m_progress->setStyleSheet("QProgressBar { border: none; border-radius: 4px; background: rgba(0,0,0,70); }"
                              "QProgressBar::chunk { border-radius: 4px; background: palette(highlighted-text); }");
    auto *buttons = new QHBoxLayout;
    m_continue = new QPushButton(hero);
    m_continue->setIcon(themeIcon("system-run"));
    connect(m_continue, &QPushButton::clicked, this, [this] { emit navigate(page::FirstSteps, {}); });
    auto *settings = new QPushButton(hero);
    settings->setIcon(themeIcon("preferences-system"));
    bindText(settings, {"Ustawienia systemowe KDE", "KDE System Settings"},
             {"Otwiera systemsettings", "Opens systemsettings"});
    connect(settings, &QPushButton::clicked, this, [this] {
        if (!QProcess::startDetached("systemsettings", {}))
            emit notify({"Nie znaleziono programu systemsettings.", "systemsettings was not found."});
    });
    if (m_live) {
        auto *installer = new QPushButton(hero);
        installer->setIcon(themeIcon("system-software-install"));
        installer->setDefault(true);
        bindText(installer, {"Zainstaluj Aetherion Linux", "Install Aetherion Linux"},
                 {"Uruchamia instalator systemu", "Starts the system installer"});
        connect(installer, &QPushButton::clicked, this, [this] {
            const QStringList command = installerCommand();
            if (command.isEmpty() || !QProcess::startDetached(command.first(), command.mid(1)))
                emit notify({"Nie znaleziono instalatora systemu.", "No system installer was found."});
        });
        buttons->addWidget(installer);
    }
    buttons->addWidget(m_continue);
    buttons->addWidget(settings);
    buttons->addStretch();
    texts->addWidget(name);
    texts->addWidget(intro);
    texts->addWidget(m_progressText);
    texts->addWidget(m_progress);
    texts->addLayout(buttons);
    heroLayout->addLayout(texts, 1);
    m_layout->addWidget(hero);

    auto *grid = new CardGrid(250, 2, m_content);
    m_updates = addTile(grid, "system-software-update", {"Aktualizacje", "Updates"}, page::FirstSteps,
                        target::Upgrade);
    m_disk = addTile(grid, "drive-harddisk", {"Dysk systemowy", "System disk"}, page::Troubleshoot,
                     target::DiskFull);
    m_firewall = addTile(grid, "security-high", {"Zapora sieciowa", "Firewall"}, page::FirstSteps,
                         target::Firewall);
    m_snapshots = addTile(grid, "document-save", {"Migawki (Timeshift)", "Snapshots (Timeshift)"}, page::FirstSteps,
                          target::Snapshots);
    m_layout->addWidget(grid);

    auto *shortcuts = new CardGrid(250, 2, m_content);
    const auto addShortcut = [&](const QString &icon, const Text &title, const Text &text, int page) {
        const Tile tile = addTile(shortcuts, icon, title, page);
        tile.value->hide();
        bindText(tile.hint, text);
    };
    addShortcut("system-software-install", {"Instalator programów", "Software Installer"},
                {"Popularne aplikacje w jednym miejscu", "Popular applications in one place"}, page::Software);
    addShortcut("tools-wizard", {"Rozwiązywanie problemów", "Troubleshooting"},
                {"Gotowe naprawy typowych usterek", "Ready-made fixes for common faults"}, page::Troubleshoot);
    m_layout->addWidget(shortcuts);

    if (m_live) {
        // Nothing to configure or upgrade on a medium that forgets everything at reboot.
        for (QWidget *widget : {static_cast<QWidget *>(m_progressText), static_cast<QWidget *>(m_progress),
                                static_cast<QWidget *>(m_continue)})
            widget->hide();
        grid->hide();
        shortcuts->findChildren<Card *>(Qt::FindDirectChildrenOnly).first()->hide();
        shortcuts->reflow();
    }

    m_system = makeLabel(m_content);
    m_system->setTextInteractionFlags(Qt::TextSelectableByMouse);
    m_system->setForegroundRole(QPalette::WindowText);
    m_layout->addSpacing(4);
    m_layout->addWidget(m_system);
    m_layout->addStretch();
    bind([this] { refresh(); });
}

WelcomePage::Tile WelcomePage::addTile(CardGrid *grid, const QString &icon, const Text &title, int page,
                                       const char *option)
{
    auto *card = new Card(grid);
    card->setClickable(true);
    auto *layout = new QHBoxLayout(card);
    layout->setContentsMargins(16, 14, 16, 14);
    layout->setSpacing(14);
    layout->addWidget(makeIcon(icon, 40, card), 0, Qt::AlignTop);
    auto *texts = new QVBoxLayout;
    texts->setSpacing(2);
    auto *heading = makeLabel(card);
    bindText(heading, title);
    auto *value = makeLabel(card, 1.25, true);
    auto *hint = makeLabel(card);
    texts->addWidget(heading);
    texts->addWidget(value);
    texts->addWidget(hint);
    layout->addLayout(texts, 1);
    connect(card, &Card::clicked, this, [this, page, option] { emit navigate(page, option ? QString::fromUtf8(option) : QString()); });
    bind([card, title] { card->setAccessibleName(tx(title)); });
    grid->add(card);
    return {card, value, hint};
}

void WelcomePage::setProgress(int done, int total)
{
    m_done = done;
    m_total = total;
    refresh();
}

void WelcomePage::applyState(const SystemState &state)
{
    m_state = state;
    m_known = true;
    refresh();
}

void WelcomePage::refresh()
{
    const bool complete = m_total > 0 && m_done == m_total;
    m_progress->setRange(0, std::max(m_total, 1));
    m_progress->setValue(m_done);
    if (!m_known)
        m_progressText->setText(tx({"Sprawdzam konfigurację…", "Checking the setup…"}));
    else
        m_progressText->setText(tx({"Konfiguracja: %1 z %2 zalecanych kroków",
                                    "Setup: %1 of %2 recommended steps"}).arg(m_done).arg(m_total));
    m_continue->setText(complete ? tx({"Pierwsze kroki", "First Steps"})
                                 : tx({"Dokończ konfigurację", "Finish setting up"}));

    const QString checking = tx({"Sprawdzam…", "Checking…"});
    const auto show = [&](const Tile &tile, const QString &value, const QString &hint) {
        tile.value->setText(m_known ? value : checking);
        tile.hint->setText(m_known ? hint : QString());
    };

    // pacman -Qu only knows what the last database sync brought in.
    if (m_state.pendingUpdates > 0)
        show(m_updates, tx({"Czeka: %1", "Pending: %1"}).arg(m_state.pendingUpdates),
             tx({"Według ostatniej synchronizacji", "As of the last sync"}));
    else if (m_state.recentlyUpgraded)
        show(m_updates, tx({"Aktualny", "Up to date"}),
             tx({"Aktualizowany w ostatnich 7 dniach", "Upgraded within the last 7 days"}));
    else
        show(m_updates, tx({"Zaktualizuj", "Upgrade now"}),
             tx({"Brak aktualizacji od co najmniej 7 dni", "No upgrade for at least 7 days"}));

    show(m_disk, tx({"%1 wolne", "%1 free"}).arg(QLocale().formattedDataSize(m_state.diskFreeBytes, 1)),
         tx({"Zajęte w %1%", "%1% used"}).arg(m_state.diskUsedPercent));

    if (m_state.firewalld)
        show(m_firewall, tx({"Włączona", "Enabled"}), "firewalld");
    else if (m_state.firewall)
        show(m_firewall, tx({"Włączona", "Enabled"}), "ufw");
    else
        show(m_firewall, tx({"Wyłączona", "Disabled"}), tx({"Kliknij, aby włączyć", "Click to enable"}));

    if (m_state.installed.contains("timeshift"))
        show(m_snapshots, tx({"Zainstalowany", "Installed"}),
             tx({"Sprawdź w Timeshift, czy masz migawkę", "Check in Timeshift that a snapshot exists"}));
    else
        show(m_snapshots, tx({"Brak programu", "Not installed"}),
             tx({"Kliknij, aby zainstalować", "Click to install"}));

    const QString plasma = !m_known ? QStringLiteral("…")
                           : m_state.plasmaVersion.isEmpty() ? tx({"nie wykryto", "not detected"})
                                                             : m_state.plasmaVersion;
    m_system->setText(QString("Linux %1  ·  KDE Plasma %2  ·  %3  ·  %4")
                          .arg(QSysInfo::kernelVersion(), plasma, QSysInfo::currentCpuArchitecture(),
                               QSysInfo::machineHostName()));
}

// ---------------------------------------------------------------- First steps

FirstStepsPage::FirstStepsPage(QWidget *parent)
    : Page({"Pierwsze kroki", "First Steps"},
           {"Najważniejsze czynności po instalacji. Każda, która zmienia system, poprosi o hasło administratora.",
            "The essentials after installing. Anything that changes the system asks for the administrator password."},
           parent)
{
    m_runAll = new QPushButton(m_content);
    m_runAll->setIcon(themeIcon("media-playback-start"));
    bindText(m_runAll, {"Wykonaj wszystkie zalecane", "Run all recommended"},
             {"Uruchamia po kolei zalecane, jeszcze niewykonane kroki",
              "Runs every recommended step that is not done yet, in order"});
    connect(m_runAll, &QPushButton::clicked, this, &FirstStepsPage::runRecommended);
    auto *runAllRow = new QHBoxLayout;
    runAllRow->addWidget(m_runAll);
    addHelpButton(runAllRow, m_content, {"Wykonaj wszystkie zalecane", "Run all recommended"}, {}, Qt::AlignVCenter);
    runAllRow->addStretch();
    m_layout->addLayout(runAllRow);

    const auto install = [](const QStringList &packages) { return rootCommand("install", packages); };
    const auto has = [](const QStringList &packages) {
        return [packages](const SystemState &s) { return s.hasAll(packages); };
    };

    // Order matters: mirrors first, then the full upgrade, then installations.
    addStep("preferences-system-performance", {"Przyspieszenie pacmana", "Speed up pacman"},
            {"Równoległe pobieranie, kolory i najszybsze serwery HTTPS (reflector).",
             "Parallel downloads, colours and the fastest HTTPS mirrors (reflector)."},
            {rootCommand("tune-pacman")}, [](const SystemState &s) { return s.pacmanTuned; });
    addStep("system-software-update", {"Pełna aktualizacja systemu", "Full system upgrade"},
            {"Aktualizuje klucze i wszystkie pakiety, które mogły się zestarzeć w obrazie ISO.",
             "Updates the keys and every package that went stale on the ISO."},
            {rootCommand("full-upgrade")}, [](const SystemState &s) { return s.systemUpToDate; });
    addStep("applications-games", {"Repozytorium multilib (32-bit)", "multilib repository (32-bit)"},
            {"Potrzebne dla Steam, Wine i wielu gier. Włącza repozytorium i aktualizuje system.",
             "Needed by Steam, Wine and many games. Enables the repository and upgrades."},
            {rootCommand("enable-multilib")}, [](const SystemState &s) { return s.multilib; }, false);
    addStep("package-x-generic", {"Pomocnik AUR (yay)", "AUR helper (yay)"},
            {"Pakiety społeczności z Arch User Repository. Uwaga: tworzą je użytkownicy i nikt ich oficjalnie "
             "nie sprawdza. Kompilacja trwa kilka minut.",
             "Community packages from the Arch User Repository. Note: they are user-made and not officially "
             "vetted. Building takes a few minutes."},
            {install({"base-devel", "git", "go"}), {HELPER_DIR "/aetherion-build-yay", {}}},
            has({"yay"}), false);
    addStep("security-high", {"Zapora sieciowa (ufw)", "Firewall (ufw)"},
            {"Blokuje połączenia przychodzące. Zostawia otwarte porty KDE Connect, jeśli jest zainstalowany. "
             "Jeśli łączysz się przez SSH, najpierw dodaj dla niego wyjątek.",
             "Blocks incoming connections. Keeps KDE Connect ports open if it is installed. "
             "If you log in over SSH, add an exception for it first."},
            {rootCommand("setup-ufw")}, [](const SystemState &s) { return s.firewall; });
    addStep("document-save", {"Migawki systemu (Timeshift)", "System snapshots (Timeshift)"},
            {"Pozwala cofnąć system po nieudanej aktualizacji. Po instalacji uruchom Timeshift i utwórz "
             "pierwszą migawkę, sama instalacja niczego nie zapisuje.",
             "Roll back after a bad update. After installing, open Timeshift and create the first snapshot; "
             "installing alone saves nothing."},
            {install({"timeshift"})}, has({"timeshift"}));
    const QStringList media{"noto-fonts", "noto-fonts-emoji", "ttf-dejavu", "ttf-liberation", "ffmpeg",
                            "gst-libav", "gst-plugins-good", "gst-plugins-bad", "gst-plugins-ugly"};
    addStep("applications-multimedia", {"Czcionki i kodeki", "Fonts and codecs"},
            {"Czytelne czcionki (Noto, DejaVu, Liberation) oraz odtwarzanie audio i wideo.",
             "Readable fonts (Noto, DejaVu, Liberation) plus audio and video playback."},
            {install(media)}, has(media));
    const GpuSetup gpu = detectGpuSetup();
    addStep("video-display", {"Sterowniki karty graficznej", "Graphics drivers"},
            gpu.legacyNvidia
                ? Text{"Wykryto starszą kartę NVIDIA (sprzed serii GTX 16/RTX 20). Arch nie ma dla niej już "
                       "sterownika w repozytoriach, więc zostanie otwarty sterownik nouveau.",
                       "Older NVIDIA card detected (before GTX 16/RTX 20). Arch no longer ships a driver for it, "
                       "so the open nouveau driver is used."}
                : Text{"Instaluje sterowniki dobrane do wykrytej karty. Po instalacji uruchom ponownie komputer.",
                       "Installs drivers matching the detected card. Restart the computer afterwards."},
            {install(gpu.packages)}, has(gpu.packages), false);
    addStep("system-software-install", {"Flatpak i Flathub", "Flatpak and Flathub"},
            {"Drugie źródło programów. Po włączeniu przeglądaj je w aplikacji Discover.",
             "A second source of apps. Once enabled, browse them in Discover."},
            {rootCommand("enable-flathub")}, [](const SystemState &s) { return s.flathub; }, false);
    m_layout->addStretch();
    bind([this] { refreshBadges(); });
}

void FirstStepsPage::addStep(const QString &icon, const Text &title, const Text &description,
                             const QList<Command> &commands,
                             const std::function<bool(const SystemState &)> &isDone, bool recommended)
{
    const Row row = makeRow(icon, m_content);
    bindText(row.title, title);
    bind([label = row.description, description, recommended] {
        const QString prefix = recommended ? QString() : tx({"Opcjonalne. ", "Optional. "});
        label->setText(prefix + tx(description));
    });
    auto *badge = new Badge(row.card);
    auto *button = new QPushButton(row.card);
    button->setIcon(themeIcon("system-run"));
    bindText(button, {"Wykonaj", "Run"}, description);
    row.layout->addWidget(badge, 0, Qt::AlignVCenter);
    row.layout->addWidget(button, 0, Qt::AlignVCenter);
    connect(button, &QPushButton::clicked, this,
            [this, title, commands] { emit runRequested({Task{title, commands}}); });
    m_layout->addWidget(row.card);
    m_steps.append({title, commands, isDone, recommended, false, badge, button});
    attachHelp(row.card, title);
    m_entries.append({title, description, icon, row.card});
}

void FirstStepsPage::refreshBadges()
{
    for (const Step &step : std::as_const(m_steps)) {
        if (!m_known)
            step.badge->setState(Badge::Kind::Neutral, tx({"Sprawdzam…", "Checking…"}));
        else if (step.done)
            step.badge->setState(Badge::Kind::Success, tx({"Gotowe", "Done"}));
        else
            step.badge->setState(Badge::Kind::Warning, tx({"Do wykonania", "To do"}));
    }
}

void FirstStepsPage::applyState(const SystemState &state)
{
    m_known = true;
    for (Step &step : m_steps)
        step.done = step.isDone(state);
    refreshBadges();

    int done = 0;
    int total = 0;
    for (const Step &step : std::as_const(m_steps)) {
        if (step.recommended) {
            ++total;
            done += step.done ? 1 : 0;
        }
    }
    emit progressChanged(done, total);
}

void FirstStepsPage::setBusy(bool busy)
{
    m_runAll->setEnabled(!busy);
    for (const Step &step : std::as_const(m_steps))
        step.button->setEnabled(!busy);
}

void FirstStepsPage::runRecommended()
{
    if (!m_known)
        return;
    QList<Task> tasks;
    for (const Step &step : std::as_const(m_steps)) {
        if (step.recommended && !step.done) {
            tasks.append({step.title, step.commands});
        }
    }
    if (tasks.isEmpty()) {
        QMessageBox::information(this, tx({"Wszystko gotowe", "All done"}),
                                 tx({"Wszystkie zalecane kroki są już wykonane.",
                                     "Every recommended step is already done."}));
        return;
    }
    emit runRequested(tasks); // the preview dialog asks for confirmation
}

// ---------------------------------------------------------------- Software

SoftwarePage::SoftwarePage(QWidget *parent)
    : Page({"Instalator programów", "Software Installer"},
           {"Zaznacz programy i kliknij „Zainstaluj wybrane”. Programy pochodzą z oficjalnych repozytoriów "
            "(system zostanie przy okazji zaktualizowany) lub z Flathub. Kosz na zainstalowanym programie go usuwa.",
            "Tick the apps and press Install selected. Apps come from the official repositories "
            "(the system is upgraded at the same time) or from Flathub. The bin icon on an installed app removes it."}, parent)
{
    const Catalog &catalog = appCatalog();
    if (!catalog.bundles.isEmpty()) {
        auto *label = makeLabel(m_content, 1.2, true);
        bindText(label, {"Zestawy", "Bundles"});
        m_layout->addSpacing(4);
        m_layout->addWidget(label);
        auto *bundles = new CardGrid(270, 4, m_content);
        m_layout->addWidget(bundles);
        for (const Bundle &bundle : catalog.bundles) {
            auto *card = new Card(bundles);
            card->setClickable(true);
            auto *layout = new QHBoxLayout(card);
            layout->setContentsMargins(14, 12, 12, 12);
            layout->setSpacing(12);
            layout->addWidget(makeIcon(bundle.icon, 40, card), 0, Qt::AlignTop);
            auto *texts = new QVBoxLayout;
            auto *title = makeLabel(card, 1.05, true);
            bindText(title, bundle.title);
            auto *text = makeLabel(card);
            bindText(text, bundle.description);
            texts->addWidget(title);
            texts->addWidget(text);
            layout->addLayout(texts, 1);
            card->setToolTip(tx({"Kliknij, aby zaznaczyć lub odznaczyć cały zestaw", "Click to select or clear the whole bundle"}));
            connect(card, &Card::clicked, this, [this, bundle] { selectBundle(bundle); });
            bundles->add(card);
            attachHelp(card, bundle.title, bundle.help);
            m_entries.append({bundle.title, bundle.description, bundle.icon, card});
        }
    }
    for (const Category &section : catalog.categories) {
        auto *label = makeLabel(m_content, 1.2, true);
        bindText(label, section.title);
        m_layout->addSpacing(8);
        m_layout->addWidget(label);
        auto *grid = new CardGrid(270, 3, m_content);
        m_layout->addWidget(grid);
        for (const CatalogApp &app : section.apps)
            addApp(grid, app, section.icon);
    }

    // The main window places this footer under the page, so it never scrolls away.
    m_footer = new QWidget;
    auto *footerLayout = new QHBoxLayout(m_footer);
    footerLayout->setContentsMargins(24, 8, 24, 10);
    footerLayout->addStretch();
    m_install = new QPushButton(m_footer);
    m_install->setIcon(themeIcon("system-software-install"));
    connect(m_install, &QPushButton::clicked, this, &SoftwarePage::installSelected);
    footerLayout->addWidget(m_install);
    m_layout->addStretch();
    bind([this] { refresh(); });
}

void SoftwarePage::addApp(CardGrid *grid, const CatalogApp &app, const QString &fallback)
{
    auto *card = new Card(grid);
    auto *layout = new QHBoxLayout(card);
    layout->setContentsMargins(14, 12, 12, 12);
    layout->setSpacing(12);
    layout->addWidget(makeIcon(app.icon, 40, card, fallback), 0, Qt::AlignTop);
    auto *texts = new QVBoxLayout;
    auto *title = makeLabel(card, 1.05, true);
    title->setText(app.name);
    auto *text = makeLabel(card);
    bindText(text, app.description);
    auto *badge = new Badge(card);
    badge->hide();
    texts->addWidget(title);
    texts->addWidget(text);
    texts->addWidget(badge);
    texts->addStretch();
    layout->addLayout(texts, 1);
    auto *check = new QCheckBox(card);
    check->setFocusPolicy(Qt::NoFocus); // the card itself takes keyboard focus
    check->setAccessibleName(app.name);
    layout->addWidget(check, 0, Qt::AlignTop);
    auto *remove = new QToolButton(card);
    remove->setIcon(themeIcon("edit-delete"));
    remove->setAutoRaise(true);
    remove->setVisible(false);
    remove->setToolTip(tx({"Odinstaluj", "Uninstall"}));
    remove->setAccessibleName(tx({"Odinstaluj ", "Uninstall "}) + app.name);
    layout->addWidget(remove, 0, Qt::AlignTop);
    card->setToolTip(app.flatpak.isEmpty() ? "pacman: " + app.packages.join(' ') : "Flatpak: " + app.flatpak);
    card->setAccessibleName(app.name);
    card->setClickable(true);
    connect(card, &Card::clicked, check, &QCheckBox::toggle);
    connect(check, &QCheckBox::toggled, this, &SoftwarePage::refresh);
    grid->add(card);
    const int index = static_cast<int>(m_apps.size());
    connect(remove, &QToolButton::clicked, this, [this, index] { removeApp(index); });
    App entry;
    entry.name = app.name;
    entry.packages = app.packages;
    entry.flatpak = app.flatpak;
    entry.remove = remove;
    entry.card = card;
    entry.check = check;
    entry.badge = badge;
    entry.multilib = app.multilib;
    entry.vulkan32 = app.vulkan32;
    m_apps.append(entry);
    const QString shown = QIcon::hasThemeIcon(app.icon) ? app.icon : fallback;
    attachHelp(card, app.title, app.help);
    m_entries.append({app.title, app.description, shown, card});
}

void SoftwarePage::refresh()
{
    int selected = 0;
    for (const App &entry : std::as_const(m_apps)) {
        entry.check->setVisible(!entry.installed);
        entry.card->setClickable(!entry.installed);
        entry.card->setSelected(!entry.installed && entry.check->isChecked());
        entry.badge->setVisible(entry.installed);
        entry.remove->setVisible(entry.installed);
        entry.remove->setEnabled(!m_busy);
        if (entry.installed)
            entry.badge->setState(Badge::Kind::Success, tx({"Zainstalowano", "Installed"}));
        else if (entry.check->isChecked())
            ++selected;
    }
    if (m_install) {
        m_install->setText(tx({"Zainstaluj wybrane", "Install selected"}) + QString(" (%1)").arg(selected));
        m_install->setToolTip(tx({"Skrót: Ctrl+Enter", "Shortcut: Ctrl+Return"}));
        m_install->setShortcut(QKeySequence("Ctrl+Return"));
        m_install->setEnabled(selected > 0 && m_known && !m_busy);
    }
}

void SoftwarePage::applyState(const SystemState &state)
{
    m_known = true;
    m_multilib = state.multilib;
    m_flathub = state.flathub;
    for (App &entry : m_apps) {
        entry.installed = entry.flatpak.isEmpty() ? state.hasAll(entry.packages) : state.flatpaks.contains(entry.flatpak);
        if (entry.installed)
            entry.check->setChecked(false);
    }
    refresh();
}

void SoftwarePage::setBusy(bool busy)
{
    m_busy = busy;
    refresh();
}

void SoftwarePage::installSelected()
{
    QStringList packages;
    QStringList flatpaks;
    bool needsMultilib = false;
    bool needsVulkan32 = false;
    for (const App &entry : std::as_const(m_apps)) {
        if (entry.installed || !entry.check->isChecked())
            continue;
        packages += entry.packages;
        if (!entry.flatpak.isEmpty())
            flatpaks << entry.flatpak;
        needsMultilib = needsMultilib || entry.multilib;
        needsVulkan32 = needsVulkan32 || entry.vulkan32;
    }
    if (packages.isEmpty() && flatpaks.isEmpty())
        return;

    if (needsMultilib && !m_multilib) {
        QMessageBox::warning(this, tx({"Potrzebne multilib", "multilib required"}),
                             tx({"Wybrane programy wymagają repozytorium multilib. Włącz je w „Pierwszych krokach”.",
                                 "The selected apps need the multilib repository. Enable it in First Steps."}));
        return;
    }
    if (!flatpaks.isEmpty() && !m_flathub) {
        QMessageBox::warning(this, tx({"Potrzebny Flathub", "Flathub required"}),
                             tx({"Wybrane programy pochodzą z Flathub. Włącz „Flatpak i Flathub” w „Pierwszych krokach”.",
                                 "The selected apps come from Flathub. Enable Flatpak and Flathub in First Steps."}));
        return;
    }
    // Pick the 32-bit Vulkan driver explicitly, otherwise --noconfirm takes pacman's first choice.
    if (needsVulkan32)
        packages.prepend(gpuVulkanPackage32());

    QList<Task> tasks;
    if (!packages.isEmpty())
        tasks.append({{"Instalacja programów", "Installing software"}, {rootCommand("install", packages)}});
    if (!flatpaks.isEmpty()) {
        Task task{{"Instalacja programów z Flathub", "Installing apps from Flathub"}, {}};
        for (const QString &id : std::as_const(flatpaks))
            task.commands.append({"flatpak", {"install", "-y", "--noninteractive", "flathub", id}});
        tasks.append(task);
    }
    emit runRequested(tasks);
}

void SoftwarePage::removeApp(int index)
{
    const App &entry = m_apps.at(index);
    const QString what = entry.flatpak.isEmpty() ? entry.packages.join(", ") : entry.flatpak;
    const auto answer = QMessageBox::question(
        this, tx({"Odinstalować %1?", "Uninstall %1?"}).arg(entry.name),
        tx({"Zostanie usunięte: %1\n\nRazem z zależnościami, których nic już nie używa. Twoje ustawienia i "
            "pliki w katalogu domowym zostają.",
            "This will remove: %1\n\nTogether with dependencies nothing else uses. Your settings and files "
            "in your home folder are kept."}).arg(what),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (answer != QMessageBox::Yes)
        return;
    const Text title{"Usuwanie programu", "Removing software"};
    if (entry.flatpak.isEmpty())
        emit runRequested({Task{title, {rootCommand("remove-packages", entry.packages)}}});
    else
        emit runRequested({Task{title, {{"flatpak", {"uninstall", "-y", "--noninteractive", entry.flatpak}}}}});
}

void SoftwarePage::selectBundle(const Bundle &bundle)
{
    QList<App *> members;
    for (App &entry : m_apps)
        if (!entry.installed && bundle.apps.contains(entry.name))
            members.append(&entry);
    // A second click clears the bundle again.
    const bool allSelected = std::all_of(members.cbegin(), members.cend(), [](const App *e) { return e->check->isChecked(); });
    for (App *entry : std::as_const(members))
        entry->check->setChecked(!allSelected);
}

// ---------------------------------------------------------------- Troubleshooting

TroubleshootPage::TroubleshootPage(QWidget *parent)
    : Page({"Rozwiązywanie problemów", "Troubleshooting"},
           {"Gotowe naprawy najczęstszych kłopotów. Przeczytaj „Kiedy użyć?” przed kliknięciem.",
            "Ready-made fixes for common problems. Read “When to use it” before clicking."}, parent)
{
    const auto simple = [this](const QString &icon, const Text &title, const Text &when,
                               const QList<Command> &commands) {
        addFix(icon, title, when, [this, title, commands] { emit runRequested({Task{title, commands}}); });
    };
    const auto userShell = [](const char *script) {
        return Command{"bash", {"-c", QString::fromLatin1(script)}};
    };

    simple("dialog-password", {"Błędy kluczy PGP", "PGP key errors"},
           {"Kiedy użyć? Instalacja kończy się „invalid or corrupted package” lub błędem podpisu, "
            "zwykle po instalacji ze starszego ISO. Potem wykonaj pełną aktualizację.",
            "When to use it: installs fail with “invalid or corrupted package” or a signature error, "
            "typically after installing from an old ISO. Run a full upgrade afterwards."},
           {rootCommand("fix-keyring")});
    simple("object-unlocked", {"Zablokowana baza pacmana", "Locked pacman database"},
           {"Kiedy użyć? Komunikat „unable to lock database” po przerwanej aktualizacji. "
            "Blokada zostanie usunięta tylko, gdy żaden menedżer pakietów nie działa.",
            "When to use it: “unable to lock database” after an interrupted update. "
            "The lock is removed only if no package manager is running."},
           {rootCommand("remove-lock")});
    simple("network-server", {"Błędy 404 i wolne serwery", "404 errors and slow mirrors"},
           {"Kiedy użyć? „File not found” przy pobieraniu lub bardzo wolne aktualizacje. "
            "Odświeża serwery i wymusza pełną synchronizację z aktualizacją.",
            "When to use it: “File not found” while downloading, or very slow updates. "
            "Refreshes mirrors, then forces a full sync and upgrade."},
           {rootCommand("refresh-mirrors")});
    simple("audio-volume-muted", {"Brak dźwięku (PipeWire)", "No sound (PipeWire)"},
           {"Kiedy użyć? Po instalacji nie słychać dźwięku albo nie widać urządzeń audio.",
            "When to use it: no sound or no audio devices after installation."},
           {{"systemctl", {"--user", "enable", "--now", "pipewire", "pipewire-pulse", "wireplumber"}},
            {"systemctl", {"--user", "restart", "pipewire", "pipewire-pulse", "wireplumber"}}});
    simple("network-wireless", {"Brak sieci, Wi-Fi lub Bluetooth", "No network, Wi-Fi or Bluetooth"},
           {"Kiedy użyć? Nie widać sieci Wi-Fi albo Bluetooth jest wyłączony na stałe.",
            "When to use it: no Wi-Fi networks listed, or Bluetooth stays off."},
           {rootCommand("enable-network")});

    QVBoxLayout *clock = addFix(
        "preferences-system-time", {"Zegar przy dual-boot z Windows", "Clock with a Windows dual boot"},
        {"Kiedy użyć? Po przełączaniu systemów godzina różni się o 1–2 h. „Napraw teraz” ustawia zegar "
         "sprzętowy w czasie lokalnym. Arch zaleca UTC, więc w razie kłopotów wróć do UTC.",
         "When to use it: the time is off by 1–2 h after switching systems. Fix now sets the hardware clock "
         "to local time. Arch recommends UTC, so switch back if problems appear."},
        [this] {
            emit runRequested({Task{{"Zegar w czasie lokalnym", "Local-time clock"}, {rootCommand("rtc-local")}}});
        });
    auto *clockRow = new QHBoxLayout;
    m_rtcBadge = new Badge(m_content);
    auto *utc = new QPushButton(m_content);
    utc->setIcon(themeIcon("edit-undo"));
    bindText(utc, {"Przywróć UTC", "Restore UTC"}, {"timedatectl set-local-rtc 0", "timedatectl set-local-rtc 0"});
    connect(utc, &QPushButton::clicked, this, [this] {
        emit runRequested({Task{{"Zegar w UTC", "UTC clock"}, {rootCommand("rtc-utc")}}});
    });
    m_buttons.append(utc);
    clockRow->addWidget(m_rtcBadge);
    clockRow->addWidget(utc);
    clockRow->addStretch();
    clock->addLayout(clockRow);

    QVBoxLayout *config = addFix(
        "document-edit", {"Pliki .pacnew po aktualizacji", "Leftover .pacnew files after upgrades"},
        {"Kiedy użyć? Po aktualizacji pacman zostawia nowe wersje plików konfiguracyjnych jako .pacnew, a "
         "Twoje ustawienia zostają bez zmian. Porównaj je i zdecyduj, co przenieść. Otworzy się terminal z "
         "narzędziem pacdiff.",
         "When to use it: after an upgrade pacman leaves new configuration files as .pacnew and keeps yours. "
         "Compare them and decide what to merge. A terminal with pacdiff opens."},
        [this] {
            if (!QProcess::startDetached("konsole", {"-e", "sudo", "pacdiff"}))
                QMessageBox::warning(this, tx({"Brak terminala", "No terminal"}),
                                     tx({"Nie znaleziono programu konsole. Uruchom w terminalu: sudo pacdiff",
                                         "konsole was not found. Run in a terminal: sudo pacdiff"}));
        },
        {"Przejrzyj", "Review"});
    m_pacnewBadge = new Badge(m_content);
    config->addWidget(m_pacnewBadge, 0, Qt::AlignLeft);

    addFix("edit-clear-all", {"Brak miejsca na dysku", "Disk is full"},
           {"Kiedy użyć? Kończy się miejsce. Usuwa stare wersje z pamięci podręcznej (zostawia po jednej) "
            "i, po Twoim potwierdzeniu, osierocone zależności.",
            "When to use it: you are running out of space. Removes old cached packages (keeps one version) "
            "and, after you confirm, orphaned dependencies."},
           [this] {
               Task task{{"Czyszczenie dysku", "Disk cleanup"}, {rootCommand("clean-cache")}};
               if (!m_orphans.isEmpty()) {
                   const auto answer = QMessageBox::question(
                       this, tx({"Usunąć sieroty?", "Remove orphans?"}),
                       tx({"Tych pakietów nic już nie wymaga. Usunąć je?\n\n",
                           "Nothing depends on these packages any more. Remove them?\n\n"})
                           + m_orphans.join('\n'),
                       QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
                   if (answer == QMessageBox::Yes)
                       task.commands.append(rootCommand("remove-orphans", m_orphans));
               }
               emit runRequested({task});
           });
    simple("preferences-desktop-icons", {"Odświeżenie pulpitu i ikon", "Refresh desktop and icons"},
           {"Kiedy użyć? Brakuje ikon lub programów w menu albo panel przestał reagować. "
            "Pulpit na chwilę zniknie.",
            "When to use it: icons or menu entries are missing, or the panel froze. "
            "The desktop disappears for a moment."},
           {userShell("kbuildsycoca6 --noincremental && "
                      "(systemctl --user restart plasma-plasmashell.service || "
                      "{ setsid -f plasmashell --replace >/dev/null 2>&1; })")});
    m_layout->addStretch();
    bind([this] {
        if (!m_known)
            m_pacnewBadge->setState(Badge::Kind::Neutral, tx({"Sprawdzam…", "Checking…"}));
        else if (m_pacnew.isEmpty())
            m_pacnewBadge->setState(Badge::Kind::Success, tx({"Brak plików do przejrzenia", "Nothing to review"}));
        else
            m_pacnewBadge->setState(Badge::Kind::Warning, tx({"Do przejrzenia: %1", "To review: %1"}).arg(m_pacnew.size()));
        m_pacnewBadge->setToolTip(m_pacnew.join('\n'));
        if (!m_known)
            m_rtcBadge->setState(Badge::Kind::Neutral, tx({"Sprawdzam…", "Checking…"}));
        else
            m_rtcBadge->setState(Badge::Kind::Neutral, m_localRtc ? tx({"Teraz: czas lokalny", "Now: local time"})
                                                                  : tx({"Teraz: UTC", "Now: UTC"}));
    });
}

QVBoxLayout *TroubleshootPage::addFix(const QString &icon, const Text &title, const Text &when,
                                      const std::function<void()> &action, const Text &label)
{
    const Row row = makeRow(icon, m_content);
    bindText(row.title, title);
    bindText(row.description, when);
    auto *button = new QPushButton(row.card);
    button->setIcon(themeIcon("tools-wizard", "system-run"));
    bindText(button, label, title);
    connect(button, &QPushButton::clicked, this, action);
    row.layout->addWidget(button, 0, Qt::AlignVCenter);
    m_buttons.append(button);
    m_layout->addWidget(row.card);
    attachHelp(row.card, title);
    m_entries.append({title, when, icon, row.card});
    return static_cast<QVBoxLayout *>(row.layout->itemAt(1)->layout());
}

void TroubleshootPage::applyState(const SystemState &state)
{
    m_known = true;
    m_orphans = state.orphans;
    m_localRtc = state.localRtc;
    m_pacnew = state.pacnew;
    retranslateUi();
}

void TroubleshootPage::setBusy(bool busy)
{
    for (QPushButton *button : std::as_const(m_buttons))
        button->setEnabled(!busy);
}

// ---------------------------------------------------------------- About

AboutPage::AboutPage(QWidget *parent)
    : Page({"O autorze / Wsparcie", "About / Support"},
           {"Informacje o projekcie i jego twórcy.", "About the project and its author."}, parent)
{
    const QString handle = QStringLiteral(
        "Z3r<span style=\"color:#E53935; font-weight:bold;\">[</span>0x30"
        "<span style=\"color:#E53935; font-weight:bold;\">]</span>");

    auto *identity = new Card(m_content);
    auto *identityLayout = new QVBoxLayout(identity);
    identityLayout->setContentsMargins(18, 16, 18, 16);
    auto *app = makeLabel(identity, 1.25, true);
    app->setText(qs(cfg::DISTRO_NAME) + " — Welcome Center  v" + APP_VERSION);
    auto *purpose = makeLabel(identity);
    bindText(purpose, {"Centrum powitalne: konfiguracja po instalacji, programy i szybkie naprawy.",
                       "Welcome centre: post-install setup, software and quick fixes."});
    auto *author = makeLabel(identity, 1.1);
    author->setTextFormat(Qt::RichText);
    bind([author, handle] { author->setText(tx({"Autor projektu: ", "Project author: "}) + handle); });
    identityLayout->addWidget(app);
    identityLayout->addWidget(purpose);
    identityLayout->addWidget(author);
    m_layout->addWidget(identity);

    auto *support = new Card(m_content);
    auto *grid = new QGridLayout(support);
    grid->setContentsMargins(18, 16, 18, 16);
    grid->setColumnStretch(1, 1);
    int row = 0;
    const auto addCopyRow = [&](const Text &key, const QString &value, QPushButton *extra = nullptr) {
        auto *keyLabel = makeLabel(support, 1.0, true);
        keyLabel->setWordWrap(false);
        bindText(keyLabel, key);
        auto *valueLabel = makeLabel(support);
        valueLabel->setText(value);
        valueLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
        auto *copy = new CopyButton(value, support);
        bind([copy] { copy->retranslateUi(); });
        grid->addWidget(keyLabel, row, 0);
        grid->addWidget(valueLabel, row, 1);
        if (extra)
            grid->addWidget(extra, row, 2);
        grid->addWidget(copy, row++, 3);
    };

    auto *open = new QPushButton(support);
    open->setIcon(themeIcon("internet-web-browser"));
    bindText(open, {"Otwórz", "Open"}, {"Otwórz GitHub w przeglądarce", "Open GitHub in the browser"});
    connect(open, &QPushButton::clicked, this, [] { QDesktopServices::openUrl(QUrl(qs(cfg::GITHUB_URL))); });
    addCopyRow({"GitHub", "GitHub"}, qs(cfg::GITHUB_URL), open);

    auto *note = makeLabel(support);
    bindText(note, {"Jeśli Aetherion Linux Ci się przydaje, możesz dobrowolnie wesprzeć dalszy rozwój "
                    "przelewem. Dziękuję!",
                    "If you find Aetherion Linux useful, you can support further development with a "
                    "voluntary bank transfer. Thank you!"});
    grid->addWidget(note, row++, 0, 1, 4);
    addCopyRow({"Odbiorca", "Recipient"}, qs(cfg::AUTHOR));
    addCopyRow({"IBAN", "IBAN"}, qs(cfg::IBAN));
    addCopyRow({"BIC / SWIFT", "BIC / SWIFT"}, qs(cfg::BIC));
    m_layout->addWidget(support);
    m_layout->addStretch();
}
