#pragma once

#include <QDialog>
#include <QPlainTextEdit>
#include <QProcess>
#include <QPushButton>

// Shows the output of one read-only command (for example journalctl) without blocking the window.
class LogViewDialog final : public QDialog {
    Q_OBJECT
public:
    LogViewDialog(const QString &title, const QString &program, const QStringList &arguments,
                  QWidget *parent = nullptr);
    ~LogViewDialog() override;

private:
    void finished();

    QProcess m_process;
    QPlainTextEdit *m_text = nullptr;
    QPushButton *m_copy = nullptr;
};
