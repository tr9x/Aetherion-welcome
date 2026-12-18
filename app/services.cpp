#include "services.hpp"

#include <QRegularExpression>

#include <algorithm>

QList<ServiceUnit> parseServiceList(const QString &output, bool user)
{
    QList<ServiceUnit> units;
    static const QRegularExpression space(QStringLiteral("\\s+"));
    for (const QString &line : output.split('\n', Qt::SkipEmptyParts)) {
        QStringList fields = line.trimmed().split(space, Qt::SkipEmptyParts);
        if (fields.size() < 4 || !fields.first().endsWith(QLatin1String(".service")))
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

bool validServiceName(const QString &name)
{
    static const QRegularExpression pattern(QStringLiteral("\\A[A-Za-z0-9][A-Za-z0-9@:_.-]*\\.service\\z"));
    return pattern.match(name).hasMatch();
}
