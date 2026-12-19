#pragma once

#include "dialogs.hpp"

#include <QCheckBox>
#include <QFutureWatcher>
#include <QLabel>
#include <QStringList>

// "Disk is full": the user chooses what to clean, the sizes are measured in the background.
class CleanupDialog final : public ui::StyledDialog {
    Q_OBJECT
public:
    explicit CleanupDialog(const QStringList &orphans, QWidget *parent = nullptr);

    bool cleanCache() const { return m_cache->isChecked(); }
    bool removeOrphans() const { return m_orphans && m_orphans->isChecked(); }

private:
    void updateRun();

    QCheckBox *m_cache = nullptr;
    QCheckBox *m_orphans = nullptr;
    QLabel *m_cacheSize = nullptr;
    QPushButton *m_run = nullptr;
    QFutureWatcher<qint64> m_watcher;
};

// ".pacnew files": lists them and opens pacdiff in whichever terminal is installed.
class PacnewDialog final : public ui::StyledDialog {
    Q_OBJECT
public:
    explicit PacnewDialog(const QStringList &files, QWidget *parent = nullptr);

    // Starts "sudo pacdiff" in the first terminal found; false when there is none.
    static bool openPacdiff();
};
