#pragma once

#include "i18n.hpp"

#include <QDialog>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QToolButton>
#include <QVBoxLayout>

// One look for every pop-up window of the program: a header with an icon, a body made of cards and
// coloured notices, and a footer with the buttons. Colours follow the palette except the tones.
namespace ui {

enum class Tone { Info, Success, Warning, Danger };

QColor toneColor(Tone tone, const QPalette &palette);
QString toneIcon(Tone tone);

// Tinted notice with a coloured stripe, an icon and text (rich text and links allowed).
class Callout final : public QFrame {
    Q_OBJECT
public:
    Callout(Tone tone, const QString &text, QWidget *parent = nullptr);
    void setTone(Tone tone);
    void setText(const QString &text);
    // Buttons shown at the right edge.
    QHBoxLayout *actions() const { return m_actions; }
    void setClosable(bool closable);

signals:
    void closed();

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    Tone m_tone;
    QLabel *m_icon = nullptr;
    QLabel *m_text = nullptr;
    QHBoxLayout *m_actions = nullptr;
    QToolButton *m_close = nullptr;
};

class StyledDialog : public QDialog {
    Q_OBJECT
public:
    enum class Role { Accept, Reject, Action };

    StyledDialog(const QString &title, const QString &subtitle, const QString &icon, Tone tone,
                 QWidget *parent = nullptr);

    QVBoxLayout *body() const { return m_body; }
    void setSubtitle(const QString &subtitle);
    // Adds a footer button (left to right). The primary one becomes the default button.
    QPushButton *addButton(const QString &text, Role role, const QString &icon = {}, bool primary = false);
    // Pushes the next buttons to the right edge; call once, before the buttons that belong there.
    void addButtonStretch();

private:
    QLabel *m_subtitle = nullptr;
    QVBoxLayout *m_body = nullptr;
    QHBoxLayout *m_footer = nullptr;
};

// Question with two buttons; `details` (for example package names) is shown in a small list.
bool confirm(QWidget *parent, const QString &title, const QString &text, const QString &acceptText,
             Tone tone = Tone::Info, const QStringList &details = {});
// Message with a single close button.
void inform(QWidget *parent, Tone tone, const QString &title, const QString &text);

} // namespace ui
