#pragma once

// Places the program can send the user to and highlight: other pages' options by their Polish title
// (the same key the search and the "?" texts use). `--check-help` verifies every entry still exists.
namespace page {
enum Index { Welcome, FirstSteps, Software, Troubleshoot, Health, Tools, About };
}

namespace target {
inline constexpr const char *Upgrade = "Pełna aktualizacja systemu";
inline constexpr const char *Firewall = "Zapora sieciowa (ufw)";
inline constexpr const char *Snapshots = "Migawki systemu (Timeshift)";
inline constexpr const char *DiskFull = "Brak miejsca na dysku";
inline constexpr const char *Pacnew = "Pliki .pacnew po aktualizacji";
} // namespace target

struct Target {
    int page;
    const char *title;
};

inline constexpr Target allTargets[] = {
    {page::FirstSteps, target::Upgrade},     {page::FirstSteps, target::Firewall},
    {page::FirstSteps, target::Snapshots},   {page::Troubleshoot, target::DiskFull},
    {page::Troubleshoot, target::Pacnew},
};
