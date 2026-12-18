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
    const QList<Category> categories = parseCatalog(read(argv[1]));
    const QList<QByteArray> words = read(argv[2]).simplified().split(' ');
    const QSet<QByteArray> known(words.begin(), words.end());

    int apps = 0;
    for (const Category &category : categories) {
        check(*category.title.pl && *category.title.en, "category title in both languages");
        for (const CatalogApp &app : category.apps) {
            ++apps;
            check(*app.description.pl && *app.description.en, "description in both languages");
            for (const QString &package : app.packages)
                check(known.contains(package.toUtf8()), "package is listed in packages.txt");
        }
    }
    check(categories.size() == 6 && apps == 27, "no entry was silently dropped");

    check(parseCatalog("broken").isEmpty(), "broken file gives nothing");
    check(parseCatalog(R"({"categories":[{"apps":[{"name":"x","packages":["--root=/"]}]}]})").isEmpty(),
          "option-like package name is rejected");
    return EXIT_SUCCESS;
}
