#include "services.hpp"

#include <cstdio>
#include <cstdlib>

static void check(bool ok, const char *what)
{
    if (!ok) {
        std::fprintf(stderr, "FAILED: %s\n", what);
        std::exit(1);
    }
}

int main()
{
    const QString output =
        "  NetworkManager.service        loaded active   running Network Manager\n"
        "  bluetooth.service             loaded inactive dead    Bluetooth service\n"
        "  cups.service                  loaded failed   failed  CUPS Scheduler\n"
        "  dev-sda1.device               loaded active   plugged Some device\n"
        "  garbage line\n";
    const auto units = parseServiceList(output, false);
    check(units.size() == 3, "only service units are listed");
    check(units.first().name == "cups.service" && units.first().failed(), "failed units come first");
    check(units.at(1).name == "NetworkManager.service" && units.at(1).description == "Network Manager",
          "description keeps all its words");
    check(!units.at(2).failed(), "an inactive unit is not a failure");
    check(parseServiceList(output, true).first().user, "scope is recorded");
    check(parseServiceList("", false).isEmpty(), "empty output");

    check(parseServiceList("  libvirtd.socket loaded failed failed Libvirt socket\n  x.device loaded active plugged d\n", false).size() == 1,
          "sockets are listed, devices are not");
    check(validUnitName("cups.service") && validUnitName("getty@tty1.service") && validUnitName("libvirtd.socket")
              && validUnitName("home.mount"),
          "valid names");
    check(!validUnitName("--now.service") && !validUnitName("a;b.service") && !validUnitName("cups.device")
              && !validUnitName("-x.service") && !validUnitName("cups.service\n"),
          "invalid names are rejected");
    check(restartableUnit("cups.service") && restartableUnit("libvirtd.socket") && !restartableUnit("home.mount")
              && !restartableUnit("swapfile.swap"),
          "mounts and swap are never restarted");
    return 0;
}
