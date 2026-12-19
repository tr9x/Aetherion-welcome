#include "services.hpp"

#include <QRegularExpression>

#include <algorithm>

QString serviceUnitTypesArgument()
{
    return serviceUnitTypes().join(',');
}

static bool listedType(const QString &name)
{
    const qsizetype dot = name.lastIndexOf('.');
    return dot > 0 && serviceUnitTypes().contains(name.mid(dot + 1));
}

QList<ServiceUnit> parseServiceList(const QString &output, bool user)
{
    QList<ServiceUnit> units;
    static const QRegularExpression space(QStringLiteral("\\s+"));
    for (const QString &line : output.split('\n', Qt::SkipEmptyParts)) {
        const QStringList fields = line.trimmed().split(space, Qt::SkipEmptyParts);
        if (fields.size() < 4 || !listedType(fields.first()))
            continue;
        ServiceUnit unit;
        unit.name = fields.at(0);
        unit.active = fields.at(2);
        unit.sub = fields.at(3);
        unit.description = fields.mid(4).join(' ');
        unit.user = user;
        units.append(unit);
    }
    std::sort(units.begin(), units.end(), [](const ServiceUnit &a, const ServiceUnit &b) {
        if (a.failed() != b.failed())
            return a.failed();
        return a.name < b.name;
    });
    return units;
}

bool validUnitName(const QString &name)
{
    static const QRegularExpression pattern(QStringLiteral("\\A[A-Za-z0-9][A-Za-z0-9@:_.-]*\\.[a-z]+\\z"));
    return pattern.match(name).hasMatch() && listedType(name);
}

bool restartableUnit(const QString &name)
{
    return validUnitName(name)
           && (name.endsWith(QLatin1String(".service")) || name.endsWith(QLatin1String(".socket"))
               || name.endsWith(QLatin1String(".timer")) || name.endsWith(QLatin1String(".path")));
}
