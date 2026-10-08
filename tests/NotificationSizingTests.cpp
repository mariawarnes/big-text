#include "NotificationSizing.h"
#include <iostream>
#include <limits>

int main()
{
    int failures = 0;
    auto check = [&](bool condition, const char* description) {
        if (!condition) { std::cerr << description << '\n'; ++failures; }
    };
    const double line = readable::AnnouncementWidth(-404, 104);
    check(line == 600, "full line width comes from native pre-animation centering");
    check(readable::AnnouncementWidth(-428, 128) == line, "shout animation uses its own end offset");
    check(readable::AnnouncementWidth(0, 104) == 0, "uninitialized announcement has no measured width");
    check(readable::AnnouncementWidth(std::numeric_limits<double>::infinity(), 104) == 0,
        "invalid native measurements are rejected");
    const auto fitted = readable::FitAnnouncementScale(2.5, line, 1, 1152);
    check(fitted > 1 && fitted < 2.5 && (line + 32) * fitted <= 1152.001,
        "long announcement fits screen width including glyph overhang");
    check(readable::FitAnnouncementScale(2, 300, 1, 1152) == 2,
        "short announcement retains requested size");
    check(readable::FitAnnouncementScale(2, line, 2, 1152) == 1,
        "ancestor HUD scaling is included in fitting");
    check(readable::FitAnnouncementScale(1, line, 1, 1152) == 1,
        "reset restores native scale");
    for (int tick = 0; tick < 10000; ++tick)
        check(readable::FitAnnouncementScale(2.5, line, 1, 1152) == fitted,
            "animation progress never changes fitted size");
    return failures ? 1 : 0;
}
