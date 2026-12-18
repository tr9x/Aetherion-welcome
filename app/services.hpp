#pragma once

#include <QList>
#include <QString>

struct ServiceUnit {
    QString name;
    QString active; // active, inactive, failed, activating, ...
    QString sub;
    QString description;
    bool user = false;

    bool failed() const { return active == QLatin1String("failed") || sub == QLatin1String("failed"); }
};

// Parses `systemctl list-units --type=service --all --no-legend --plain`. Failed units come first,
// then alphabetical order. Lines that are not service units are ignored.
QList<ServiceUnit> parseServiceList(const QString &output, bool user);

// Same rule as the root helper: only plain service names, never anything that looks like an option.
bool validServiceName(const QString &name);
