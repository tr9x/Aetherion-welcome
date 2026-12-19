#pragma once

#include "dialogs.hpp"
#include "services.hpp"

#include <QComboBox>
#include <QLineEdit>
#include <QProcess>
#include <QTreeWidget>
#include <QVariantAnimation>

class ServiceTree;

// Window with the system and user units. Broken ones are marked with the program's attention effect;
// failed units can be repaired (cleared and restarted, all at once with one password prompt) or their
// log opened. The caller runs the actual commands.
class ServicesDialog final : public ui::StyledDialog {
    Q_OBJECT
public:
    explicit ServicesDialog(QWidget *parent = nullptr);
    ~ServicesDialog() override;

    struct Repair {
        QString unit;
        bool user = false;
    };
    // Units chosen for repair; non-empty only after the dialog was accepted.
    QList<Repair> repairs() const { return m_repairs; }

private:
    void load();
    void populate();
    void applyFilter();
    void updateButtons();
    QList<const ServiceUnit *> selectedUnits() const;
    QList<Repair> repairable(const QList<const ServiceUnit *> &units) const;
    void startQuery(int slot, bool user);

    QProcess m_queries[2];
    QString m_outputs[2];
    int m_pending = 0;
    QList<ServiceUnit> m_units;
    QList<Repair> m_repairs;

    ServiceTree *m_tree = nullptr;
    ui::Callout *m_summary = nullptr;
    QComboBox *m_filter = nullptr;
    QLineEdit *m_search = nullptr;
    QPushButton *m_reload = nullptr;
    QPushButton *m_log = nullptr;
    QPushButton *m_repairSelected = nullptr;
    QPushButton *m_repairAll = nullptr;
    QVariantAnimation m_pulse;
};
