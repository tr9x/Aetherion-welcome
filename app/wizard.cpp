#include "wizard.hpp"

#include "catalog.hpp"
#include "widgets.hpp"

#include <QHBoxLayout>
#include <QSet>
#include <QVBoxLayout>

namespace {

constexpr int PageCount = 4;

const CatalogApp *findApp(const QString &name)
{
    for (const Category &category : appCatalog().categories)
        for (const CatalogApp &app : category.apps)
            if (app.name == name)
                return &app;
    return nullptr;
}

bool isInstalled(const SystemState &state, const CatalogApp &app)
{
    return app.flatpak.isEmpty() ? state.hasAll(app.packages) : state.flatpaks.contains(app.flatpak);
}

} // namespace

FirstRunWizard::FirstRunWizard(const SystemState &state, QWidget *parent) : QDialog(parent), m_state(state)
{
    setModal(true);
    setMinimumWidth(560);
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(24, 20, 24, 16);
    root->setSpacing(12);

    m_step = makeLabel(this);
    root->addWidget(m_step);
    m_pages = new QStackedWidget(this);
    root->addWidget(m_pages, 1);

    const auto makePage = [this](const Text &title, const Text &text) {
        auto *page = new QWidget(m_pages);
        auto *layout = new QVBoxLayout(page);
        layout->setContentsMargins(0, 0, 0, 0);
        layout->setSpacing(8);
        auto *heading = makeLabel(page, 1.3, true);
        bindLabel(heading, title);
        auto *description = makeLabel(page);
        bindLabel(description, text);
        layout->addWidget(heading);
        layout->addWidget(description);
        layout->addSpacing(6);
        m_pages->addWidget(page);
        return layout;
    };
    const auto addRow = [this](QVBoxLayout *layout, QWidget *option, const Text &title, const Text &help) {
        auto *row = new QHBoxLayout;
        row->addWidget(option);
        addHelpButton(row, this, title, help, Qt::AlignVCenter);
        row->addStretch();
        layout->addLayout(row);
    };
    const auto radio = [this, &addRow](QVBoxLayout *layout, const Text &text) {
        auto *button = new QRadioButton(this);
        bindLabel(button, text);
        addRow(layout, button, text, {});
        return button;
    };

    // 1: language
    QVBoxLayout *language = makePage({"Witaj w Aetherion Linux", "Welcome to Aetherion Linux"},
                                     {"Skonfigurujmy system w kilku krokach. Nic nie zmieni się, dopóki nie "
                                      "klikniesz „Zakończ”. Wybierz język programu:",
                                      "Let us set up the system in a few steps. Nothing changes until you press "
                                      "Finish. Choose the language of this program:"});
    m_polish = radio(language, {"Polski", "Polski"});
    m_english = radio(language, {"English", "English"});
    (Language::instance().code() == Language::Code::En ? m_english : m_polish)->setChecked(true);
    connect(m_polish, &QRadioButton::toggled, this, [](bool on) {
        if (on)
            Language::instance().setCode(Language::Code::Pl);
    });
    connect(m_english, &QRadioButton::toggled, this, [](bool on) {
        if (on)
            Language::instance().setCode(Language::Code::En);
    });
    language->addStretch();

    // 2: theme
    QVBoxLayout *theme = makePage({"Wygląd", "Look"},
                                  {"Jasne lub ciemne kolory Breeze. Zawsze możesz to zmienić w „Narzędziach”.",
                                   "Light or dark Breeze colours. You can always change this in Tools."});
    m_light = radio(theme, {"Jasny motyw", "Light theme"});
    m_dark = radio(theme, {"Ciemny motyw", "Dark theme"});
    auto *keepTheme = radio(theme, {"Zostaw bez zmian", "Keep as it is"});
    keepTheme->setChecked(true);
    theme->addStretch();

    // 3: browser
    QVBoxLayout *browser = makePage({"Przeglądarka", "Web browser"},
                                    {"Wybierz przeglądarkę do zainstalowania albo pomiń ten krok.",
                                     "Pick a browser to install, or skip this step."});
    m_browserGroup = new QButtonGroup(this);
    auto *noBrowser = radio(browser, {"Nie instaluj przeglądarki", "Do not install a browser"});
    noBrowser->setChecked(true);
    m_browserGroup->addButton(noBrowser, -1);
    for (const char *name : {"Firefox", "Chromium", "Vivaldi"}) {
        const CatalogApp *app = findApp(QString::fromLatin1(name));
        if (!app)
            continue;
        auto *button = new QRadioButton(app->name, this);
        addRow(browser, button, app->title, app->help);
        m_browserGroup->addButton(button, static_cast<int>(m_browserNames.size()));
        m_browserNames << app->name;
        if (isInstalled(m_state, *app)) {
            button->setEnabled(false);
            m_texts.append([button, app] {
                button->setText(app->name + tx({" (już zainstalowany)", " (already installed)"}));
            });
        }
    }
    browser->addStretch();

    // 4: bundles
    QVBoxLayout *bundles = makePage({"Zestawy programów", "Software bundles"},
                                    {"Zaznacz zestawy, które mają się zainstalować. Programy już obecne zostaną "
                                     "pominięte.",
                                     "Tick the bundles to install. Apps you already have are skipped."});
    for (const Bundle &bundle : appCatalog().bundles) {
        auto *check = new QCheckBox(this);
        m_texts.append([check, bundle] {
            check->setText(tx(bundle.title) + " — " + tx(bundle.description));
        });
        addRow(bundles, check, bundle.title, bundle.help);
        connect(check, &QCheckBox::toggled, this, &FirstRunWizard::updateSummary);
        m_bundleChecks.append(check);
        m_bundleApps.append(bundle.apps);
    }
    m_summary = makeLabel(this);
    bundles->addSpacing(6);
    bundles->addWidget(m_summary);
    bundles->addStretch();
    connect(m_browserGroup, &QButtonGroup::idToggled, this, [this] { updateSummary(); });

    auto *buttons = new QHBoxLayout;
    m_cancel = new QPushButton(this);
    m_back = new QPushButton(themeIcon("go-previous"), {}, this);
    m_next = new QPushButton(this);
    m_next->setDefault(true);
    buttons->addWidget(m_cancel);
    buttons->addStretch();
    buttons->addWidget(m_back);
    buttons->addWidget(m_next);
    root->addLayout(buttons);

    connect(m_cancel, &QPushButton::clicked, this, &QDialog::reject);
    connect(m_back, &QPushButton::clicked, this, [this] { goTo(m_pages->currentIndex() - 1); });
    connect(m_next, &QPushButton::clicked, this, [this] {
        if (m_pages->currentIndex() == PageCount - 1)
            accept();
        else
            goTo(m_pages->currentIndex() + 1);
    });
    connect(&Language::instance(), &Language::changed, this, [this] { goTo(m_pages->currentIndex()); });

    goTo(0);
}

void FirstRunWizard::bindLabel(QWidget *widget, const Text &text)
{
    m_texts.append([widget, text] {
        if (auto *label = qobject_cast<QLabel *>(widget))
            label->setText(tx(text));
        else if (auto *button = qobject_cast<QAbstractButton *>(widget))
            button->setText(tx(text));
    });
}

void FirstRunWizard::goTo(int page)
{
    m_pages->setCurrentIndex(qBound(0, page, PageCount - 1));
    const int index = m_pages->currentIndex();
    setWindowTitle(tx({"Kreator pierwszego uruchomienia", "First-run wizard"}));
    for (const auto &apply : std::as_const(m_texts))
        apply();
    m_step->setText(tx({"Krok %1 z %2", "Step %1 of %2"}).arg(index + 1).arg(PageCount));
    m_cancel->setText(tx({"Pomiń kreator", "Skip wizard"}));
    m_back->setText(tx({"Wstecz", "Back"}));
    m_back->setEnabled(index > 0);
    m_next->setText(index == PageCount - 1 ? tx({"Zakończ", "Finish"}) : tx({"Dalej", "Next"}));
    updateSummary();
}

FirstRunWizard::Selection FirstRunWizard::selection() const
{
    Selection result;
    QStringList wanted;
    const int browser = m_browserGroup->checkedId();
    if (browser >= 0 && browser < m_browserNames.size())
        wanted << m_browserNames.at(browser);
    for (qsizetype i = 0; i < m_bundleChecks.size(); ++i)
        if (m_bundleChecks.at(i)->isChecked())
            wanted += m_bundleApps.at(i);

    QSet<QString> seen;
    for (const QString &name : std::as_const(wanted)) {
        const CatalogApp *app = findApp(name);
        if (!app || seen.contains(name))
            continue;
        seen.insert(name);
        if (isInstalled(m_state, *app))
            continue;
        if (app->multilib && !m_state.multilib) {
            result.skipped << name + tx({" (wymaga multilib)", " (needs multilib)"});
            continue;
        }
        if (!app->flatpak.isEmpty() && !m_state.flathub) {
            result.skipped << name + tx({" (wymaga Flathub)", " (needs Flathub)"});
            continue;
        }
        result.names << name;
        result.packages += app->packages;
        if (!app->flatpak.isEmpty())
            result.flatpaks << app->flatpak;
        result.vulkan32 = result.vulkan32 || app->vulkan32;
    }
    result.packages.removeDuplicates();
    return result;
}

void FirstRunWizard::updateSummary()
{
    const Selection chosen = selection();
    QString text = chosen.names.isEmpty()
                       ? tx({"Nic nie zostanie zainstalowane.", "Nothing will be installed."})
                       : tx({"Zostanie zainstalowane: ", "Will be installed: "}) + chosen.names.join(", ");
    if (!chosen.skipped.isEmpty())
        text += "\n" + tx({"Pominięte: ", "Skipped: "}) + chosen.skipped.join(", ")
                + tx({". Włącz to w „Pierwszych krokach”.", ". Enable it in First Steps."});
    m_summary->setText(text);
}

QList<Task> FirstRunWizard::tasks() const
{
    QList<Task> result;
    if (m_light->isChecked() || m_dark->isChecked()) {
        const bool dark = m_dark->isChecked();
        result.append({dark ? Text{"Ciemny motyw", "Dark theme"} : Text{"Jasny motyw", "Light theme"},
                       {{"plasma-apply-colorscheme", {dark ? "BreezeDark" : "BreezeLight"}}}});
    }
    Selection chosen = selection();
    if (chosen.vulkan32)
        chosen.packages.prepend(gpuVulkanPackage32());
    if (!chosen.packages.isEmpty())
        result.append({{"Instalacja programów", "Installing software"}, {rootCommand("install", chosen.packages)}});
    if (!chosen.flatpaks.isEmpty()) {
        Task task{{"Instalacja programów z Flathub", "Installing apps from Flathub"}, {}};
        for (const QString &id : std::as_const(chosen.flatpaks))
            task.commands.append({"flatpak", {"install", "-y", "--noninteractive", "flathub", id}});
        result.append(task);
    }
    return result;
}
