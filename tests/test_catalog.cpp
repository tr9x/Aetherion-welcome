#include "catalog.hpp"

#include <QFile>
#include <QSet>

#include <cstdio>
#include <cstdlib>

namespace {

void check(bool condition, const char *what)
{
    if (condition)
        return;
    std::fprintf(stderr, "FAILED: %s\n", what);
    std::exit(EXIT_FAILURE);
}

QByteArray read(const char *path)
{
    QFile file(QString::fromLocal8Bit(path));
    check(file.open(QIODevice::ReadOnly), path);
    return file.readAll();
}

} // namespace

// Arguments: apps.json and packages.txt (the list CI checks against the Arch repositories).
int main(int argc, char *argv[])
{
    check(argc == 3, "two file arguments");
    const Catalog catalog = parseCatalog(read(argv[1]));
    const QList<Category> &categories = catalog.categories;
    const QList<QByteArray> words = read(argv[2]).simplified().split(' ');
    const QSet<QByteArray> known(words.begin(), words.end());

    int apps = 0;
    for (const Category &category : categories) {
        check(*category.title.pl && *category.title.en, "category title in both languages");
        for (const CatalogApp &app : category.apps) {
            ++apps;
            check(*app.description.pl && *app.description.en, "description in both languages");
            check(app.packages.isEmpty() != app.flatpak.isEmpty(), "pacman packages or a Flatpak id, not both");
            for (const QString &package : app.packages)
                check(known.contains(package.toUtf8()), "package is listed in packages.txt");
        }
    }
    check(categories.size() == 8 && apps == 36, "no entry was silently dropped");

    check(catalog.bundles.size() == 4, "all bundles resolve");
    for (const Bundle &bundle : catalog.bundles)
        check(*bundle.title.pl && *bundle.title.en && bundle.apps.size() >= 4, "bundle is complete");
    check(parseCatalog(R"({"categories":[{"apps":[{"name":"x","flatpak":"--user"}]}]})").isEmpty(),
          "option-like Flatpak id is rejected");
    check(parseCatalog("broken").isEmpty(), "broken file gives nothing");
    check(parseCatalog(R"({"categories":[{"apps":[{"name":"x","packages":["--root=/"]}]}]})").isEmpty(),
          "option-like package name is rejected");
    check(parseCatalog(R"({"categories":[{"title":{"pl":"a","en":"a"},"apps":[{"name":"x","packages":["x"]}]}],
                          "bundles":[{"apps":["x","missing"]}]})").bundles.first().apps == QStringList{"x"},
          "unknown bundle members are dropped");
    return EXIT_SUCCESS;
}
