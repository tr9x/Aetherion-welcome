#pragma once

#include <QUrl>

#include <QSet>
#include <QString>
#include <QStringList>

// Snapshot of the machine. probeSystem() blocks, so call it from a worker thread.
struct SystemState {
    QSet<QString> installed;
    QStringList orphans;
    QString plasmaVersion;
    int pendingUpdates = 0;
    qint64 diskFreeBytes = 0;
    int diskUsedPercent = 0;
    bool recentlyUpgraded = false;
    bool firewalld = false;
    bool systemUpToDate = false;
    bool pacmanTuned = false;
    bool multilib = false;
    bool firewall = false;
    bool localRtc = false;
    bool snapshotsReady = false;
    QStringList pacnew;
    bool flathub = false;
    QSet<QString> flatpaks; // installed Flatpak application ids

    bool hasAll(const QStringList &packages) const;
};

SystemState probeSystem();
QString gpuVulkanPackage32();

struct GpuSetup {
    QStringList packages;
    bool legacyNvidia = false; // older than Turing: not supported by nvidia-open
};
GpuSetup detectGpuSetup();

// Blocking; run in a worker thread.
QString buildReport();

// True when started from the installation medium (archiso).
bool isLiveSession();
// [News] Url= from /etc/aetherion-welcome/welcome.conf; empty unless it is an https URL.
QUrl distroNewsUrl();
// Program and arguments of the system installer; empty when none is available.
QStringList installerCommand();

struct HealthReport {
    QStringList failedUnits;
    int journalErrors = 0;
    bool rebootNeeded = false;
    QString runningKernel;
    qint64 diskFreeBytes = 0;
    int diskUsedPercent = 0;
    int daysSinceUpgrade = -1; // -1: unknown
    QStringList pacnew;
    int orphans = 0;
    QStringList history; // newest first
};
// Blocking; run in a worker thread.
HealthReport probeHealth();

namespace trayautostart {
bool isEnabled();
bool setEnabled(bool enabled);
} // namespace trayautostart

namespace autostart {
bool isEnabled();
bool setEnabled(bool enabled);
} // namespace autostart
