#pragma once

#include "pages.hpp"
#include "system.hpp"

#include <QFutureWatcher>
#include <QPlainTextEdit>
#include <QSet>

#include <functional>

class HealthPage final : public Page {
    Q_OBJECT
public:
    explicit HealthPage(QWidget *parent = nullptr);
    void setBusy(bool busy) override;
    void setNotificationsChecked(bool checked);

signals:
    void notificationsToggled(bool enabled);
    // Opens another page and makes one of its options breathe.
    void navigateTo(int page, const QString &option);

protected:
    void showEvent(QShowEvent *event) override;

private:
    struct Row {
        Card *card = nullptr;
        Badge *badge = nullptr;
        QLabel *detail = nullptr;
        QPushButton *action = nullptr;
    };
    // A row with a status badge and one button; clicking anywhere on the row does the same.
    Row addRow(const QString &icon, const Text &title, const Text &actionLabel, const std::function<void()> &action);
    void openServices();
    void showJournal();
    void restartSystem();
    QVBoxLayout *addSection(const QString &icon, const Text &title, const Text &description);
    void refresh();
    void show(const HealthReport &report);

    Row m_services;
    Row m_journal;
    Row m_reboot;
    Row m_disk;
    Row m_upgrade;
    Row m_config;
    Row m_orphans;
    QPlainTextEdit *m_history = nullptr;
    QPushButton *m_refresh = nullptr;
    QList<QPushButton *> m_snapshotButtons;
    QCheckBox *m_notify = nullptr;
    QFutureWatcher<HealthReport> m_watcher;
    HealthReport m_report;
    bool m_known = false;
    QSet<const Card *> m_pulsed; // problem rows that already breathed since they last turned bad
};
