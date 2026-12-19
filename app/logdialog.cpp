#include "logdialog.hpp"

#include "widgets.hpp"

#include <QApplication>
#include <QClipboard>
#include <QFontDatabase>
#include <QTimer>

LogViewDialog::LogViewDialog(const QString &title, const QString &subtitle, const QString &program,
                             const QStringList &arguments, QWidget *parent)
    : ui::StyledDialog(title, subtitle, "view-list-details", ui::Tone::Info, parent)
{
    resize(860, 560);
    m_text = new QPlainTextEdit(this);
    m_text->setReadOnly(true);
    m_text->setLineWrapMode(QPlainTextEdit::NoWrap);
    m_text->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    m_text->setPlainText(tx({"Wczytuję…", "Loading…"}));
    body()->addWidget(m_text, 1);

    m_copy = addButton(tx({"Kopiuj", "Copy"}), Role::Action, "edit-copy");
    m_copy->setEnabled(false);
    connect(m_copy, &QPushButton::clicked, this, [this] {
        QApplication::clipboard()->setText(m_text->toPlainText());
        m_copy->setText(tx({"Skopiowano!", "Copied!"}));
        QTimer::singleShot(2000, this, [this] { m_copy->setText(tx({"Kopiuj", "Copy"})); });
    });
    addButtonStretch();
    addButton(tx({"Zamknij", "Close"}), Role::Accept, {}, true);

    m_process.setProcessChannelMode(QProcess::MergedChannels);
    connect(&m_process, &QProcess::finished, this, &LogViewDialog::finished);
    connect(&m_process, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart)
            m_text->setPlainText(tx({"Nie udało się uruchomić polecenia.", "Could not start the command."}));
    });
    m_process.start(program, arguments);
}

LogViewDialog::~LogViewDialog()
{
    if (m_process.state() != QProcess::NotRunning) {
        m_process.kill();
        m_process.waitForFinished(1000);
    }
}

void LogViewDialog::finished()
{
    constexpr qint64 limit = 512 * 1024;
    QByteArray output = m_process.readAll();
    if (output.size() > limit)
        output = output.right(limit);
    const QString text = QString::fromUtf8(output).trimmed();
    m_text->setPlainText(text.isEmpty() ? tx({"(brak wpisów)", "(no entries)"}) : text);
    m_text->moveCursor(QTextCursor::End); // newest lines are at the bottom
    m_copy->setEnabled(!text.isEmpty());
}
