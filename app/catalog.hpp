#pragma once

#include "i18n.hpp"

#include <QList>
#include <QStringList>

struct CatalogApp {
    QString name;
    QString icon;
    Text title; // the name again, for the search box
    Text description;
    QStringList packages;
    bool multilib = false;
    bool vulkan32 = false;
};

struct Category {
    Text title;
    QString icon;
    QList<CatalogApp> apps;
};

// Entries with missing fields or invalid package names are skipped.
QList<Category> parseCatalog(const QByteArray &json);

// /etc override, then the packaged file, then the copy built into the program.
const QList<Category> &appCatalog();
