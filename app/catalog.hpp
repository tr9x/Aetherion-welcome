#pragma once

#include "i18n.hpp"

#include <QList>
#include <QStringList>

struct CatalogApp {
    QString name;
    QString icon;
    Text title; // the name again, for the search box
    Text description;
    Text help; // plain-language explanation for the "?" button; falls back to the description
    QStringList packages;
    QString flatpak; // Flathub application id; empty for pacman apps
    bool multilib = false;
    bool vulkan32 = false;
};

struct Category {
    Text title;
    QString icon;
    QList<CatalogApp> apps;
};

struct Bundle {
    Text title;
    Text description;
    Text help;
    QString icon;
    QStringList apps; // names of catalog entries
};

struct Catalog {
    QList<Category> categories;
    QList<Bundle> bundles;
    bool isEmpty() const { return categories.isEmpty(); }
};

// Entries with missing fields or invalid package names are skipped.
Catalog parseCatalog(const QByteArray &json);

// /etc override, then the packaged file, then the copy built into the program.
const Catalog &appCatalog();
