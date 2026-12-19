#include "fixdialogs.hpp"

#include "widgets.hpp"

#include <QDirIterator>
#include <QListWidget>
#include <QLocale>
#include <QProcess>
#include <QStandardPaths>
#include <QStorageInfo>
#include <QtConcurrent>

namespace {

qint64 directorySize(const QString &path)
{
    qint64 total = 0;
    QDirIterator it(path, QDir::Files | QDir::NoSymLinks, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        it.next();
        total += it.fileInfo().size();
    }
    return total;
}

} // namespace

CleanupDialog::CleanupDialog(const QStringList &orphans, QWidget *parent)
    : ui::StyledDialog(tx({"Zwolnij miejsce na dysku", "Free up disk space"}),
                       tx({"Wybierz, co usunąć. Twoje dokumenty, zdjęcia i ustawienia nie są ruszane.",
                           "Choose what to remove. Your documents, photos and settings are not touched."}),
                       "edit-clear-all", ui::Tone::Info, parent)
{
    resize(620, 0);
    const qint64 freeBytes = QStorageInfo::root().bytesAvailable();
    const bool low = freeBytes < 3LL * 1024 * 1024 * 1024;
    body()->addWidget(new ui::Callout(
        low ? ui::Tone::Warning : ui::Tone::Info,
        tx({"Wolne miejsce na dysku systemowym: <b>%1</b>.", "Free space on the system disk: <b>%1</b>."})
            .arg(QLocale().formattedDataSize(freeBytes, 1)), this));

    auto *cacheCard = new Card(this);
    auto *cacheLayout = new QVBoxLayout(cacheCard);
    cacheLayout->setContentsMargins(16, 12, 16, 12);
    m_cache = new QCheckBox(tx({"Stare wersje pobranych pakietów", "Old downloaded package versions"}), cacheCard);
    m_cache->setChecked(true);
    auto *cacheText = new QLabel(tx({"Pacman trzyma kopie wszystkich pobranych pakietów. Zostanie po jednej, "
                                     "najnowszej wersji, więc nic nie przestanie działać.",
                                     "Pacman keeps copies of every downloaded package. The newest version of each "
                                     "is kept, so nothing stops working."}), cacheCard);
    cacheText->setWordWrap(true);
    cacheText->setContentsMargins(24, 0, 0, 0);
    m_cacheSize = new QLabel(tx({"Liczę rozmiar…", "Measuring…"}), cacheCard);
    m_cacheSize->setContentsMargins(24, 0, 0, 0);
    cacheLayout->addWidget(m_cache);
    cacheLayout->addWidget(cacheText);
    cacheLayout->addWidget(m_cacheSize);
    body()->addWidget(cacheCard);

    if (!orphans.isEmpty()) {
        auto *card = new Card(this);
        auto *layout = new QVBoxLayout(card);
        layout->setContentsMargins(16, 12, 16, 12);
        m_orphans = new QCheckBox(tx({"Osierocone pakiety (%1)", "Orphaned packages (%1)"}).arg(orphans.size()), card);
        m_orphans->setChecked(false);
        auto *text = new QLabel(tx({"Tych pakietów nic już nie wymaga. Zwykle można je usunąć, ale przejrzyj listę.",
                                    "Nothing depends on these packages any more. They can usually go, but check "
                                    "the list."}), card);
        text->setWordWrap(true);
        text->setContentsMargins(24, 0, 0, 0);
        auto *list = new QListWidget(card);
        list->addItems(orphans);
        list->setMaximumHeight(130);
        list->setSelectionMode(QAbstractItemView::NoSelection);
        layout->addWidget(m_orphans);
        layout->addWidget(text);
        layout->addWidget(list);
        body()->addWidget(card);
        connect(m_orphans, &QCheckBox::toggled, this, &CleanupDialog::updateRun);
    }

    addButton(tx({"Anuluj", "Cancel"}), Role::Reject);
    addButtonStretch();
    m_run = addButton(tx({"Wyczyść", "Clean up"}), Role::Accept, "edit-clear-all", true);
    connect(m_cache, &QCheckBox::toggled, this, &CleanupDialog::updateRun);

    connect(&m_watcher, &QFutureWatcher<qint64>::finished, this, [this] {
        m_cacheSize->setText(tx({"Zajmuje teraz: %1 (część zostanie usunięta).",
                                 "Uses now: %1 (part of it will be removed)."})
                                 .arg(QLocale().formattedDataSize(m_watcher.result(), 1)));
    });
    m_watcher.setFuture(QtConcurrent::run(directorySize, QStringLiteral("/var/cache/pacman/pkg")));
}

void CleanupDialog::updateRun()
{
    m_run->setEnabled(cleanCache() || removeOrphans());
}

PacnewDialog::PacnewDialog(const QStringList &files, QWidget *parent)
    : ui::StyledDialog(tx({"Pliki .pacnew", "Pacnew files"}),
                       tx({"Po aktualizacji pacman zostawia nowe wersje plików ustawień obok Twoich. "
                           "Twoje ustawienia nie zostały zmienione.",
                           "After an upgrade pacman leaves new versions of settings files next to yours. "
                           "Your settings were not changed."}),
                       "document-edit", ui::Tone::Info, parent)
{
    resize(640, 0);
    if (files.isEmpty()) {
        body()->addWidget(new ui::Callout(ui::Tone::Success,
                                          tx({"<b>Nic do przejrzenia.</b> Nie ma żadnych plików .pacnew.",
                                              "<b>Nothing to review.</b> There are no .pacnew files."}), this));
        addButtonStretch();
        addButton(tx({"Zamknij", "Close"}), Role::Accept, {}, true);
        return;
    }
    body()->addWidget(new ui::Callout(
        ui::Tone::Info,
        tx({"Znaleziono <b>%1</b>. Narzędzie pacdiff pokaże różnice i pozwoli zdecydować, co przenieść. "
            "Otworzy się terminal i poprosi o hasło.",
            "Found <b>%1</b>. The pacdiff tool shows the differences and lets you decide what to merge. "
            "A terminal opens and asks for your password."}).arg(files.size()), this));
    auto *list = new QListWidget(this);
    list->addItems(files);
    list->setSelectionMode(QAbstractItemView::NoSelection);
    body()->addWidget(list, 1);
    addButton(tx({"Zamknij", "Close"}), Role::Reject);
    addButtonStretch();
    auto *open = addButton(tx({"Otwórz pacdiff", "Open pacdiff"}), Role::Action, "utilities-terminal", true);
    connect(open, &QPushButton::clicked, this, [this] {
        if (!openPacdiff())
            ui::inform(this, ui::Tone::Warning, tx({"Brak terminala", "No terminal"}),
                       tx({"Nie znaleziono terminala. Uruchom ręcznie w terminalu: sudo pacdiff",
                           "No terminal was found. Run in a terminal yourself: sudo pacdiff"}));
    });
}

bool PacnewDialog::openPacdiff()
{
    struct Terminal {
        const char *program;
        QStringList prefix;
    };
    const Terminal terminals[] = {{"konsole", {"-e"}},       {"gnome-terminal", {"--"}}, {"alacritty", {"-e"}},
                                  {"kitty", {}},             {"xterm", {"-e"}}};
    for (const Terminal &terminal : terminals) {
        if (QStandardPaths::findExecutable(terminal.program).isEmpty())
            continue;
        if (QProcess::startDetached(terminal.program, terminal.prefix + QStringList{"sudo", "pacdiff"}))
            return true;
    }
    return false;
}
