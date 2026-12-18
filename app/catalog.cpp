#include "catalog.hpp"

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QSet>

#include <deque>

namespace {

// Text holds plain pointers, so the bytes must live as long as the program.
const char *keep(const QString &value)
{
    static std::deque<QByteArray> storage;
    return storage.emplace_back(value.toUtf8()).constData();
}

Text readText(const QJsonValue &value)
{
    const QJsonObject object = value.toObject();
    return {keep(object.value("pl").toString()), keep(object.value("en").toString())};
}

bool validPackage(const QString &name)
{
    // Same rule as the root helper: a name can never look like an option.
    static const QRegularExpression pattern(QStringLiteral("\\A[a-z0-9@_+][a-z0-9@._+-]*\\z"));
    return pattern.match(name).hasMatch();
}

} // namespace

Catalog parseCatalog(const QByteArray &json)
{
    Catalog catalog;
    const QJsonObject root = QJsonDocument::fromJson(json).object();
    QSet<QString> names;
    const QJsonArray sections = root.value("categories").toArray();
    for (const QJsonValue &sectionValue : sections) {
        const QJsonObject section = sectionValue.toObject();
        Category category{readText(section.value("title")), section.value("icon").toString(), {}};
        const QJsonArray apps = section.value("apps").toArray();
        for (const QJsonValue &appValue : apps) {
            const QJsonObject object = appValue.toObject();
            CatalogApp app;
            app.name = object.value("name").toString();
            app.icon = object.value("icon").toString();
            app.flatpak = object.value("flatpak").toString();
            const QJsonArray packages = object.value("packages").toArray();
            bool valid = !app.name.isEmpty() && (!packages.isEmpty() || !app.flatpak.isEmpty());
            for (const QJsonValue &package : packages) {
                valid = valid && validPackage(package.toString());
                app.packages << package.toString();
            }
            static const QRegularExpression flatpakId(QStringLiteral("\\A[A-Za-z0-9][A-Za-z0-9._-]*\\z"));
            valid = valid && (app.flatpak.isEmpty() || (app.packages.isEmpty() && flatpakId.match(app.flatpak).hasMatch()));
            if (!valid)
                continue;
            const char *name = keep(app.name);
            app.title = {name, name};
            app.description = readText(object.value("description"));
            app.help = readText(object.value("help"));
            if (!*app.help.pl || !*app.help.en)
                app.help = app.description;
            app.multilib = object.value("multilib").toBool();
            app.vulkan32 = object.value("vulkan32").toBool();
            names.insert(app.name);
            category.apps.append(app);
        }
        if (!category.apps.isEmpty())
            catalog.categories.append(category);
    }
    const QJsonArray bundles = root.value("bundles").toArray();
    for (const QJsonValue &bundleValue : bundles) {
        const QJsonObject object = bundleValue.toObject();
        Bundle bundle{readText(object.value("title")), readText(object.value("description")),
                      readText(object.value("help")), object.value("icon").toString(), {}};
        if (!*bundle.help.pl || !*bundle.help.en)
            bundle.help = bundle.description;
        for (const QJsonValue &name : object.value("apps").toArray()) {
            if (names.contains(name.toString())) // unknown names are dropped, e.g. after a local edit
                bundle.apps << name.toString();
        }
        if (!bundle.apps.isEmpty())
            catalog.bundles.append(bundle);
    }
    return catalog;
}

const Catalog &appCatalog()
{
    static const Catalog catalog = [] {
        for (const char *path : {"/etc/aetherion-welcome/apps.json", "/usr/share/aetherion-welcome/apps.json",
                                 ":/apps.json"}) {
            QFile file(QString::fromLatin1(path));
            if (!file.open(QIODevice::ReadOnly))
                continue;
            Catalog parsed = parseCatalog(file.read(1024 * 1024));
            if (!parsed.isEmpty())
                return parsed;
            qWarning("Ignoring unreadable application list: %s", path);
        }
        return Catalog{};
    }();
    return catalog;
}
