#include "servicesdialog.hpp"

#include "logdialog.hpp"
#include "widgets.hpp"

#include <QHBoxLayout>
#include <QSignalBlocker>
#include <QHeaderView>
#include <QVBoxLayout>

namespace {
constexpr int FailedRole = Qt::UserRole;
} // namespace

// Tree that paints the attention effect over the rows of failed services.
class ServiceTree final : public QTreeWidget {
public:
    using QTreeWidget::QTreeWidget;
    void setWave(qreal wave)
    {
        m_wave = wave;
        viewport()->update();
    }

protected:
    void paintEvent(QPaintEvent *event) override
    {
        QTreeWidget::paintEvent(event);
        if (m_wave < 0.01)
            return;
        QPainter painter(viewport());
        const QColor color = warningColor();
        for (int i = 0; i < topLevelItemCount(); ++i) {
            QTreeWidgetItem *item = topLevelItem(i);
            if (item->isHidden() || !item->data(0, FailedRole).toBool())
                continue;
            QRect row = visualItemRect(item);
            row.setLeft(0);
            row.setRight(viewport()->width() - 1);
            if (row.intersects(viewport()->rect()))
                attention::paint(painter, QRectF(row).adjusted(1, 1, -1, -1), 4, color, m_wave);
        }
    }

private:
    qreal m_wave = 0.0;
};

ServicesDialog::ServicesDialog(QWidget *parent)
    : ui::StyledDialog(tx({"Usługi systemowe", "System services"}),
                       tx({"Usługi to programy działające w tle, np. internet czy dźwięk. Te, które się zepsuły, "
                           "są podświetlone i pulsują.",
                           "Services are programs running in the background, such as the internet or sound. The "
                           "ones that broke are highlighted and pulse."}),
                       "preferences-system-services", ui::Tone::Info, parent)
{
    resize(960, 640);

    m_summary = new ui::Callout(ui::Tone::Info, tx({"Wczytuję…", "Loading…"}), this);
    body()->addWidget(m_summary);

    auto *bar = new QHBoxLayout;
    m_filter = new QComboBox(this);
    m_filter->addItem(tx({"Z błędami", "Failed"}));
    m_filter->addItem(tx({"Działające", "Running"}));
    m_filter->addItem(tx({"Wszystkie", "All"}));
    m_search = new QLineEdit(this);
    m_search->setPlaceholderText(tx({"Szukaj usługi…", "Search services…"}));
    m_search->setClearButtonEnabled(true);
    m_reload = new QPushButton(themeIcon("view-refresh"), tx({"Odśwież", "Refresh"}), this);
    bar->addWidget(m_filter);
    bar->addWidget(m_search, 1);
    bar->addWidget(m_reload);
    body()->addLayout(bar);

    m_tree = new ServiceTree(this);
    m_tree->setColumnCount(4);
    m_tree->setHeaderLabels({tx({"Jednostka", "Unit"}), tx({"Stan", "State"}), tx({"Opis", "Description"}),
                             tx({"Zakres", "Scope"})});
    m_tree->setRootIsDecorated(false);
    m_tree->setUniformRowHeights(true);
    m_tree->setAllColumnsShowFocus(true);
    m_tree->setAlternatingRowColors(true);
    m_tree->setSelectionMode(QAbstractItemView::ExtendedSelection);
    m_tree->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_tree->header()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    m_tree->header()->setSectionResizeMode(2, QHeaderView::Stretch);
    body()->addWidget(m_tree, 1);

    m_log = addButton(tx({"Pokaż dziennik", "Show log"}), Role::Action, "view-list-details");
    m_log->setToolTip(tx({"Ostatnie wpisy zaznaczonej jednostki od startu systemu",
                          "The latest log entries of the selected unit since boot"}));
    m_repairSelected = addButton(tx({"Napraw zaznaczone", "Repair selected"}), Role::Action, "tools-wizard");
    m_repairSelected->setToolTip(tx({"Czyści znacznik błędu i uruchamia ponownie. Usługi systemowe wymagają "
                                     "hasła (jednego dla wszystkich).",
                                     "Clears the failure and restarts. System services need the password "
                                     "(one for all of them)."}));
    addButtonStretch();
    addButton(tx({"Zamknij", "Close"}), Role::Reject);
    m_repairAll = addButton(tx({"Napraw wszystkie z błędem", "Repair all failed"}), Role::Action, "tools-wizard", true);

    m_pulse.setStartValue(0.0);
    m_pulse.setEndValue(1.0);
    m_pulse.setDuration(attention::DurationMs);
    connect(&m_pulse, &QVariantAnimation::valueChanged, this,
            [this](const QVariant &value) { m_tree->setWave(attention::wave(value.toReal())); });
    connect(&m_pulse, &QVariantAnimation::finished, this, [this] { m_tree->setWave(0.0); });

    connect(m_reload, &QPushButton::clicked, this, &ServicesDialog::load);
    connect(m_filter, &QComboBox::currentIndexChanged, this, &ServicesDialog::applyFilter);
    connect(m_search, &QLineEdit::textChanged, this, &ServicesDialog::applyFilter);
    connect(m_tree, &QTreeWidget::itemSelectionChanged, this, &ServicesDialog::updateButtons);
    connect(m_log, &QPushButton::clicked, this, [this] {
        const auto units = selectedUnits();
        if (units.size() != 1)
            return;
        const ServiceUnit *unit = units.first();
        QStringList arguments;
        if (unit->user)
            arguments << "--user";
        arguments << "-u" << unit->name << "-b" << "-n" << "150" << "--no-pager" << "-o" << "short-iso";
        LogViewDialog(tx({"Dziennik: ", "Log: "}) + unit->name,
                      tx({"Ostatnie wpisy tej jednostki od startu systemu.",
                          "The latest entries of this unit since boot."}),
                      "journalctl", arguments, this)
            .exec();
    });
    connect(m_repairSelected, &QPushButton::clicked, this, [this] {
        m_repairs = repairable(selectedUnits());
        if (!m_repairs.isEmpty())
            accept();
    });
    connect(m_repairAll, &QPushButton::clicked, this, [this] {
        QList<const ServiceUnit *> failed;
        for (const ServiceUnit &unit : std::as_const(m_units))
            if (unit.failed())
                failed << &unit;
        m_repairs = repairable(failed);
        if (!m_repairs.isEmpty())
            accept();
    });
    load();
}

ServicesDialog::~ServicesDialog()
{
    for (QProcess &query : m_queries) {
        if (query.state() != QProcess::NotRunning) {
            query.kill();
            query.waitForFinished(1000);
        }
    }
}

void ServicesDialog::startQuery(int slot, bool user)
{
    QProcess &query = m_queries[slot];
    query.disconnect();
    m_outputs[slot].clear();
    const auto done = [this] {
        if (--m_pending == 0)
            populate();
    };
    connect(&query, &QProcess::finished, this, [this, slot, done] {
        m_outputs[slot] = QString::fromUtf8(m_queries[slot].readAllStandardOutput());
        done();
    });
    connect(&query, &QProcess::errorOccurred, this, [done](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart)
            done();
    });
    QStringList arguments;
    if (user)
        arguments << "--user";
    arguments << "list-units" << "--type=" + serviceUnitTypesArgument() << "--all" << "--no-legend" << "--plain"
              << "--no-pager";
    ++m_pending;
    query.start("systemctl", arguments);
}

void ServicesDialog::load()
{
    if (m_pending > 0)
        return;
    m_reload->setEnabled(false);
    m_summary->setTone(ui::Tone::Info);
    m_summary->setText(tx({"Wczytuję…", "Loading…"}));
    startQuery(0, false);
    startQuery(1, true);
}

void ServicesDialog::populate()
{
    m_units = parseServiceList(m_outputs[0], false) + parseServiceList(m_outputs[1], true);
    std::stable_sort(m_units.begin(), m_units.end(),
                     [](const ServiceUnit &a, const ServiceUnit &b) { return a.failed() && !b.failed(); });
    const bool anyFailed = std::any_of(m_units.cbegin(), m_units.cend(), [](const ServiceUnit &u) { return u.failed(); });

    m_tree->clear();
    for (const ServiceUnit &unit : std::as_const(m_units)) {
        QString state = unit.active;
        if (unit.failed())
            state = tx({"Błąd", "Failed"});
        else if (unit.active == "active")
            state = tx({"Działa", "Running"});
        else if (unit.active == "inactive")
            state = tx({"Zatrzymana", "Stopped"});
        auto *item = new QTreeWidgetItem(
            {unit.name, state, unit.description, unit.user ? tx({"użytkownik", "user"}) : tx({"system", "system"})});
        item->setData(0, FailedRole, unit.failed());
        if (unit.failed()) {
            item->setForeground(1, warningColor());
            QFont font = item->font(1);
            font.setBold(true);
            item->setFont(1, font);
        }
        m_tree->addTopLevelItem(item);
    }
    {
        // Show the problems first; with none, show everything so the window is never empty.
        const QSignalBlocker blocker(m_filter);
        m_filter->setCurrentIndex(anyFailed ? 0 : 2);
    }
    m_reload->setEnabled(true);
    applyFilter();
    if (anyFailed)
        m_pulse.start();
}

void ServicesDialog::applyFilter()
{
    const QString needle = m_search->text().trimmed();
    const int mode = m_filter->currentIndex();
    int shown = 0;
    int failed = 0;
    for (int i = 0; i < m_tree->topLevelItemCount() && i < m_units.size(); ++i) {
        QTreeWidgetItem *item = m_tree->topLevelItem(i);
        const ServiceUnit &unit = m_units.at(i);
        failed += unit.failed() ? 1 : 0;
        const bool matchesMode = mode == 2 || (mode == 0 && unit.failed()) || (mode == 1 && unit.active == "active");
        const bool matchesText = needle.isEmpty() || unit.name.contains(needle, Qt::CaseInsensitive)
                                 || unit.description.contains(needle, Qt::CaseInsensitive);
        item->setHidden(!(matchesMode && matchesText));
        shown += item->isHidden() ? 0 : 1;
    }
    if (failed == 0) {
        m_summary->setTone(ui::Tone::Success);
        m_summary->setText(tx({"<b>Żadna usługa nie zgłasza błędu.</b> Widoczne jednostki: %1.",
                               "<b>No service reports a failure.</b> Units shown: %1."}).arg(shown));
    } else {
        m_summary->setTone(ui::Tone::Warning);
        m_summary->setText(tx({"<b>Jednostki z błędem: %1.</b> Zaznacz wiersz, aby zobaczyć dziennik albo naprawić "
                               "tylko wybrane. Widoczne: %2.",
                               "<b>Failed units: %1.</b> Select a row to see its log or repair just the chosen "
                               "ones. Shown: %2."}).arg(failed).arg(shown));
    }
    updateButtons();
}

QList<const ServiceUnit *> ServicesDialog::selectedUnits() const
{
    QList<const ServiceUnit *> units;
    for (QTreeWidgetItem *item : m_tree->selectedItems()) {
        const int index = m_tree->indexOfTopLevelItem(item);
        if (index >= 0 && index < m_units.size())
            units << &m_units.at(index);
    }
    return units;
}

QList<ServicesDialog::Repair> ServicesDialog::repairable(const QList<const ServiceUnit *> &units) const
{
    QList<Repair> result;
    for (const ServiceUnit *unit : units)
        if (unit->failed() && restartableUnit(unit->name))
            result.append({unit->name, unit->user});
    return result;
}

void ServicesDialog::updateButtons()
{
    const auto selected = selectedUnits();
    m_log->setEnabled(selected.size() == 1 && validUnitName(selected.first()->name));
    m_repairSelected->setEnabled(!repairable(selected).isEmpty());
    QList<const ServiceUnit *> failed;
    for (const ServiceUnit &unit : std::as_const(m_units))
        if (unit.failed())
            failed << &unit;
    const int count = static_cast<int>(repairable(failed).size());
    m_repairAll->setEnabled(count > 0);
    m_repairAll->setText(count > 0 ? tx({"Napraw wszystkie z błędem (%1)", "Repair all failed (%1)"}).arg(count)
                                   : tx({"Napraw wszystkie z błędem", "Repair all failed"}));
}
