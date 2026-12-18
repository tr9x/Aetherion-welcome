#pragma once

#include "services.hpp"

#include <QComboBox>
#include <QDialog>
#include <QLabel>
#include <QLineEdit>
#include <QProcess>
#include <QPushButton>
#include <QTreeWidget>
#include <QVariantAnimation>

#include <optional>

class ServiceTree;

// Window with the system and user services. Broken ones are marked with the program's attention
// effect; a failed service can be restarted (the caller runs the actual command) or its log opened.
class ServicesDialog final : public QDialog {
    Q_OBJECT
public:
    explicit ServicesDialog(QWidget *parent = nullptr);
    ~ServicesDialog() override;

    struct Restart {
        QString unit;
        bool user = false;
    };
    // Set when the user chose "Restart"; the dialog has then been accepted.
    std::optional<Restart> restart() const { return m_restart; }

private:
    void load();
    void populate();
    void applyFilter();
    void updateButtons();
    const ServiceUnit *selected() const;
    void startQuery(int slot, bool user);

    QProcess m_queries[2];
    QString m_outputs[2];
    int m_pending = 0;
    QList<ServiceUnit> m_units;
    std::optional<Restart> m_restart;

    ServiceTree *m_tree = nullptr;
    QLabel *m_summary = nullptr;
    QComboBox *m_filter = nullptr;
    QLineEdit *m_search = nullptr;
    QPushButton *m_reload = nullptr;
    QPushButton *m_log = nullptr;
    QPushButton *m_restartButton = nullptr;
    QVariantAnimation m_pulse;
};
