#pragma once

#include "dialogs.hpp"
#include <QTimer>

#include "pages.hpp"
#include "logfile.hpp"
#include "health.hpp"
#include "news.hpp"
#include "notifier.hpp"
#include "search.hpp"
#include "system.hpp"

#include <QComboBox>
#include <QFutureWatcher>
#include <QListWidget>
#include <QMainWindow>
#include <QPlainTextEdit>
#include <QProgressBar>
#include <QSplitter>
#include <QStackedWidget>

class MainWindow final : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);

    void bringToFront();
    // Options without a "?" help text, for the --check-help self-test.
    QStringList optionsWithoutHelp() const;
    // Links (see targets.hpp) that no longer lead to an existing option.
    QStringList brokenLinks() const;
    // Called when another instance was started with --tray.
    void ensureTray();

protected:
    void closeEvent(QCloseEvent *event) override;

private:
    QWidget *buildLogPanel();
    void addPage(Page *page, const QString &icon);
    void retranslateUi();
    void refreshState();
    void run(const QList<Task> &tasks);
    QString newsWarning() const;
    void toggleLog(bool visible);
    void updateStatus();
    void showPage(int index);
    bool setNotifications(bool enabled);
    void quitProgram();
    void runWizard();
    // Opens a page and makes one of its options breathe.
    void goTo(int page, const QString &option);
    void maybeShowWizard();

    TaskRunner m_runner;
    NewsFeed m_news;
    NewsFeed m_distroNews{distroNewsUrl(), NewsFeed::Format::DistroJson};
    bool m_stateKnown = false;
    bool m_wizardPending = false;
    LogFile m_logFile;
    SystemState m_state;
    bool m_confirming = false;
    bool m_refreshPending = false;
    bool m_quitting = false;
    UpdateNotifier *m_notifier = nullptr;
    HealthPage *m_health = nullptr;
    QFutureWatcher<SystemState> m_probe;
    QList<Page *> m_pages;

    QListWidget *m_nav = nullptr;
    QStackedWidget *m_stack = nullptr;
    ui::Callout *m_result = nullptr;
    QPushButton *m_resultLog = nullptr;
    QTimer m_resultTimer;
    QComboBox *m_language = nullptr;
    SearchBox *m_search = nullptr;
    QWidget *m_logPanel = nullptr;
    QPushButton *m_closeLog = nullptr;
    QSplitter *m_splitter = nullptr;
    QPlainTextEdit *m_log = nullptr;
    QProgressBar *m_progress = nullptr;
    QLabel *m_status = nullptr;
    QPushButton *m_stopButton = nullptr;
    QPushButton *m_copyLog = nullptr;
    QPushButton *m_clearLog = nullptr;
    QPushButton *m_openLog = nullptr;
    QToolButton *m_logToggle = nullptr;
    QCheckBox *m_autostart = nullptr;

    Text m_message{"Gotowy.", "Ready."};
    Text m_taskTitle;
    int m_taskIndex = 0;
    int m_taskTotal = 0;
    bool m_logCopied = false;
};
