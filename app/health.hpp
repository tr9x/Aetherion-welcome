#pragma once

#include "pages.hpp"
#include "system.hpp"

#include <QFutureWatcher>
#include <QPlainTextEdit>

class HealthPage final : public Page {
    Q_OBJECT
public:
    explicit HealthPage(QWidget *parent = nullptr);
    void setBusy(bool busy) override;
    void setNotificationsChecked(bool checked);

signals:
    void notificationsToggled(bool enabled);

protected:
    void showEvent(QShowEvent *event) override;

private:
    struct Row {
        Badge *badge = nullptr;
        QLabel *detail = nullptr;
    };
    Row addRow(const QString &icon, const Text &title);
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
};
