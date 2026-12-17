#include "Item3DOffset.h"
#include <iostream>

int main()
{
    int failures = 0;
    auto check = [&](bool ok, const char* message) { if (!ok) { ++failures; std::cerr << message << '\n'; } };
    // 720 visible stage rows spanning a frustum of height 0.8 at distance 1:
    // at depth 90 the view is 72 units tall, so 10 rows are 1 unit.
    check(std::abs(bigtext::Item3DUnits(10, 90, .8, 720) - 1) < 1e-9, "stage pixels convert to world units at the item depth");
    check(bigtext::Item3DUnits(10, 0, .8, 720) == 0, "unknown depth leaves the item in place");
    check(bigtext::Item3DUnits(0, 90, .8, 720) == 0, "no offset at 100%");
    return failures ? 1 : 0;
}
