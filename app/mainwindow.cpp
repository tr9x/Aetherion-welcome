#include "mainwindow.hpp"

#include "config.hpp"
#include "help.hpp"
#include "targets.hpp"
#include "preview.hpp"
#include "tools.hpp"
#include "wizard.hpp"
#include <QSystemTrayIcon>

#include <QClipboard>
#include <QCloseEvent>
#include <QDesktopServices>
#include <QFileInfo>
#include <QFontDatabase>
#include <QGraphicsOpacityEffect>
#include <QGuiApplication>
#include <QHBoxLayout>
#include "dialogs.hpp"
#include <QPropertyAnimation>
#include <QScrollBar>
#include <QSettings>
#include <QShortcut>
#include <QSignalBlocker>
#include <QStatusBar>
#include <QTimer>
#include <QWindow>
#include <QtConcurrent>

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent)
{
    m_nav = new QListWidget(this);
    m_nav->setIconSize({24, 24});
    m_nav->setFrameShape(QFrame::NoFrame);
    m_nav->setFixedWidth(215);
    m_nav->setSpacing(2);
    m_stack = new QStackedWidget(this);

    auto *welcome = new WelcomePage;
    addPage(welcome, "go-home");
    auto *steps = new FirstStepsPage;
    connect(steps, &FirstStepsPage::progressChanged, welcome, &WelcomePage::setProgress);
    addPage(steps, "system-run");
    auto *software = new SoftwarePage;
    addPage(software, "system-software-install");
    addPage(new TroubleshootPage, "tools-wizard");
    m_health = new HealthPage;
    addPage(m_health, "face-smile");
    auto *tools = new ToolsPage(&m_news, &m_distroNews);
    addPage(tools, "applications-utilities");
    connect(tools, &ToolsPage::wizardRequested, this, &MainWindow::runWizard);
    addPage(new AboutPage, "help-about");

    // Sidebar: brand on top, navigation below, both on the view background.
    auto *sidebar = new QWidget(this);
    sidebar->setAutoFillBackground(true);
    sidebar->setBackgroundRole(QPalette::Base);
    sidebar->setFixedWidth(215);
    auto *sideLayout = new QVBoxLayout(sidebar);
    sideLayout->setContentsMargins(0, 0, 0, 0);
    auto *brand = new QHBoxLayout;
    brand->setContentsMargins(14, 14, 14, 10);
    brand->setSpacing(10);
    auto *brandIcon = new QLabel(sidebar);
    brandIcon->setPixmap(QIcon(":/aetherion-welcome.svg").pixmap(32, 32));
    auto *brandName = makeLabel(sidebar, 1.15, true);
    brandName->setText("Aetherion");
    brand->addWidget(brandIcon);
    brand->addWidget(brandName, 1);
    sideLayout->addLayout(brand);
    sideLayout->addWidget(m_nav, 1);

    auto *right = new QWidget(this);
    auto *rightLayout = new QVBoxLayout(right);
    rightLayout->setContentsMargins(0, 0, 0, 0);
    rightLayout->setSpacing(0);
    auto *top = new QHBoxLayout;
    top->setContentsMargins(24, 12, 24, 0);
    m_search = new SearchBox(right);
    m_search->setMaximumWidth(460);
    m_language = new QComboBox(right);
    m_language->addItems({"PL", "EN"});
    m_language->setCurrentIndex(Language::instance().code() == Language::Code::En ? 1 : 0);
    top->addWidget(m_search, 1);
    top->addStretch();
    top->addWidget(m_language);
    rightLayout->addLayout(top);

    m_logPanel = buildLogPanel();
    m_splitter = new QSplitter(Qt::Vertical, right);
    auto *pageArea = new QWidget(right);
    auto *pageLayout = new QVBoxLayout(pageArea);
    pageLayout->setContentsMargins(0, 0, 0, 0);
    pageLayout->setSpacing(0);
    pageLayout->addWidget(m_stack, 1);
    m_result = new ui::Callout(ui::Tone::Success, {}, pageArea);
    m_result->setClosable(true);
    m_result->hide();
    m_resultLog = new QPushButton(themeIcon("view-list-details"), {}, m_result);
    m_result->actions()->addWidget(m_resultLog);
    connect(m_resultLog, &QPushButton::clicked, this, [this] { toggleLog(true); });
    connect(m_result, &ui::Callout::closed, m_result, &QWidget::hide);
    m_resultTimer.setSingleShot(true);
    m_resultTimer.setInterval(10000);
    connect(&m_resultTimer, &QTimer::timeout, m_result, &QWidget::hide);
    pageLayout->addWidget(m_result);
    pageLayout->addWidget(software->footer());
    software->footer()->setVisible(false);
    connect(m_stack, &QStackedWidget::currentChanged, software, [this, software] {
        software->footer()->setVisible(m_stack->currentWidget() == software);
    });
    m_splitter->addWidget(pageArea);
    m_splitter->addWidget(m_logPanel);
    m_splitter->setStretchFactor(0, 1);
    m_splitter->setChildrenCollapsible(false);
    rightLayout->addWidget(m_splitter, 1);
    if (isLiveSession()) {
        for (const int page : {1, 2}) { // first steps and software
            m_nav->item(page)->setHidden(true);
            m_pages.at(page)->setProperty("unavailable", true);
        }
    }
    m_search->setPages(m_pages);

    auto *central = new QWidget(this);
    auto *layout = new QHBoxLayout(central);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    layout->addWidget(sidebar);
    layout->addWidget(right, 1);
    setCentralWidget(central);

    m_autostart = new QCheckBox(this);
    m_autostart->setChecked(autostart::isEnabled());
    statusBar()->addWidget(m_autostart);
    {
        auto *help = new QHBoxLayout;
        help->setContentsMargins(0, 0, 0, 0);
        auto *holder = new QWidget(this);
        holder->setLayout(help);
        addHelpButton(help, holder, {"Uruchamiaj Centrum Powitalne przy starcie systemu",
                                     "Open the Welcome Center at system start"}, {}, Qt::AlignVCenter);
        statusBar()->addWidget(holder);
    }
    m_logToggle = new QToolButton(this);
    m_logToggle->setCheckable(true);
    m_logToggle->setAutoRaise(true);
    m_logToggle->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    m_logToggle->setIcon(themeIcon("utilities-terminal"));
    connect(m_logToggle, &QToolButton::toggled, this, &MainWindow::toggleLog);
    statusBar()->addPermanentWidget(m_logToggle);
    auto *version = new QLabel(QString("v") + APP_VERSION, this);
    statusBar()->addPermanentWidget(version);

    connect(m_nav, &QListWidget::currentRowChanged, this, &MainWindow::showPage);
    connect(m_health, &HealthPage::notificationsToggled, this, [this](bool enabled) {
        if (!setNotifications(enabled))
            m_health->setNotificationsChecked(!enabled);
    });
    connect(m_search, &SearchBox::picked, this, [this](int page, Card *card) {
        m_nav->setCurrentRow(page);
        m_pages.at(page)->reveal(card);
    });
    auto *find = new QShortcut(QKeySequence("Ctrl+K"), this);
    connect(find, &QShortcut::activated, this, [this] {
        m_search->setFocus(Qt::ShortcutFocusReason);
        m_search->selectAll();
    });
    connect(welcome, &WelcomePage::navigate, this, &MainWindow::goTo);
    connect(m_health, &HealthPage::navigateTo, this, &MainWindow::goTo);
    connect(welcome, &WelcomePage::notify, this, [this](const Text &message) {
        m_message = message;
        updateStatus();
        toggleLog(true);
    });
    connect(m_language, &QComboBox::currentIndexChanged, this, [](int index) {
        Language::instance().setCode(index == 1 ? Language::Code::En : Language::Code::Pl);
    });
    connect(&Language::instance(), &Language::changed, this, &MainWindow::retranslateUi);
    connect(&Language::instance(), &Language::changed, this, [this] {
        const QSignalBlocker blocker(m_language); // the wizard can change the language too
        m_language->setCurrentIndex(Language::instance().code() == Language::Code::En ? 1 : 0);
    });

    connect(m_autostart, &QCheckBox::toggled, this, [this](bool enabled) {
        if (autostart::setEnabled(enabled))
            return;
        const QSignalBlocker blocker(m_autostart);
        m_autostart->setChecked(!enabled);
        ui::inform(this, ui::Tone::Danger, tx({"Autostart", "Autostart"}),
                   tx({"Nie udało się zapisać ustawienia autostartu.", "Could not save the autostart setting."}));
    });

    connect(&m_runner, &TaskRunner::output, this, [this](const QString &line) {
        m_log->appendPlainText(line);
        m_logFile.append(line);
    });
    connect(&m_runner, &TaskRunner::taskStarted, this, [this](const Text &title, int index, int total) {
        m_taskTitle = title;
        m_taskIndex = index;
        m_taskTotal = total;
        updateStatus();
    });
    connect(&m_runner, &TaskRunner::progress, this, [this](int done, int total, int percent) {
        if (percent < 0 && total == 1) {
            m_progress->setRange(0, 0); // unknown duration
            return;
        }
        m_progress->setRange(0, total * 100);
        m_progress->setValue(done * 100 + qMax(percent, 0));
    });
    connect(&m_runner, &TaskRunner::busyChanged, this, [this](bool busy) {
        for (Page *page : std::as_const(m_pages))
            page->setBusy(busy);
        m_stopButton->setEnabled(busy);
    });
    connect(&m_runner, &TaskRunner::finished, this, [this](bool success, const Text &message) {
        m_message = message;
        m_taskTotal = 0;
        m_progress->setRange(0, 100);
        m_progress->setValue(success ? 100 : 0);
        const QString result = (success ? "✔ " : "✘ ") + tx(message);
        m_log->appendPlainText(result);
        m_logFile.append(result);
        // Result bar: success fades away after a while, a failure stays until closed.
        m_result->setTone(success ? ui::Tone::Success : ui::Tone::Danger);
        m_result->setText("<b>" + tx(message).toHtmlEscaped() + "</b>"
                          + (success ? QString() : tx({"<br>Szczegóły są w dzienniku.", "<br>Details are in the log."})));
        m_resultLog->setText(tx({"Pokaż dziennik", "Show log"}));
        m_resultLog->setVisible(!success);
        m_result->show();
        if (success)
            m_resultTimer.start();
        else
            m_resultTimer.stop();
        updateStatus();
        refreshState();
    });
    connect(&m_probe, &QFutureWatcher<SystemState>::finished, this, [this] {
        m_state = m_probe.result();
        m_stateKnown = true;
        const SystemState &state = m_state;
        for (Page *page : std::as_const(m_pages))
            page->applyState(state);
        if (m_refreshPending) {
            m_refreshPending = false;
            refreshState();
        }
        maybeShowWizard();
    });

    for (int i = 0; i < m_pages.size(); ++i) {
        auto *shortcut = new QShortcut(QKeySequence(QString("Ctrl+%1").arg(i + 1)), this);
        connect(shortcut, &QShortcut::activated, this, [this, i] {
            if (!m_nav->item(i)->isHidden())
                m_nav->setCurrentRow(i);
        });
    }
    auto *refresh = new QShortcut(QKeySequence::Refresh, this);
    connect(refresh, &QShortcut::activated, this, &MainWindow::refreshState);
    auto *logShortcut = new QShortcut(QKeySequence("Ctrl+L"), this);
    connect(logShortcut, &QShortcut::activated, this, [this] { m_logToggle->toggle(); });
    auto *quit = new QShortcut(QKeySequence::Quit, this);
    connect(quit, &QShortcut::activated, this, &MainWindow::quitProgram);

    setMinimumSize(900, 620);
    QSettings settings;
    if (!restoreGeometry(settings.value("geometry").toByteArray()))
        resize(1040, 760);
    m_nav->setCurrentRow(0);
    toggleLog(false);
    retranslateUi();
    refreshState();
    m_news.refresh();
    m_distroNews.refresh();
    m_wizardPending = !isLiveSession() && !QSettings().value("wizardDone", false).toBool();
}

void MainWindow::maybeShowWizard()
{
    // Only when the window is really on screen: a tray-only start must not open a dialog.
    if (!m_wizardPending || !m_stateKnown || !isVisible() || m_runner.isBusy())
        return;
    m_wizardPending = false;
    QTimer::singleShot(0, this, &MainWindow::runWizard);
}

void MainWindow::runWizard()
{
    if (!m_stateKnown || m_runner.isBusy())
        return;
    QSettings().setValue("wizardDone", true); // a skipped wizard is not shown again by itself
    FirstRunWizard wizard(m_state, this);
    if (wizard.exec() != QDialog::Accepted)
        return;
    const QList<Task> tasks = wizard.tasks();
    if (!tasks.isEmpty())
        run(tasks);
}

QWidget *MainWindow::buildLogPanel()
{
    auto *panel = new QWidget(this);
    auto *layout = new QVBoxLayout(panel);
    layout->setContentsMargins(12, 6, 12, 6);

    auto *bar = new QHBoxLayout;
    m_status = new QLabel(panel);
    m_status->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    m_progress = new QProgressBar(panel);
    m_progress->setRange(0, 100);
    m_progress->setValue(0);
    m_progress->setMaximumWidth(220);
    m_stopButton = new QPushButton(themeIcon("process-stop"), {}, panel);
    m_stopButton->setEnabled(false);
    bar->addWidget(m_status, 1);
    bar->addWidget(m_progress);
    bar->addWidget(m_stopButton);
    m_closeLog = new QPushButton(themeIcon("window-close"), {}, panel);
    m_closeLog->setFlat(true);
    bar->addWidget(m_closeLog);
    layout->addLayout(bar);

    m_log = new QPlainTextEdit(panel);
    m_log->setReadOnly(true);
    m_log->setMaximumBlockCount(5000);
    m_log->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    m_log->setMinimumHeight(140);
    layout->addWidget(m_log);

    auto *buttons = new QHBoxLayout;
    m_copyLog = new QPushButton(themeIcon("edit-copy"), {}, panel);
    m_clearLog = new QPushButton(themeIcon("edit-clear"), {}, panel);
    buttons->addStretch();
    buttons->addWidget(m_copyLog);
    buttons->addWidget(m_clearLog);
    m_openLog = new QPushButton(themeIcon("document-open"), {}, panel);
    buttons->insertWidget(1, m_openLog);
    connect(m_openLog, &QPushButton::clicked, this, [this] {
        if (!QFileInfo::exists(m_logFile.path())
            || !QDesktopServices::openUrl(QUrl::fromLocalFile(m_logFile.path())))
            m_log->appendPlainText(tx({"Plik logu jeszcze nie istnieje lub nie można go otworzyć: ",
                                       "The log file does not exist yet or cannot be opened: "})
                                   + m_logFile.path());
    });
    layout->addLayout(buttons);

    connect(m_closeLog, &QPushButton::clicked, this, [this] { toggleLog(false); });
    connect(m_stopButton, &QPushButton::clicked, this, [this] {
        m_runner.cancelPending();
        m_stopButton->setEnabled(false);
    });
    connect(m_clearLog, &QPushButton::clicked, m_log, &QPlainTextEdit::clear);
    connect(m_copyLog, &QPushButton::clicked, this, [this] {
        QGuiApplication::clipboard()->setText(m_log->toPlainText());
        m_logCopied = true;
        retranslateUi();
        QTimer::singleShot(2000, this, [this] {
            m_logCopied = false;
            retranslateUi();
        });
    });
    return panel;
}

void MainWindow::addPage(Page *page, const QString &icon)
{
    m_pages.append(page);
    m_stack->addWidget(page);
    auto *item = new QListWidgetItem(themeIcon(icon), {}, m_nav);
    item->setSizeHint({0, 42});
    connect(page, &Page::runRequested, this, &MainWindow::run);
}

void MainWindow::toggleLog(bool visible)
{
    const QSignalBlocker blocker(m_logToggle);
    m_logToggle->setChecked(visible);
    m_logPanel->setVisible(visible);
    if (visible)
        m_splitter->setSizes({460, 260});
}

void MainWindow::showPage(int index)
{
    m_stack->setCurrentIndex(index);
    QWidget *page = m_stack->currentWidget();
    auto *effect = new QGraphicsOpacityEffect(page);
    page->setGraphicsEffect(effect); // replaces and deletes an unfinished one
    auto *fade = new QPropertyAnimation(effect, "opacity", effect);
    fade->setDuration(160);
    fade->setStartValue(0.0);
    fade->setEndValue(1.0);
    // Drop the effect afterwards: it costs performance while scrolling.
    // Queued, because removing the effect also deletes the animation that emits this signal.
    connect(
        fade, &QPropertyAnimation::finished, page, [page] { page->setGraphicsEffect(nullptr); },
        Qt::QueuedConnection);
    fade->start();
}

void MainWindow::run(const QList<Task> &tasks)
{
    if (m_runner.isBusy() || m_confirming)
        return;
    QList<Task> queue = tasks;
    if (PreviewDialog::isNeeded(tasks)) {
        m_confirming = true;
        PreviewDialog preview(tasks, m_state.snapshotsReady, newsWarning(), this);
        const bool accepted = preview.exec() == QDialog::Accepted;
        m_confirming = false;
        if (!accepted)
            return;
        if (preview.wantsSnapshot())
            queue.prepend({{"Migawka przed zmianami", "Snapshot before changes"}, {rootCommand("snapshot")}});
    }
    m_resultTimer.stop();
    m_result->hide();
    toggleLog(true);
    m_runner.start(queue);
}

// News published within two weeks may announce manual steps needed before an upgrade.
QString MainWindow::newsWarning() const
{
    if (m_news.status() == NewsFeed::Status::Failed)
        return tx({"Nie udało się sprawdzić wiadomości Arch Linuxa.", "Could not check the Arch Linux news."});
    QStringList links;
    const QDateTime limit = QDateTime::currentDateTime().addDays(-14);
    for (const NewsItem &item : m_news.items()) {
        if (item.date >= limit)
            links << QString("<a href=\"%1\">%2</a>")
                         .arg(item.link.toString(QUrl::FullyEncoded).toHtmlEscaped(), item.title.toHtmlEscaped());
    }
    if (links.isEmpty())
        return {};
    return "<b>" + tx({"Przeczytaj przed aktualizacją (nowe wiadomości Arch):",
                       "Read before upgrading (recent Arch news):"}) + "</b><br>" + links.join("<br>");
}

void MainWindow::refreshState()
{
    // A probe started before a task finished may report the old state, so run once more.
    if (m_probe.isRunning()) {
        m_refreshPending = true;
        return;
    }
    m_probe.setFuture(QtConcurrent::run(probeSystem));
}

void MainWindow::updateStatus()
{
    if (m_taskTotal > 0)
        m_status->setText(QString("[%1/%2] %3…").arg(m_taskIndex).arg(m_taskTotal).arg(tx(m_taskTitle)));
    else
        m_status->setText(tx(m_message));
}

void MainWindow::retranslateUi()
{
    setWindowTitle(qs(cfg::DISTRO_NAME) + " — " + tx({"Centrum Powitalne", "Welcome Center"}) + " v" + APP_VERSION);
    const Text names[] = {{"Powitanie", "Start"},
                          {"Pierwsze kroki", "First Steps"},
                          {"Instalator programów", "Software"},
                          {"Rozwiązywanie problemów", "Troubleshooting"},
                          {"Zdrowie systemu", "System health"},
                          {"Narzędzia", "Tools"},
                          {"O autorze / Wsparcie", "About / Support"}};
    for (int i = 0; i < m_nav->count(); ++i) {
        m_nav->item(i)->setText(tx(names[i]));
        m_nav->item(i)->setToolTip(tx(names[i]) + QString(" (Ctrl+%1)").arg(i + 1));
    }
    for (Page *page : std::as_const(m_pages))
        page->retranslateUi();
    m_search->retranslateUi();
    m_closeLog->setToolTip(tx({"Zamknij panel (Ctrl+L)", "Close the panel (Ctrl+L)"}));

    m_language->setToolTip(tx({"Język interfejsu", "Interface language"}));
    m_logToggle->setText(tx({"Terminal", "Terminal"}));
    m_logToggle->setToolTip(tx({"Pokaż lub ukryj log na żywo (Ctrl+L)", "Show or hide the live log (Ctrl+L)"}));
    m_stopButton->setText(tx({"Przerwij kolejkę", "Stop queue"}));
    m_stopButton->setToolTip(tx({"Bieżące polecenie dokończy się, kolejne nie wystartują",
                                 "The current command finishes; the remaining ones will not start"}));
    m_copyLog->setText(m_logCopied ? tx({"Skopiowano!", "Copied!"}) : tx({"Kopiuj log", "Copy log"}));
    m_copyLog->setToolTip(tx({"Skopiuj cały log do schowka", "Copy the whole log to the clipboard"}));
    m_openLog->setText(tx({"Otwórz plik logu", "Open log file"}));
    m_openLog->setToolTip(m_logFile.path());
    m_clearLog->setText(tx({"Wyczyść", "Clear"}));
    m_clearLog->setToolTip(tx({"Wyczyść log", "Clear the log"}));
    m_autostart->setText(tx({"Uruchamiaj Centrum Powitalne przy starcie systemu",
                             "Launch Welcome Center at system start"}));
    m_autostart->setToolTip(tx({"Ustawienie dotyczy tylko Twojego konta", "Applies to your account only"}));
    updateStatus();
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    if (m_runner.isBusy()) {
        ui::inform(this, ui::Tone::Warning, tx({"Trwa zadanie", "A task is running"}),
                   tx({"Poczekaj, aż się zakończy — przerwanie pacmana może uszkodzić system.",
                       "Please wait — interrupting pacman can damage the system."}));
        event->ignore();
        return;
    }
    QSettings().setValue("geometry", saveGeometry());
    if (m_notifier && !m_quitting) {
        hide(); // the tray icon keeps running
        event->ignore();
        return;
    }
    m_probe.waitForFinished();
    event->accept();
    QTimer::singleShot(0, qApp, &QCoreApplication::quit);
}

void MainWindow::goTo(int page, const QString &option)
{
    m_nav->setCurrentRow(page);
    if (!option.isEmpty())
        m_pages.at(page)->revealOption(option);
}

QStringList MainWindow::brokenLinks() const
{
    QStringList broken;
    for (const Target &target : allTargets) {
        if (!m_pages.at(target.page)->findOption(QString::fromUtf8(target.title)))
            broken << QString::fromUtf8(target.title);
    }
    return broken;
}

QStringList MainWindow::optionsWithoutHelp() const
{
    QStringList missing;
    for (const Page *page : m_pages)
        for (const QString &title : page->optionsWithoutHelp())
            missing << title;
    return missing;
}

void MainWindow::bringToFront()
{
    showNormal();
    raise();
    activateWindow();
    if (QWindow *handle = windowHandle())
        handle->requestActivate(); // Wayland may only flash the taskbar entry
    maybeShowWizard();
}

void MainWindow::quitProgram()
{
    m_quitting = true;
    close();
    m_quitting = false; // stays hidden-but-running if a task blocked the close
}

void MainWindow::ensureTray()
{
    if (m_notifier || !QSettings().value("notifyUpdates", false).toBool())
        return;
    m_notifier = new UpdateNotifier(this);
    connect(m_notifier, &UpdateNotifier::openRequested, this, &MainWindow::bringToFront);
    connect(m_notifier, &UpdateNotifier::quitRequested, this, &MainWindow::quitProgram);
    m_notifier->start();
}

bool MainWindow::setNotifications(bool enabled)
{
    if (enabled && !QSystemTrayIcon::isSystemTrayAvailable()) {
        ui::inform(this, ui::Tone::Warning, tx({"Powiadomienia", "Notifications"}),
                   tx({"Ten pulpit nie udostępnia zasobnika systemowego.",
                       "This desktop does not provide a system tray."}));
        return false;
    }
    if (!trayautostart::setEnabled(enabled)) {
        ui::inform(this, ui::Tone::Danger, tx({"Powiadomienia", "Notifications"}),
                   tx({"Nie udało się zapisać ustawienia autostartu.", "Could not save the autostart setting."}));
        return false;
    }
    QSettings().setValue("notifyUpdates", enabled);
    if (enabled) {
        ensureTray();
    } else if (m_notifier) {
        delete m_notifier;
        m_notifier = nullptr;
    }
    return true;
}
