#include "widgets.hpp"

#include "help.hpp"

#include <QApplication>
#include <QClipboard>
#include <QScreen>
#include <QVBoxLayout>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QGuiApplication>
#include <QPainter>
#include <QTimer>

#include <algorithm>
#include <cmath>

QColor warningColor()
{
    return QColor(0xf6, 0x74, 0x00);
}

QColor successColor()
{
    return QColor(0x27, 0xae, 0x60);
}

namespace attention {

qreal wave(qreal progress)
{
    const qreal s = std::sin(M_PI * Cycles * std::clamp(progress, 0.0, 1.0));
    return s * s;
}

QColor color(Kind kind, const QPalette &palette)
{
    return kind == Kind::Problem ? warningColor() : palette.color(QPalette::Highlight);
}

void paint(QPainter &painter, const QRectF &rect, qreal radius, const QColor &color, qreal wave)
{
    if (wave < 0.01)
        return;
    painter.save();
    painter.setRenderHint(QPainter::Antialiasing);
    QColor tint = color;
    tint.setAlphaF(0.12 * wave);
    painter.setPen(Qt::NoPen);
    painter.setBrush(tint);
    painter.drawRoundedRect(rect, radius, radius);
    painter.setBrush(Qt::NoBrush);
    for (int ring = 0; ring < 4; ++ring) {
        QColor stroke = color;
        stroke.setAlphaF(wave * (ring == 0 ? 1.0 : 0.42 - 0.09 * ring));
        painter.setPen(QPen(stroke, ring == 0 ? 2.0 : 2.5));
        const qreal inset = ring == 0 ? 0.0 : 1.0 + 2.5 * ring;
        painter.drawRoundedRect(rect.adjusted(inset, inset, -inset, -inset), qMax(2.0, radius - inset),
                                qMax(2.0, radius - inset));
    }
    painter.restore();
}

} // namespace attention

Card::Card(QWidget *parent, Style style) : QFrame(parent), m_style(style)
{
    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Maximum);
    for (QVariantAnimation *animation : {&m_hover, &m_pulse}) {
        animation->setStartValue(0.0);
        animation->setEndValue(0.0);
        connect(animation, &QVariantAnimation::valueChanged, this, qOverload<>(&QWidget::update));
    }
}

void Card::setClickable(bool clickable)
{
    m_clickable = clickable;
    setCursor(clickable ? Qt::PointingHandCursor : Qt::ArrowCursor);
    setFocusPolicy(clickable ? Qt::StrongFocus : Qt::NoFocus);
    if (!clickable)
        animate(m_hover, 0.0, 0.0);
}

void Card::setSelected(bool selected)
{
    m_selected = selected;
    update();
}

void Card::pulse(Attention kind)
{
    m_pulseKind = kind;
    m_pulse.stop();
    m_pulse.setDuration(attention::DurationMs);
    m_pulse.setStartValue(0.0);
    m_pulse.setEndValue(1.0);
    m_pulse.setEasingCurve(QEasingCurve::Linear);
    m_pulse.start();
}

void Card::animate(QVariantAnimation &animation, qreal from, qreal to)
{
    animation.stop();
    animation.setDuration(140);
    animation.setStartValue(from);
    animation.setEndValue(to);
    animation.start();
}

void Card::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    const QColor accent = palette().color(QPalette::Highlight);
    QColor fill = m_style == Style::Accent ? accent : palette().color(QPalette::Base);
    QColor border = palette().color(QPalette::WindowText);
    border.setAlphaF(0.14f);

    const float hover = m_hover.currentValue().toFloat();
    const float tint = std::min(1.0f, (m_selected ? 0.14f : 0.0f) + 0.08f * hover);
    if (tint > 0.0f) {
        fill = QColor::fromRgbF(fill.redF() + (accent.redF() - fill.redF()) * tint,
                                fill.greenF() + (accent.greenF() - fill.greenF()) * tint,
                                fill.blueF() + (accent.blueF() - fill.blueF()) * tint);
    }
    const bool highlighted = m_selected || hasFocus() || hover > 0.5f;
    if (highlighted || m_style == Style::Accent)
        border = accent;
    painter.setPen(QPen(border, hasFocus() ? 2.0 : 1.0));
    painter.setBrush(fill);
    painter.drawRoundedRect(QRectF(rect()).adjusted(1, 1, -1, -1), 10, 10);
    if (m_pulse.state() == QAbstractAnimation::Running) {
        attention::paint(painter, QRectF(rect()).adjusted(1, 1, -1, -1), 10,
                         attention::color(m_pulseKind, palette()), attention::wave(m_pulse.currentValue().toReal()));
    }
}

void Card::enterEvent(QEnterEvent *event)
{
    if (m_clickable)
        animate(m_hover, m_hover.currentValue().toDouble(), 1.0);
    QFrame::enterEvent(event);
}

void Card::leaveEvent(QEvent *event)
{
    if (m_clickable)
        animate(m_hover, m_hover.currentValue().toDouble(), 0.0);
    QFrame::leaveEvent(event);
}

void Card::mouseReleaseEvent(QMouseEvent *event)
{
    if (m_clickable && event->button() == Qt::LeftButton && rect().contains(event->position().toPoint()))
        emit clicked();
    QFrame::mouseReleaseEvent(event);
}

void Card::keyPressEvent(QKeyEvent *event)
{
    const int key = event->key();
    if (m_clickable && (key == Qt::Key_Space || key == Qt::Key_Return || key == Qt::Key_Enter)
        && event->modifiers() == Qt::NoModifier) {
        emit clicked();
        return;
    }
    QFrame::keyPressEvent(event);
}

void Card::focusInEvent(QFocusEvent *event)
{
    update();
    QFrame::focusInEvent(event);
}

void Card::focusOutEvent(QFocusEvent *event)
{
    update();
    QFrame::focusOutEvent(event);
}

CardGrid::CardGrid(int minimumColumnWidth, int maximumColumns, QWidget *parent)
    : QWidget(parent), m_minimumColumnWidth(minimumColumnWidth), m_maximumColumns(maximumColumns)
{
    m_grid = new QGridLayout(this);
    m_grid->setContentsMargins(0, 0, 0, 0);
    m_grid->setSpacing(10);
    // An explicit minimum lets the window shrink below the current column count.
    setMinimumWidth(minimumColumnWidth);
}

void CardGrid::add(QWidget *card)
{
    card->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    m_cards.append(card);
    reflow();
}

int CardGrid::columnsFor(int width) const
{
    return std::clamp(width / m_minimumColumnWidth, 1, m_maximumColumns);
}

void CardGrid::reflow()
{
    m_columns = columnsFor(width());
    for (QWidget *card : std::as_const(m_cards))
        m_grid->removeWidget(card);
    int index = 0;
    for (QWidget *card : std::as_const(m_cards)) {
        if (card->isHidden())
            continue;
        m_grid->addWidget(card, index / m_columns, index % m_columns);
        ++index;
    }
    for (int column = 0; column < m_maximumColumns; ++column)
        m_grid->setColumnStretch(column, column < m_columns ? 1 : 0);
}

void CardGrid::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    if (columnsFor(width()) != m_columns)
        reflow();
}

Badge::Badge(QWidget *parent) : QLabel(parent)
{
    setAlignment(Qt::AlignCenter);
    setContentsMargins(10, 3, 10, 3);
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
}

void Badge::setState(Kind kind, const QString &text)
{
    m_kind = kind;
    setText(text);
    update();
}

void Badge::paintEvent(QPaintEvent *event)
{
    QColor tint = palette().color(QPalette::WindowText);
    if (m_kind == Kind::Success)
        tint = successColor();
    else if (m_kind == Kind::Warning)
        tint = warningColor();
    {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        QColor fill = tint;
        fill.setAlphaF(0.16f);
        painter.setPen(QPen(tint, 1.0));
        painter.setBrush(fill);
        painter.drawRoundedRect(QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5), 9, 9);
    }
    QLabel::paintEvent(event);
}

CopyButton::CopyButton(const QString &value, QWidget *parent) : QPushButton(parent), m_value(value)
{
    setIcon(themeIcon("edit-copy"));
    connect(this, &QPushButton::clicked, this, &CopyButton::copy);
    retranslateUi();
}

void CopyButton::retranslateUi()
{
    setText(m_copied ? tx({"Skopiowano!", "Copied!"}) : tx({"Kopiuj", "Copy"}));
    setToolTip(tx({"Skopiuj do schowka", "Copy to clipboard"}) + ": " + m_value);
}

void CopyButton::copy()
{
    QGuiApplication::clipboard()->setText(m_value);
    m_copied = true;
    retranslateUi();
    QTimer::singleShot(2000, this, [this] {
        m_copied = false;
        retranslateUi();
    });
}

QLabel *makeLabel(QWidget *parent, qreal scale, bool bold)
{
    auto *label = new QLabel(parent);
    label->setWordWrap(true);
    QFont font = label->font();
    font.setPointSizeF(font.pointSizeF() * scale);
    font.setBold(bold);
    label->setFont(font);
    return label;
}

QIcon themeIcon(const QString &name, const QString &fallback)
{
    return QIcon::fromTheme(name, QIcon::fromTheme(fallback));
}

QLabel *makeIcon(const QString &themeName, int size, QWidget *parent, const QString &fallback)
{
    auto *label = new QLabel(parent);
    label->setPixmap(themeIcon(themeName, fallback).pixmap(size, size));
    label->setFixedSize(size, size);
    return label;
}

// ---------------------------------------------------------------- Help

namespace {

class HelpPopup final : public QFrame {
public:
    HelpPopup(const QString &title, const QString &body, QWidget *parent) : QFrame(parent, Qt::Popup)
    {
        setAttribute(Qt::WA_DeleteOnClose);
        setFrameShape(QFrame::StyledPanel);
        setAutoFillBackground(true);
        setBackgroundRole(QPalette::Base);
        auto *layout = new QVBoxLayout(this);
        layout->setContentsMargins(16, 14, 16, 14);
        layout->setSpacing(8);
        auto *heading = makeLabel(this, 1.1, true);
        heading->setText(title);
        auto *text = makeLabel(this);
        text->setText(body);
        text->setMinimumWidth(340);
        text->setMaximumWidth(420);
        layout->addWidget(heading);
        layout->addWidget(text);
    }
};

} // namespace

HelpButton::HelpButton(const Text &title, const Text &body, QWidget *parent)
    : QToolButton(parent), m_title(title), m_body(body)
{
    setFixedSize(24, 24);
    setCursor(Qt::PointingHandCursor);
    setFocusPolicy(Qt::StrongFocus);
    connect(this, &QToolButton::clicked, this, &HelpButton::showHelp);
    connect(&Language::instance(), &Language::changed, this, &HelpButton::updateTexts);
    updateTexts();
}

void HelpButton::updateTexts()
{
    setToolTip(tx({"Co to jest? Kliknij, aby zobaczyć opis", "What is this? Click to see a description"}));
    setAccessibleName(tx({"Pomoc: ", "Help: "}) + tx(m_title));
}

void HelpButton::showHelp()
{
    auto *popup = new HelpPopup(tx(m_title), tx(m_body), window());
    popup->adjustSize();
    QPoint position = mapToGlobal(QPoint(0, height() + 4));
    if (const QScreen *screen = this->screen()) {
        const QRect area = screen->availableGeometry();
        position.setX(qBound(area.left(), position.x(), qMax(area.left(), area.right() - popup->width())));
        if (position.y() + popup->height() > area.bottom())
            position.setY(mapToGlobal(QPoint(0, -4)).y() - popup->height()); // no room below: open above
    }
    popup->move(position);
    popup->show();
}

void HelpButton::enterEvent(QEnterEvent *event)
{
    m_hover = true;
    update();
    QToolButton::enterEvent(event);
}

void HelpButton::leaveEvent(QEvent *event)
{
    m_hover = false;
    update();
    QToolButton::leaveEvent(event);
}

void HelpButton::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    const QPalette &colors = palette();
    const bool active = m_hover || hasFocus();
    const QRectF circle = QRectF(rect()).adjusted(2, 2, -2, -2);
    painter.setPen(QPen(active ? colors.color(QPalette::Highlight) : colors.color(QPalette::Mid), 1.4));
    painter.setBrush(active ? QBrush(colors.color(QPalette::Highlight)) : QBrush(Qt::NoBrush));
    painter.drawEllipse(circle);
    painter.setPen(active ? colors.color(QPalette::HighlightedText) : colors.color(QPalette::Text));
    QFont font = painter.font();
    font.setBold(true);
    painter.setFont(font);
    painter.drawText(circle, Qt::AlignCenter, QStringLiteral("?"));
}

HelpButton *addHelpButton(QHBoxLayout *layout, QWidget *parent, const Text &title, const Text &body,
                          Qt::Alignment alignment)
{
    const Text text = body.pl && *body.pl ? body : helpFor(title);
    if (!layout || !*text.pl)
        return nullptr;
    auto *button = new HelpButton(title, text, parent);
    layout->addWidget(button, 0, alignment);
    return button;
}
