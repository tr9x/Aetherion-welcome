#include "notifier.hpp"

#include <cstdio>
#include <cstdlib>

namespace {

void check(bool condition, const char *what)
{
    if (condition)
        return;
    std::fprintf(stderr, "FAILED: %s\n", what);
    std::exit(EXIT_FAILURE);
}

} // namespace

int main()
{
    check(UpdateNotifier::countUpdates("") == 0, "empty output");
    check(UpdateNotifier::countUpdates("\n\n  \n") == 0, "blank lines are not updates");
    check(UpdateNotifier::countUpdates("linux 6.1-1 -> 6.2-1\n") == 1, "one update");
    check(UpdateNotifier::countUpdates("a 1 -> 2\nb 3 -> 4\n\nc 5 -> 6") == 3, "three updates");
    return EXIT_SUCCESS;
}
