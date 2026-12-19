#pragma once

#include <QList>
#include <QString>
#include <QStringList>

// Unit types the program shows and counts. The health overview and the services window use the same
// list, so the number on the overview always matches what the window shows.
inline const QStringList &serviceUnitTypes()
{
    static const QStringList types{"service", "socket", "timer", "path", "mount", "automount", "swap"};
    return types;
}
// "service,socket,..." for systemctl --type=
QString serviceUnitTypesArgument();

struct ServiceUnit {
    QString name;
    QString active; // active, inactive, failed, activating, ...
    QString sub;
    QString description;
    bool user = false;

    bool failed() const { return active == QLatin1String("failed") || sub == QLatin1String("failed"); }
};

// Parses `systemctl list-units --type=... --all --no-legend --plain`. Failed units come first, then
// alphabetical order. Lines that are not units of a listed type are ignored.
QList<ServiceUnit> parseServiceList(const QString &output, bool user);

// A plain unit name of a listed type; never anything that looks like an option.
bool validUnitName(const QString &name);
// Units a repair may restart: services, sockets, timers and paths (mounts and swap are left alone).
bool restartableUnit(const QString &name);
