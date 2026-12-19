#pragma once

#include "dialogs.hpp"

#include <QPlainTextEdit>
#include <QProcess>

// Shows the output of one read-only command (for example journalctl) without blocking the window.
class LogViewDialog final : public ui::StyledDialog {
    Q_OBJECT
public:
    LogViewDialog(const QString &title, const QString &subtitle, const QString &program,
                  const QStringList &arguments, QWidget *parent = nullptr);
    ~LogViewDialog() override;

private:
    void finished();

    QProcess m_process;
    QPlainTextEdit *m_text = nullptr;
    QPushButton *m_copy = nullptr;
};
