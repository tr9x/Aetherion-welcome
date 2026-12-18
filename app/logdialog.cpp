#include "logdialog.hpp"

#include "i18n.hpp"
#include "widgets.hpp"

#include <QApplication>
#include <QClipboard>
#include <QFontDatabase>
#include <QHBoxLayout>
#include <QTimer>
#include <QVBoxLayout>

LogViewDialog::LogViewDialog(const QString &title, const QString &program, const QStringList &arguments,
                             QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle(title);
    resize(820, 520);
    auto *layout = new QVBoxLayout(this);
    m_text = new QPlainTextEdit(this);
    m_text->setReadOnly(true);
    m_text->setLineWrapMode(QPlainTextEdit::NoWrap);
    m_text->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    m_text->setPlainText(tx({"Wczytuję…", "Loading…"}));
    layout->addWidget(m_text, 1);

    auto *buttons = new QHBoxLayout;
    m_copy = new QPushButton(themeIcon("edit-copy"), tx({"Kopiuj", "Copy"}), this);
    m_copy->setEnabled(false);
    connect(m_copy, &QPushButton::clicked, this, [this] {
        QApplication::clipboard()->setText(m_text->toPlainText());
        m_copy->setText(tx({"Skopiowano!", "Copied!"}));
        QTimer::singleShot(2000, this, [this] { m_copy->setText(tx({"Kopiuj", "Copy"})); });
    });
    auto *close = new QPushButton(tx({"Zamknij", "Close"}), this);
    close->setDefault(true);
    connect(close, &QPushButton::clicked, this, &QDialog::accept);
    buttons->addWidget(m_copy);
    buttons->addStretch();
    buttons->addWidget(close);
    layout->addLayout(buttons);

    m_process.setProcessChannelMode(QProcess::MergedChannels);
    connect(&m_process, &QProcess::finished, this, &LogViewDialog::finished);
    connect(&m_process, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart) {
            m_text->setPlainText(tx({"Nie udało się uruchomić polecenia.", "Could not start the command."}));
        }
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
