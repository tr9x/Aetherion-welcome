#include "catalog.hpp"

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>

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

QList<Category> parseCatalog(const QByteArray &json)
{
    QList<Category> categories;
    const QJsonArray sections = QJsonDocument::fromJson(json).object().value("categories").toArray();
    for (const QJsonValue &sectionValue : sections) {
        const QJsonObject section = sectionValue.toObject();
        Category category{readText(section.value("title")), section.value("icon").toString(), {}};
        const QJsonArray apps = section.value("apps").toArray();
        for (const QJsonValue &appValue : apps) {
            const QJsonObject object = appValue.toObject();
            CatalogApp app;
            app.name = object.value("name").toString();
            app.icon = object.value("icon").toString();
            const QJsonArray packages = object.value("packages").toArray();
            bool valid = !app.name.isEmpty() && !packages.isEmpty();
            for (const QJsonValue &package : packages) {
                valid = valid && validPackage(package.toString());
                app.packages << package.toString();
            }
            if (!valid)
                continue;
            const char *name = keep(app.name);
            app.title = {name, name};
            app.description = readText(object.value("description"));
            app.multilib = object.value("multilib").toBool();
            app.vulkan32 = object.value("vulkan32").toBool();
            category.apps.append(app);
        }
        if (!category.apps.isEmpty())
            categories.append(category);
    }
    return categories;
}

const QList<Category> &appCatalog()
{
    static const QList<Category> catalog = [] {
        for (const char *path : {"/etc/aetherion-welcome/apps.json", "/usr/share/aetherion-welcome/apps.json",
                                 ":/apps.json"}) {
            QFile file(QString::fromLatin1(path));
            if (!file.open(QIODevice::ReadOnly))
                continue;
            QList<Category> parsed = parseCatalog(file.read(1024 * 1024));
            if (!parsed.isEmpty())
                return parsed;
            qWarning("Ignoring unreadable application list: %s", path);
        }
        return QList<Category>{};
    }();
    return catalog;
}
