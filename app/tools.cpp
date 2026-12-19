#include "tools.hpp"

#include <QClipboard>
#include <QDesktopServices>
#include <QFileDialog>
#include <QDir>
#include <QFontDatabase>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QLocale>
#include "dialogs.hpp"
#include <QProcess>
#include <QSaveFile>
#include <QTimer>
#include <QtConcurrent>

ToolsPage::ToolsPage(NewsFeed *news, NewsFeed *distroNews, QWidget *parent)
    : Page({"Narzędzia", "Tools"},
           {"Wiadomości Arch Linuxa, pomoc przy zgłaszaniu problemów i wygląd pulpitu.",
            "Arch Linux news, help with reporting problems and the desktop look."}, parent),
      m_news(news), m_distroNews(distroNews)
{
    // ---- first-run wizard
    QVBoxLayout *wizardBox = addSection("tools-wizard", {"Kreator pierwszego uruchomienia", "First-run wizard"},
                                        {"Język, jasny lub ciemny motyw, przeglądarka i gotowe zestawy programów w czterech krokach.",
                                         "Language, light or dark theme, browser and ready-made software bundles in four steps."});
    auto *wizardButton = new QPushButton(themeIcon("tools-wizard", "system-run"), {}, m_content);
    bindText(wizardButton, {"Uruchom kreator", "Start the wizard"}, {"Nic nie zmieni się bez Twojego potwierdzenia", "Nothing changes without your confirmation"});
    connect(wizardButton, &QPushButton::clicked, this, &ToolsPage::wizardRequested);
    wizardBox->addWidget(wizardButton, 0, Qt::AlignLeft);
    m_lookButtons.append(wizardButton);

    // ---- hardware
    const auto buttonRow = [this](QVBoxLayout *box) {
        auto *row = new QHBoxLayout;
        row->addStretch();
        box->addLayout(row);
        return row;
    };
    const auto hardware = [this, &buttonRow](const QString &icon, const Text &title, const Text &description,
                                             const Text &runLabel, const Task &task, const QStringList &settings) {
        QVBoxLayout *box = addSection(icon, title, description);
        QHBoxLayout *row = buttonRow(box);
        auto *run = new QPushButton(themeIcon("system-run"), {}, m_content);
        bindText(run, runLabel, runLabel);
        connect(run, &QPushButton::clicked, this, [this, task] { emit runRequested({task}); });
        row->insertWidget(row->count() - 1, run);
        m_lookButtons.append(run);
        if (!settings.isEmpty()) {
            auto *open = new QPushButton(themeIcon("preferences-system"), {}, m_content);
            bindText(open, {"Otwórz ustawienia KDE", "Open KDE settings"}, {"Otwiera systemsettings", "Opens systemsettings"});
            connect(open, &QPushButton::clicked, this, [this, settings] {
                if (!QProcess::startDetached("systemsettings", settings))
                    ui::inform(this, ui::Tone::Warning, tx({"Brak programu", "Not installed"}),
                               tx({"Nie znaleziono programu systemsettings.", "systemsettings was not found."}));
            });
            row->insertWidget(row->count() - 1, open);
        }
    };
    hardware("printer", {"Drukarka", "Printer"},
             {"Instaluje drukowanie (CUPS, drukowanie do PDF) i moduł drukarek w ustawieniach KDE. "
              "Dodasz drukarkę w ustawieniach KDE.",
              "Installs printing (CUPS, print to PDF) and the printer module of KDE settings. "
              "You add the printer in KDE settings."},
             {"Skonfiguruj drukowanie", "Set up printing"},
             Task{{"Konfiguracja drukowania", "Setting up printing"}, {rootCommand("setup-printing")}},
             {"kcm_printer_manager"});
    hardware("preferences-system-bluetooth", {"Bluetooth", "Bluetooth"},
             {"Instaluje obsługę Bluetooth i uruchamia ją. Urządzenia sparujesz w ustawieniach KDE.",
              "Installs Bluetooth support and starts it. You pair devices in KDE settings."},
             {"Włącz Bluetooth", "Enable Bluetooth"},
             Task{{"Konfiguracja Bluetooth", "Setting up Bluetooth"}, {rootCommand("setup-bluetooth")}},
             {"kcm_bluetooth"});
    hardware("network-wireless", {"Diagnoza Wi-Fi", "Wi-Fi diagnosis"},
             {"Pokazuje w terminalu blokady radiowe, model karty sieciowej i stan połączeń. "
              "Gdy karta nie działa, nazwę jej układu wyszukaj w Arch Wiki.",
              "Shows radio blocks, the network card model and connection state in the terminal. "
              "If the card does not work, look up its chip name in the Arch Wiki."},
             {"Uruchom diagnozę", "Run the diagnosis"},
             Task{{"Diagnoza Wi-Fi", "Wi-Fi diagnosis"},
                  {{"bash", {"-c", "rfkill list; echo; lspci -nnk 2>/dev/null | grep -iA3 'network\\|wireless' || "
                                   "echo '(lspci: no network device found or pciutils missing)'; echo; nmcli device status"}}}},
             {});
    if (!QDir("/sys/class/power_supply").entryList({"BAT*"}, QDir::Dirs | QDir::NoDotAndDotDot).isEmpty()) {
        hardware("battery", {"Laptop: zasilanie", "Laptop: power"},
                 {"Włącza profile zasilania (oszczędny, zrównoważony, wydajny) używane przez Plasmę. "
                  "Limit ładowania baterii ustawisz w ustawieniach KDE, w Zarządzaniu energią.",
                  "Enables power profiles (power saver, balanced, performance) used by Plasma. "
                  "Set the battery charge limit in KDE settings under Power Management."},
                 {"Włącz profile zasilania", "Enable power profiles"},
                 Task{{"Profile zasilania", "Power profiles"}, {rootCommand("setup-power")}},
                 {"kcm_powerdevilprofilesconfig"});
    }

    // ---- news of the distribution (only when an address is configured)
    if (m_distroNews->enabled()) {
        QVBoxLayout *distroBox = addSection("view-pim-news", {"Wiadomości o Aetherion Linux", "Aetherion Linux news"},
                                            {"Ogłoszenia twórców dystrybucji.", "Announcements from the distribution's authors."});
        m_distroList = new QVBoxLayout;
        distroBox->addLayout(m_distroList);
        connect(m_distroNews, &NewsFeed::changed, this, &ToolsPage::showNews);
    }

    // ---- news
    QVBoxLayout *newsBox = addSection("view-pim-news", {"Wiadomości Arch Linuxa", "Arch Linux news"},
                                      {"Przeczytaj przed aktualizacją: czasem wymaga ona ręcznych czynności. "
                                       "Treść po angielsku, z archlinux.org.",
                                       "Read before upgrading: sometimes manual steps are needed. From archlinux.org."});
    m_newsList = new QVBoxLayout;
    newsBox->addLayout(m_newsList);
    auto *reload = new QPushButton(m_content);
    reload->setIcon(themeIcon("view-refresh"));
    bindText(reload, {"Odśwież wiadomości", "Refresh news"}, {"Pobiera listę ponownie", "Fetches the list again"});
    connect(reload, &QPushButton::clicked, m_news, &NewsFeed::refresh);
    connect(reload, &QPushButton::clicked, m_distroNews, &NewsFeed::refresh);
    newsBox->addWidget(reload, 0, Qt::AlignLeft);
    connect(m_news, &NewsFeed::changed, this, &ToolsPage::showNews);

    // ---- diagnostic report
    QVBoxLayout *reportBox = addSection(
        "tools-report-bug", {"Raport diagnostyczny", "Diagnostic report"},
        {"Zbiera informacje o systemie, gdy prosisz kogoś o pomoc. Nazwę użytkownika, komputera i adresy "
         "program stara się ukryć, ale przeczytaj raport, zanim go opublikujesz. Nic nie jest wysyłane.",
         "Collects system details for when you ask for help. User name, host name and addresses are masked "
         "where possible, but read it before posting. Nothing is sent anywhere."});
    m_report = new QPlainTextEdit(m_content);
    m_report->setReadOnly(true);
    m_report->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    m_report->setMinimumHeight(220);
    m_report->hide();
    reportBox->addWidget(m_report);
    auto *reportButtons = new QHBoxLayout;
    m_generate = new QPushButton(themeIcon("document-new"), {}, m_content);
    m_copy = new QPushButton(themeIcon("edit-copy"), {}, m_content);
    m_save = new QPushButton(themeIcon("document-save"), {}, m_content);
    m_copy->setEnabled(false);
    m_save->setEnabled(false);
    reportButtons->addWidget(m_generate);
    reportButtons->addWidget(m_copy);
    reportButtons->addWidget(m_save);
    reportButtons->addStretch();
    reportBox->addLayout(reportButtons);
    bindText(m_generate, {"Utwórz raport", "Create report"}, {"Zbierz informacje", "Collect the details"});
    bindText(m_save, {"Zapisz do pliku", "Save to file"}, {"Zapisz jako plik tekstowy", "Save as a text file"});
    bind([this] {
        m_copy->setText(m_copied ? tx({"Skopiowano!", "Copied!"}) : tx({"Kopiuj", "Copy"}));
        m_copy->setToolTip(tx({"Skopiuj raport do schowka", "Copy the report to the clipboard"}));
    });
    connect(m_generate, &QPushButton::clicked, this, [this] {
        m_generate->setEnabled(false);
        m_report->setPlainText(tx({"Zbieram informacje…", "Collecting…"}));
        m_report->show();
        m_builder.setFuture(QtConcurrent::run(buildReport));
    });
    connect(&m_builder, &QFutureWatcher<QString>::finished, this, [this] {
        m_report->setPlainText(m_builder.result());
        m_generate->setEnabled(true);
        m_copy->setEnabled(true);
        m_save->setEnabled(true);
    });
    connect(m_copy, &QPushButton::clicked, this, [this] {
        QGuiApplication::clipboard()->setText(m_report->toPlainText());
        m_copied = true;
        retranslateUi();
        QTimer::singleShot(2000, this, [this] {
            m_copied = false;
            retranslateUi();
        });
    });
    connect(m_save, &QPushButton::clicked, this, [this] {
        const QString path = QFileDialog::getSaveFileName(this, tx({"Zapisz raport", "Save report"}),
                                                          QDir::homePath() + "/aetherion-raport.txt");
        if (path.isEmpty())
            return;
        QSaveFile file(path);
        if (!file.open(QIODevice::WriteOnly) || file.write(m_report->toPlainText().toUtf8()) < 0 || !file.commit())
            ui::inform(this, ui::Tone::Danger, tx({"Błąd zapisu", "Save failed"}), file.errorString());
    });

    // ---- appearance
    QVBoxLayout *lookBox = addSection("preferences-desktop-theme", {"Wygląd pulpitu", "Desktop look"},
                                      {"Jasne lub ciemne kolory Breeze oraz własna tapeta.",
                                       "Light or dark Breeze colours and your own wallpaper."});
    auto *lookButtons = new QHBoxLayout;
    const auto addLook = [&](const QString &icon, const Text &label, const std::function<void()> &action) {
        auto *button = new QPushButton(themeIcon(icon), {}, m_content);
        bindText(button, label, label);
        connect(button, &QPushButton::clicked, this, action);
        lookButtons->addWidget(button);
        m_lookButtons.append(button);
    };
    const auto scheme = [this](const Text &title, const char *name) {
        emit runRequested({Task{title, {{"plasma-apply-colorscheme", {QString::fromLatin1(name)}}}}});
    };
    addLook("weather-clear", {"Jasny motyw", "Light theme"},
            [scheme] { scheme({"Jasny motyw", "Light theme"}, "BreezeLight"); });
    addLook("weather-clear-night", {"Ciemny motyw", "Dark theme"},
            [scheme] { scheme({"Ciemny motyw", "Dark theme"}, "BreezeDark"); });
    addLook("preferences-desktop-wallpaper", {"Wybierz tapetę", "Choose wallpaper"}, [this] {
        const QString path = QFileDialog::getOpenFileName(this, tx({"Wybierz tapetę", "Choose wallpaper"}),
                                                          "/usr/share/wallpapers",
                                                          "Images (*.png *.jpg *.jpeg *.webp *.svg)");
        if (!path.isEmpty())
            emit runRequested({Task{{"Zmiana tapety", "Changing wallpaper"},
                                    {{"plasma-apply-wallpaperimage", {path}}}}});
    });
    lookButtons->addStretch();
    lookBox->addLayout(lookButtons);

    m_layout->addStretch();
    bind([this] { showNews(); });
}

QVBoxLayout *ToolsPage::addSection(const QString &icon, const Text &title, const Text &description)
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

void ToolsPage::showNews()
{
    fillNews(m_newsList, m_news);
    fillNews(m_distroList, m_distroNews);
}

void ToolsPage::fillNews(QVBoxLayout *list, NewsFeed *feed)
{
    if (!list)
        return;
    while (QLayoutItem *item = list->takeAt(0)) {
        delete item->widget();
        delete item;
    }
    const auto addLine = [this, list](const QString &html) {
        auto *label = new QLabel(html, m_content);
        label->setWordWrap(true);
        label->setTextInteractionFlags(Qt::TextBrowserInteraction);
        label->setOpenExternalLinks(true);
        list->addWidget(label);
    };
    if (feed->status() == NewsFeed::Status::Loading)
        addLine(tx({"Pobieram…", "Loading…"}));
    else if (feed->status() == NewsFeed::Status::Failed)
        addLine(tx({"Nie udało się pobrać wiadomości. Sprawdź połączenie z internetem.",
                    "Could not load the news. Check your internet connection."}));
    for (const NewsItem &item : feed->items()) {
        const QString date = item.date.isValid() ? QLocale().toString(item.date.date(), QLocale::ShortFormat) + " — "
                                                 : QString();
        addLine(QString("%1<a href=\"%2\">%3</a>")
                    .arg(date, item.link.toString(QUrl::FullyEncoded).toHtmlEscaped(), item.title.toHtmlEscaped()));
    }
}

void ToolsPage::setBusy(bool busy)
{
    for (QPushButton *button : std::as_const(m_lookButtons))
        button->setEnabled(!busy);
}
