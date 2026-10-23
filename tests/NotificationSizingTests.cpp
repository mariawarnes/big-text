#include "NotificationSizing.h"
#include <iostream>
#include <limits>

int main()
{
    int failures = 0;
    auto check = [&](bool condition, const char* description) {
        if (!condition) { std::cerr << description << '\n'; ++failures; }
    };
    const double line = bigtext::AnnouncementWidth(-404, 104);
    check(line == 600, "full line width comes from native pre-animation centering");
    check(bigtext::AnnouncementWidth(-428, 128) == line, "shout animation uses its own end offset");
    check(bigtext::AnnouncementWidth(0, 104) == 0, "uninitialized announcement has no measured width");
    check(bigtext::AnnouncementWidth(std::numeric_limits<double>::infinity(), 104) == 0,
        "invalid native measurements are rejected");
    const auto fitted = bigtext::FitAnnouncementScale(2.5, line, 1, 1152);
    check(fitted > 1 && fitted < 2.5 && (line + 32) * fitted <= 1152.001,
        "long announcement fits screen width including glyph overhang");
    check(bigtext::FitAnnouncementScale(2, 300, 1, 1152) == 2,
        "short announcement retains requested size");
    check(bigtext::FitAnnouncementScale(2, line, 2, 1152) == 1,
        "ancestor HUD scaling is included in fitting");
    check(bigtext::FitAnnouncementScale(1, line, 1, 1152) == 1,
        "reset restores native scale");
    for (int tick = 0; tick < 10000; ++tick)
        check(bigtext::FitAnnouncementScale(2.5, line, 1, 1152) == fitted,
            "animation progress never changes fitted size");
    return failures ? 1 : 0;
}
