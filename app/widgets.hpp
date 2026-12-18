#pragma once

#include "i18n.hpp"

#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QPainter>
#include <QPushButton>
#include <QToolButton>
#include <QVariantAnimation>

// The one "look here" effect used everywhere: a soft frame that breathes a few times and fades out.
// Hint (accent colour) guides the user to an option; Problem (warning colour) marks something broken.
namespace attention {
enum class Kind { Hint, Problem };
inline constexpr int Cycles = 4;
inline constexpr int BreathMs = 1500;
inline constexpr int DurationMs = Cycles * BreathMs;

// 0..1 for progress 0..1; starts and ends at 0, so the effect fades in and out without a jump.
qreal wave(qreal progress);
QColor color(Kind kind, const QPalette &palette);
// Draws the glow inside `rect`: a faint tint, a bright border and a few fading inner rings.
void paint(QPainter &painter, const QRectF &rect, qreal radius, const QColor &color, qreal wave);
} // namespace attention

QColor warningColor();
QColor successColor();

// Rounded panel painted from the current QPalette, so Breeze light/dark just works.
// A clickable card reacts to hover, focus, Space and Enter.
class Card : public QFrame {
    Q_OBJECT
public:
    enum class Style { Normal, Accent };

    explicit Card(QWidget *parent = nullptr, Style style = Style::Normal);
    void setClickable(bool clickable);
    void setSelected(bool selected);
    using Attention = attention::Kind;
    // Breathes the attention effect around the card (restarts it if it is already running).
    void pulse(Attention kind = Attention::Hint);

signals:
    void clicked();

protected:
    void paintEvent(QPaintEvent *event) override;
    void enterEvent(QEnterEvent *event) override;
    void leaveEvent(QEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void focusInEvent(QFocusEvent *event) override;
    void focusOutEvent(QFocusEvent *event) override;

private:
    void animate(QVariantAnimation &animation, qreal from, qreal to);

    Style m_style;
    QVariantAnimation m_hover;
    QVariantAnimation m_pulse;
    attention::Kind m_pulseKind = attention::Kind::Hint;
    bool m_clickable = false;
    bool m_selected = false;
};

// Lays cards out in as many equal columns as fit; hidden cards leave no gaps.
class CardGrid final : public QWidget {
    Q_OBJECT
public:
    CardGrid(int minimumColumnWidth, int maximumColumns, QWidget *parent = nullptr);
    void add(QWidget *card);
    void reflow();

protected:
    void resizeEvent(QResizeEvent *event) override;

private:
    int columnsFor(int width) const;

    QGridLayout *m_grid = nullptr;
    QList<QWidget *> m_cards;
    int m_minimumColumnWidth;
    int m_maximumColumns;
    int m_columns = 0;
};

class Badge final : public QLabel {
    Q_OBJECT
public:
    enum class Kind { Neutral, Success, Warning };

    explicit Badge(QWidget *parent = nullptr);
    void setState(Kind kind, const QString &text);

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    Kind m_kind = Kind::Neutral;
};

class CopyButton final : public QPushButton {
    Q_OBJECT
public:
    explicit CopyButton(const QString &value, QWidget *parent = nullptr);
    void retranslateUi();

private:
    void copy();
    QString m_value;
    bool m_copied = false;
};

// Round "?" button: opens a small popup with a plain-language explanation of an option.
class HelpButton final : public QToolButton {
    Q_OBJECT
public:
    HelpButton(const Text &title, const Text &body, QWidget *parent = nullptr);

protected:
    void paintEvent(QPaintEvent *event) override;
    void enterEvent(QEnterEvent *event) override;
    void leaveEvent(QEvent *event) override;

private:
    void updateTexts();
    void showHelp();

    Text m_title;
    Text m_body;
    bool m_hover = false;
};

// Adds a "?" button for `title` at the end of a horizontal layout; returns nullptr when `body`
// is empty and no text is known for the title.
HelpButton *addHelpButton(QHBoxLayout *layout, QWidget *parent, const Text &title, const Text &body = {},
                          Qt::Alignment alignment = Qt::AlignTop);

QLabel *makeLabel(QWidget *parent, qreal scale = 1.0, bool bold = false);
QLabel *makeIcon(const QString &themeName, int size, QWidget *parent,
                 const QString &fallback = QStringLiteral("application-x-executable"));
QIcon themeIcon(const QString &name, const QString &fallback = QStringLiteral("application-x-executable"));
