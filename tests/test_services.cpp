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

    check(validServiceName("cups.service") && validServiceName("getty@tty1.service"), "valid names");
    check(!validServiceName("--now.service") && !validServiceName("a;b.service") && !validServiceName("cups.timer")
              && !validServiceName("-x.service") && !validServiceName("cups.service\n"),
          "invalid names are rejected");
    return 0;
}
