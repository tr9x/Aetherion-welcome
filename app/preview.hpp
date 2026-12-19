#pragma once

#include "dialogs.hpp"
#include "taskrunner.hpp"

#include <QCheckBox>
#include <QLabel>
#include <QProcess>

// Shows what is about to run before anything touches the system.
class PreviewDialog final : public ui::StyledDialog {
    Q_OBJECT
public:
    PreviewDialog(const QList<Task> &tasks, bool snapshotAvailable, const QString &newsWarningHtml,
                  QWidget *parent = nullptr);
    ~PreviewDialog() override;

    bool wantsSnapshot() const;
    // Only tasks that need privileges are worth a confirmation.
    static bool isNeeded(const QList<Task> &tasks);

private:
    void estimateDownload(const QList<Task> &tasks);

    QCheckBox *m_snapshot = nullptr;
    QLabel *m_size = nullptr;
    QProcess m_query;
};
