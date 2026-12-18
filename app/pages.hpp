#pragma once

#include "catalog.hpp"
#include "system.hpp"
#include "taskrunner.hpp"
#include "widgets.hpp"

#include <QCheckBox>
#include <QProgressBar>
#include <QScrollArea>
#include <QVBoxLayout>

#include <functional>

struct SearchEntry {
    Text title;
    Text description;
    QString icon;
    Card *card = nullptr;
};

// Scrollable page with a title and subtitle. Strings are refreshed via retranslateUi().
class Page : public QScrollArea {
    Q_OBJECT
public:
    Page(const Text &title, const Text &subtitle, QWidget *parent = nullptr);

    void retranslateUi();
    virtual void applyState(const SystemState &state);
    virtual void setBusy(bool busy);
    const QList<SearchEntry> &searchEntries() const { return m_entries; }
    // Scrolls to the card and makes it breathe once the page has settled.
    void reveal(Card *card, Card::Attention kind = Card::Attention::Hint);
    // Same for the option with this Polish title; false when the page has no such option.
    // Starts the attention effect shortly after the page became visible.
    void pulse(Card *card, Card::Attention kind);
    // The option with this Polish title, or nullptr. Used for navigation and by --check-help.
    const SearchEntry *findOption(const QString &title) const;
    bool revealOption(const QString &title, Card::Attention kind = Card::Attention::Hint);
    // Titles of options that have no "?" button (used by the --check-help self-test).
    QStringList optionsWithoutHelp() const;

signals:
    void runRequested(const QList<Task> &tasks);

protected:
    // Registers a setter that is called now and after every language change.
    void bind(const std::function<void()> &setter);
    void bindText(QLabel *label, const Text &text);
    void bindText(QAbstractButton *button, const Text &text, const Text &tooltip);
    // Puts a "?" button at the end of the card; `body` defaults to the text registered for `title`.
    void attachHelp(Card *card, const Text &title, const Text &body = {});

    QVBoxLayout *m_layout = nullptr;
    QWidget *m_content = nullptr;
    QList<SearchEntry> m_entries;

private:
    QList<std::function<void()>> m_bindings;
};

class WelcomePage final : public Page {
    Q_OBJECT
public:
    explicit WelcomePage(QWidget *parent = nullptr);
    void applyState(const SystemState &state) override;
    void setProgress(int done, int total);

signals:
    void navigate(int page, const QString &option);
    void notify(const Text &message);

private:
    struct Tile {
        Card *card = nullptr;
        QLabel *value = nullptr;
        QLabel *hint = nullptr;
    };
    Tile addTile(CardGrid *grid, const QString &icon, const Text &title, int page, const char *option = nullptr);
    void refresh();

    SystemState m_state;
    bool m_known = false;
    int m_done = 0;
    int m_total = 0;
    bool m_live = false;

    QLabel *m_progressText = nullptr;
    QProgressBar *m_progress = nullptr;
    QPushButton *m_continue = nullptr;
    QLabel *m_system = nullptr;
    Tile m_updates;
    Tile m_disk;
    Tile m_firewall;
    Tile m_snapshots;
};

class FirstStepsPage final : public Page {
    Q_OBJECT
public:
    explicit FirstStepsPage(QWidget *parent = nullptr);
    void applyState(const SystemState &state) override;
    void setBusy(bool busy) override;

signals:
    void progressChanged(int done, int total);

private:
    struct Step {
        Text title;
        QList<Command> commands;
        std::function<bool(const SystemState &)> isDone;
        bool recommended = true;
        bool done = false;
        Badge *badge = nullptr;
        QPushButton *button = nullptr;
    };
    void addStep(const QString &icon, const Text &title, const Text &description,
                 const QList<Command> &commands,
                 const std::function<bool(const SystemState &)> &isDone, bool recommended = true);
    void runRecommended();
    void refreshBadges();

    QList<Step> m_steps;
    QPushButton *m_runAll = nullptr;
    bool m_known = false;
};

class SoftwarePage final : public Page {
    Q_OBJECT
public:
    explicit SoftwarePage(QWidget *parent = nullptr);
    void applyState(const SystemState &state) override;
    void setBusy(bool busy) override;
    QWidget *footer() const { return m_footer; }

private:
    struct App {
        QString name;
        QStringList packages;
        QString flatpak;
        QToolButton *remove = nullptr;
        Card *card = nullptr;
        QCheckBox *check = nullptr;
        Badge *badge = nullptr;
        bool installed = false;
        bool multilib = false;
        bool vulkan32 = false;
    };
    void addApp(CardGrid *grid, const CatalogApp &app, const QString &fallback);
    void installSelected();
    void removeApp(int index);
    void selectBundle(const Bundle &bundle);
    void refresh();

    QList<App> m_apps;
    QPushButton *m_install = nullptr;
    QWidget *m_footer = nullptr;
    bool m_multilib = false;
    bool m_flathub = false;
    bool m_known = false;
    bool m_busy = false;
};

class TroubleshootPage final : public Page {
    Q_OBJECT
public:
    explicit TroubleshootPage(QWidget *parent = nullptr);
    void applyState(const SystemState &state) override;
    void setBusy(bool busy) override;

private:
    QVBoxLayout *addFix(const QString &icon, const Text &title, const Text &when,
                        const std::function<void()> &action, const Text &button = {"Napraw teraz", "Fix now"});

    QList<QPushButton *> m_buttons;
    QStringList m_orphans;
    Badge *m_rtcBadge = nullptr;
    Badge *m_pacnewBadge = nullptr;
    QStringList m_pacnew;
    bool m_localRtc = false;
    bool m_known = false;
};

class AboutPage final : public Page {
    Q_OBJECT
public:
    explicit AboutPage(QWidget *parent = nullptr);
};
