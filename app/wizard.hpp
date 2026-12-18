#pragma once

#include "i18n.hpp"
#include "system.hpp"
#include "taskrunner.hpp"

#include <QButtonGroup>
#include <QCheckBox>
#include <QDialog>
#include <QLabel>
#include <QList>
#include <QPushButton>
#include <QRadioButton>
#include <QStackedWidget>

#include <functional>

// Four short steps: language, theme, browser, software bundles. Nothing is changed until the last
// button is pressed; the result is a list of tasks that the main window runs like any other.
class FirstRunWizard final : public QDialog {
    Q_OBJECT
public:
    explicit FirstRunWizard(const SystemState &state, QWidget *parent = nullptr);

    QList<Task> tasks() const;

private:
    void bindLabel(QWidget *widget, const Text &text);
    void goTo(int page);
    void updateSummary();

    // Catalog entries the wizard may install now, together with the reason for skipping the others.
    struct Selection {
        QStringList packages;
        QStringList flatpaks;
        QStringList names;
        QStringList skipped;
        bool vulkan32 = false;
    };
    Selection selection() const;

    SystemState m_state;
    QList<std::function<void()>> m_texts;
    QStackedWidget *m_pages = nullptr;
    QLabel *m_step = nullptr;
    QLabel *m_summary = nullptr;
    QPushButton *m_back = nullptr;
    QPushButton *m_next = nullptr;
    QPushButton *m_cancel = nullptr;
    QRadioButton *m_polish = nullptr;
    QRadioButton *m_english = nullptr;
    QRadioButton *m_light = nullptr;
    QRadioButton *m_dark = nullptr;
    QButtonGroup *m_browserGroup = nullptr;
    QList<QCheckBox *> m_bundleChecks;
    QStringList m_browserNames; // index matches the radio button id, -1 is "none"
    QList<QStringList> m_bundleApps;
};
