#include "dialogs.hpp"

#include "widgets.hpp"

#include <QPainterPath>
#include <QFontDatabase>
#include <QPainter>
#include <QPlainTextEdit>
#include <QScreen>

namespace ui {

QColor toneColor(Tone tone, const QPalette &palette)
{
    switch (tone) {
    case Tone::Success:
        return successColor();
    case Tone::Warning:
        return warningColor();
    case Tone::Danger:
        return QColor(0xda, 0x44, 0x53);
    case Tone::Info:
        break;
    }
    return palette.color(QPalette::Highlight);
}

QString toneIcon(Tone tone)
{
    switch (tone) {
    case Tone::Success:
        return QStringLiteral("dialog-ok-apply");
    case Tone::Warning:
        return QStringLiteral("dialog-warning");
    case Tone::Danger:
        return QStringLiteral("dialog-error");
    case Tone::Info:
        break;
    }
    return QStringLiteral("dialog-information");
}

// ---------------------------------------------------------------- Callout

Callout::Callout(Tone tone, const QString &text, QWidget *parent) : QFrame(parent), m_tone(tone)
{
    auto *layout = new QHBoxLayout(this);
    layout->setContentsMargins(16, 10, 10, 10);
    layout->setSpacing(10);
    m_icon = new QLabel(this);
    m_icon->setFixedSize(22, 22);
    layout->addWidget(m_icon, 0, Qt::AlignTop);
    m_text = new QLabel(text, this);
    m_text->setWordWrap(true);
    m_text->setOpenExternalLinks(true);
    m_text->setTextInteractionFlags(Qt::TextBrowserInteraction);
    layout->addWidget(m_text, 1);
    m_actions = new QHBoxLayout;
    m_actions->setSpacing(6);
    layout->addLayout(m_actions);
    m_close = new QToolButton(this);
    m_close->setAutoRaise(true);
    m_close->setIcon(themeIcon("window-close"));
    m_close->setToolTip(tx({"Zamknij", "Close"}));
    m_close->setVisible(false);
    connect(m_close, &QToolButton::clicked, this, &Callout::closed);
    layout->addWidget(m_close, 0, Qt::AlignTop);
    setTone(tone);
}

void Callout::setTone(Tone tone)
{
    m_tone = tone;
    m_icon->setPixmap(themeIcon(toneIcon(tone), "dialog-information").pixmap(QSize(22, 22), devicePixelRatioF()));
    update();
}

void Callout::setText(const QString &text)
{
    m_text->setText(text);
}

void Callout::setClosable(bool closable)
{
    m_close->setVisible(closable);
}

void Callout::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    const QColor tone = toneColor(m_tone, palette());
    const QRectF box = QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5);
    QColor fill = tone;
    fill.setAlphaF(0.12);
    QColor border = tone;
    border.setAlphaF(0.45);
    painter.setPen(QPen(border, 1.0));
    painter.setBrush(fill);
    painter.drawRoundedRect(box, 8, 8);
    // Stripe on the left edge, clipped to the rounded shape.
    QPainterPath clip;
    clip.addRoundedRect(box, 8, 8);
    painter.setClipPath(clip);
    painter.setPen(Qt::NoPen);
    painter.setBrush(tone);
    painter.drawRect(QRectF(box.left(), box.top(), 5, box.height()));
}

// ---------------------------------------------------------------- StyledDialog

namespace {

class HeaderBar final : public QWidget {
public:
    explicit HeaderBar(QWidget *parent) : QWidget(parent) {}

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter painter(this);
        painter.fillRect(rect(), palette().color(QPalette::Base));
        QColor line = palette().color(QPalette::WindowText);
        line.setAlphaF(0.14);
        painter.setPen(line);
        painter.drawLine(0, height() - 1, width(), height() - 1);
    }
};

class IconTile final : public QWidget {
public:
    IconTile(const QString &icon, Tone tone, QWidget *parent) : QWidget(parent), m_icon(icon), m_tone(tone)
    {
        setFixedSize(52, 52);
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        const QColor tone = toneColor(m_tone, palette());
        QColor fill = tone;
        fill.setAlphaF(0.16);
        QColor border = tone;
        border.setAlphaF(0.5);
        painter.setPen(QPen(border, 1.0));
        painter.setBrush(fill);
        painter.drawRoundedRect(QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5), 14, 14);
        const QPixmap pixmap = themeIcon(m_icon, "dialog-information").pixmap(QSize(30, 30), devicePixelRatioF());
        painter.drawPixmap((width() - 30) / 2, (height() - 30) / 2, pixmap);
    }

private:
    QString m_icon;
    Tone m_tone;
};

} // namespace

StyledDialog::StyledDialog(const QString &title, const QString &subtitle, const QString &icon, Tone tone,
                           QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle(title);
    setModal(true);
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    auto *header = new HeaderBar(this);
    auto *headerLayout = new QHBoxLayout(header);
    headerLayout->setContentsMargins(22, 16, 22, 16);
    headerLayout->setSpacing(16);
    headerLayout->addWidget(new IconTile(icon, tone, header), 0, Qt::AlignTop);
    auto *texts = new QVBoxLayout;
    texts->setSpacing(3);
    auto *heading = makeLabel(header, 1.3, true);
    heading->setText(title);
    m_subtitle = makeLabel(header);
    m_subtitle->setForegroundRole(QPalette::PlaceholderText);
    texts->addWidget(heading);
    texts->addWidget(m_subtitle);
    texts->addStretch();
    headerLayout->addLayout(texts, 1);
    root->addWidget(header);
    setSubtitle(subtitle);

    auto *content = new QWidget(this);
    m_body = new QVBoxLayout(content);
    m_body->setContentsMargins(22, 16, 22, 12);
    m_body->setSpacing(12);
    root->addWidget(content, 1);

    auto *footer = new QWidget(this);
    m_footer = new QHBoxLayout(footer);
    m_footer->setContentsMargins(22, 4, 22, 18);
    m_footer->setSpacing(8);
    root->addWidget(footer);
}

void StyledDialog::setSubtitle(const QString &subtitle)
{
    m_subtitle->setText(subtitle);
    m_subtitle->setVisible(!subtitle.isEmpty());
}

void StyledDialog::addButtonStretch()
{
    m_footer->addStretch();
}

QPushButton *StyledDialog::addButton(const QString &text, Role role, const QString &icon, bool primary)
{
    auto *button = new QPushButton(text, this);
    if (!icon.isEmpty())
        button->setIcon(themeIcon(icon));
    button->setAutoDefault(primary);
    button->setDefault(primary);
    if (role == Role::Accept)
        connect(button, &QPushButton::clicked, this, &QDialog::accept);
    else if (role == Role::Reject)
        connect(button, &QPushButton::clicked, this, &QDialog::reject);
    m_footer->addWidget(button);
    return button;
}

// ---------------------------------------------------------------- Helpers

bool confirm(QWidget *parent, const QString &title, const QString &text, const QString &acceptText, Tone tone,
             const QStringList &details)
{
    StyledDialog dialog(title, {}, toneIcon(tone), tone, parent);
    dialog.setMinimumWidth(500);
    auto *label = new QLabel(text, &dialog);
    label->setWordWrap(true);
    label->setOpenExternalLinks(true);
    dialog.body()->addWidget(label);
    if (!details.isEmpty()) {
        auto *list = new QPlainTextEdit(details.join('\n'), &dialog);
        list->setReadOnly(true);
        list->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
        list->setMaximumHeight(130);
        dialog.body()->addWidget(list);
    }
    // Warnings and destructive questions default to "cancel" so that Enter is never the risky choice.
    const bool safeDefault = tone == Tone::Warning || tone == Tone::Danger;
    dialog.addButtonStretch();
    dialog.addButton(tx({"Anuluj", "Cancel"}), StyledDialog::Role::Reject, {}, safeDefault);
    dialog.addButton(acceptText, StyledDialog::Role::Accept, {}, !safeDefault);
    return dialog.exec() == QDialog::Accepted;
}

void inform(QWidget *parent, Tone tone, const QString &title, const QString &text)
{
    StyledDialog dialog(title, {}, toneIcon(tone), tone, parent);
    dialog.setMinimumWidth(460);
    auto *label = new QLabel(text, &dialog);
    label->setWordWrap(true);
    label->setOpenExternalLinks(true);
    dialog.body()->addWidget(label);
    dialog.addButtonStretch();
    dialog.addButton(tx({"Zamknij", "Close"}), StyledDialog::Role::Accept, {}, true);
    dialog.exec();
}

} // namespace ui
