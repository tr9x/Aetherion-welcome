#include "system.hpp"

#include "config.hpp"
#include "i18n.hpp"

#include <QDateTime>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QProcess>
#include <QRegularExpression>
#include <QSettings>
#include <QStandardPaths>
#include <QStorageInfo>
#include <QSysInfo>

#include <algorithm>
#include <optional>

namespace {

std::optional<QString> run(const QString &program, const QStringList &args)
{
    QProcess process;
    process.start(program, args);
    if (!process.waitForFinished(15000) || process.exitStatus() != QProcess::NormalExit)
        return std::nullopt;
    return QString::fromUtf8(process.readAllStandardOutput()).trimmed();
}

QString readFile(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return {};
    return QString::fromUtf8(file.readAll());
}

bool hasLine(const QString &content, const QString &pattern)
{
    return QRegularExpression(pattern, QRegularExpression::MultilineOption).match(content).hasMatch();
}

// True when pacman.log shows a full upgrade started within the last seven days.
bool upgradedRecently()
{
    QFile log("/var/log/pacman.log");
    if (!log.open(QIODevice::ReadOnly))
        return false;
    constexpr qint64 tail = 2 * 1024 * 1024;
    if (log.size() > tail)
        log.seek(log.size() - tail);
    const QString content = QString::fromUtf8(log.readAll());
    const qsizetype at = content.lastIndexOf("starting full system upgrade");
    if (at < 0)
        return false;
    const qsizetype open = content.lastIndexOf('[', content.lastIndexOf("[PACMAN]", at) - 1);
    if (open < 0)
        return false;
    const QString stamp = content.mid(open + 1, content.indexOf(']', open) - open - 1);
    const QDateTime when = QDateTime::fromString(stamp, Qt::ISODate);
    return when.isValid() && when.daysTo(QDateTime::currentDateTime()) < 7;
}

QString overridePath()
{
    return QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation)
           + "/autostart/" + qs(cfg::APP_ID) + ".desktop";
}

} // namespace

bool SystemState::hasAll(const QStringList &packages) const
{
    return std::all_of(packages.begin(), packages.end(),
                       [this](const QString &name) { return installed.contains(name); });
}

SystemState probeSystem()
{
    SystemState state;
    if (const auto out = run("pacman", {"-Qq"})) {
        const QStringList names = out->split('\n', Qt::SkipEmptyParts);
        state.installed = QSet<QString>(names.begin(), names.end());
    }
    if (const auto out = run("pacman", {"-Qtdq"}))
        state.orphans = out->split('\n', Qt::SkipEmptyParts);

    const auto pending = run("pacman", {"-Qu"});
    state.pendingUpdates = pending ? static_cast<int>(pending->split('\n', Qt::SkipEmptyParts).size()) : 0;
    state.recentlyUpgraded = upgradedRecently();
    state.systemUpToDate = pending && pending->isEmpty() && state.recentlyUpgraded;

    const QStorageInfo root = QStorageInfo::root();
    if (root.isValid() && root.bytesTotal() > 0) {
        state.diskFreeBytes = root.bytesAvailable();
        state.diskUsedPercent = static_cast<int>(100 - root.bytesAvailable() * 100 / root.bytesTotal());
    }
    const auto other = run("systemctl", {"is-active", "firewalld.service"});
    state.firewalld = other && *other == "active";

    const QString conf = readFile("/etc/pacman.conf");
    state.pacmanTuned = hasLine(conf, "^\\s*ParallelDownloads\\s*=") && hasLine(conf, "^\\s*Color\\s*$")
                        && readFile("/etc/pacman.d/mirrorlist").contains("Reflector");
    state.multilib = hasLine(conf, "^\\s*\\[multilib\\]")
                     && QFileInfo::exists("/var/lib/pacman/sync/multilib.db");

    const auto active = run("systemctl", {"is-active", "ufw.service"});
    state.firewall = active && *active == "active"
                     && hasLine(readFile("/etc/ufw/ufw.conf"), "^ENABLED=yes");

    const auto rtc = run("timedatectl", {"show", "-p", "LocalRTC", "--value"});
    state.localRtc = rtc && *rtc == "yes";

    QDirIterator configs("/etc", {"*.pacnew", "*.pacsave"}, QDir::Files, QDirIterator::Subdirectories);
    while (configs.hasNext() && state.pacnew.size() < 50)
        state.pacnew << configs.next();
    state.pacnew.sort();

    state.snapshotsReady = state.installed.contains("timeshift")
                           && hasLine(readFile("/etc/timeshift/timeshift.json"),
                                      "\"backup_device_uuid\"\\s*:\\s*\"[^\"]+\"");

    if (const auto out = run("flatpak", {"remotes", "--system", "--columns=name"}))
        state.flathub = out->split('\n').contains("flathub");

    if (const auto out = run("plasmashell", {"--version"}))
        state.plasmaVersion = out->section(' ', -1);
    return state;
}

QString gpuVulkanPackage32()
{
    const QDir drm("/sys/class/drm");
    QStringList vendors;
    for (const QString &card : drm.entryList({"card?"}, QDir::Dirs))
        vendors << readFile(drm.filePath(card + "/device/vendor")).trimmed();
    if (vendors.contains("0x10de") && QFileInfo::exists("/usr/lib/libGLX_nvidia.so.0"))
        return "lib32-nvidia-utils";
    if (vendors.contains("0x1002"))
        return "lib32-vulkan-radeon";
    if (vendors.contains("0x8086"))
        return "lib32-vulkan-intel";
    if (vendors.contains("0x10de"))
        return "lib32-vulkan-nouveau";
    return "lib32-vulkan-swrast";
}

GpuSetup detectGpuSetup()
{
    GpuSetup setup;
    setup.packages << "mesa";
    const QDir drm("/sys/class/drm");
    for (const QString &card : drm.entryList({"card?"}, QDir::Dirs)) {
        const QString vendor = readFile(drm.filePath(card + "/device/vendor")).trimmed();
        if (vendor == "0x1002") {
            setup.packages << "vulkan-radeon";
        } else if (vendor == "0x8086") {
            setup.packages << "vulkan-intel" << "intel-media-driver";
        } else if (vendor == "0x10de") {
            const uint device = readFile(drm.filePath(card + "/device/device")).trimmed().toUInt(nullptr, 16);
            // Turing starts at 0x1e00; Pascal, Maxwell and Volta sit below it.
            if (device < 0x1e00) {
                setup.legacyNvidia = true;
                setup.packages << "vulkan-nouveau";
                continue;
            }
            QStringList kernels;
            const QDir modules("/usr/lib/modules");
            for (const QString &version : modules.entryList(QDir::Dirs | QDir::NoDotAndDotDot)) {
                const QString name = readFile(modules.filePath(version + "/pkgbase")).trimmed();
                if (!name.isEmpty())
                    kernels << name;
            }
            kernels.removeDuplicates();
            if (kernels.isEmpty() || kernels == QStringList{"linux"}) {
                setup.packages << "nvidia-open";
            } else if (kernels == QStringList{"linux-lts"}) {
                setup.packages << "nvidia-open-lts";
            } else {
                setup.packages << "nvidia-open-dkms";
                for (const QString &kernel : std::as_const(kernels))
                    setup.packages << kernel + "-headers";
            }
            setup.packages << "nvidia-utils";
        }
    }
    setup.packages.removeDuplicates();
    return setup;
}

QString buildReport()
{
    const auto section = [](const QString &title, const QString &program, const QStringList &args) {
        const auto out = run(program, args);
        const QString body = !out ? QStringLiteral("(unavailable)")
                             : out->isEmpty() ? QStringLiteral("(none)")
                                              : *out;
        return "== " + title + " ==\n" + body + "\n\n";
    };
    QString report = "Aetherion Welcome " APP_VERSION " diagnostic report\n\n";
    report += section("Kernel", "uname", {"-srm"});
    report += section("Plasma", "plasmashell", {"--version"});
    report += section("Graphics", "bash", {"-c", "lspci -nnk | grep -A3 -Ei 'vga|3d|display'"});
    report += section("Disks", "df", {"-h", "-x", "tmpfs", "-x", "devtmpfs"});
    report += section("Failed services", "systemctl", {"--failed", "--no-pager", "--plain"});
    report += section("Errors since boot", "journalctl", {"-b", "-p", "3", "-n", "40", "--no-pager", "-o", "cat"});
    report += section("Recent package log", "tail", {"-n", "30", "/var/log/pacman.log"});

    const QString user = qEnvironmentVariable("USER");
    const QString host = QSysInfo::machineHostName();
    if (user.size() > 2)
        report.replace(user, "<user>");
    if (host.size() > 2)
        report.replace(host, "<host>");
    report.replace(QRegularExpression("\\b([0-9a-fA-F]{2}:){5}[0-9a-fA-F]{2}\\b"), "<mac>");
    report.replace(QRegularExpression("\\b(\\d{1,3}\\.){3}\\d{1,3}\\b"), "<ip>");
    report.replace(QRegularExpression("\\b([0-9a-fA-F]{1,4}:){3,7}[0-9a-fA-F]{1,4}\\b"), "<ip>");
    return report;
}

bool isLiveSession()
{
    // The variable lets the Live layout be checked on an installed system; it only changes what is shown.
    const QString forced = qEnvironmentVariable("AETHERION_LIVE");
    if (!forced.isEmpty())
        return forced == "1";
    return QFileInfo::exists("/run/archiso") || readFile("/proc/cmdline").contains("archisobasedir=");
}

QStringList installerCommand()
{
    const QSettings config("/etc/aetherion-welcome/welcome.conf", QSettings::IniFormat);
    const QString configured = config.value("Live/Installer").toString();
    if (!configured.isEmpty())
        return QProcess::splitCommand(configured);
    if (!QStandardPaths::findExecutable("calamares").isEmpty())
        return {"pkexec", "calamares"};
    if (!QStandardPaths::findExecutable("archinstall").isEmpty()
        && !QStandardPaths::findExecutable("konsole").isEmpty())
        return {"konsole", "-e", "sudo", "archinstall"};
    return {};
}

namespace autostart {

bool isEnabled()
{
    return !hasLine(readFile(overridePath()), "^Hidden\\s*=\\s*true");
}

bool setEnabled(bool enabled)
{
    const QString path = overridePath();
    bool ok = true;
    if (enabled) {
        // Removing the user override brings back /etc/xdg/autostart.
        ok = !QFile::exists(path) || QFile::remove(path);
    } else {
        ok = QDir().mkpath(QFileInfo(path).absolutePath());
        QFile file(path);
        ok = ok && file.open(QIODevice::WriteOnly | QIODevice::Truncate)
             && file.write("[Desktop Entry]\nType=Application\nName=Aetherion Welcome\nHidden=true\n") > 0;
    }
    if (ok)
        QSettings().setValue("autostart", enabled);
    return ok;
}

} // namespace autostart
