#include "CharacterSizing.h"
#include <iostream>
#include <cmath>

int main()
{
    int failures = 0;
    auto check = [&](bool ok, const char* message) {
        if (!ok) { std::cerr << message << '\n'; ++failures; }
    };
    // Fit about the actual native centre: a safe-zone shift toward the right
    // must tighten the right allowance rather than using width alone.
    for (double centre : {540.0, 640.0, 740.0}) {
        const double factor = readable::FitCharacterStrip(2.5, centre, 432, 32, 1248);
        check(centre - factor * 432 >= 32 - .001, "left edge stays inside safe area");
        check(centre + factor * 432 <= 1248 + .001, "right edge stays inside safe area");
    }
    check(readable::FitCharacterStrip(1, 640, 432, 32, 1248) == 1, "strip reset restores original scale");
    // Selected and unselected slots keep their original track while there is
    // room; a taller/wrapped label reserves a real gap before the track.
    for (double original : {23.25, 49.75}) {
        for (double labelBottom : {20.0, 50.0, 95.0, 145.0}) {
            const double result = readable::CharacterTrackY(original, labelBottom, 5, 2.5);
            check(result >= original, "track does not move above its native position");
            check(result >= labelBottom + 5, "track clears the enlarged label");
            for (int i = 0; i < 10000; ++i)
                check(readable::CharacterTrackY(original, labelBottom, 5, 2.5) == result, "track remains stable during idle refreshes");
            check(readable::CharacterTrackY(original, labelBottom, 5, 1) == original, "track reset restores native position");
        }
    }
    return failures ? 1 : 0;
}
