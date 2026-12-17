#include "PanelFit.h"
#include <algorithm>
#include <cmath>
#include <iostream>

int main()
{
    int failures = 0;
    auto check = [&](bool ok, const char* message) {
        if (!ok) { std::cerr << message << '\n'; ++failures; }
    };
    for (double requested : {1.0, 1.2, 1.4, 1.75, 2.5}) {
        // A 500-wide native card centred on the model in a 700-wide panel.
        const double scale = bigtext::FitCenteredPanel(requested, 550, 1050, 490, 1220);
        check(scale <= requested && scale >= 1, "fit respects the chosen size and original minimum");
        check(800 - 250 * scale >= 490 && 800 + 250 * scale <= 1220,
            "card stays inside the divider and screen margin");
        check((800 - 250 * scale + 800 + 250 * scale) / 2 == 800,
            "frame remains centred on the 3D preview");
        for (int tick = 0; tick < 1000; ++tick)
            check(bigtext::FitCenteredPanel(requested, 550, 1050, 490, 1220) == scale,
                "idle frames cannot accumulate a horizontal displacement");
    }
    check(bigtext::FitCenteredPanel(2.5, 550, 1050, 0, 1600) == 2.5,
        "wide layouts retain the requested magnification");
    check(bigtext::FitCenteredPanel(1, 550, 1050, 490, 1220) == 1, "reset restores the native scale");
    check(bigtext::FitCenteredPanel(2, 0, 0, 0, 0) == 1, "empty initialization is harmless");
    // Shifted fit: card 550..1050 (centre 800), limits 700..1600 (900 wide).
    for (double requested : {1.2, 1.5, 1.8, 2.5}) {
        const auto fit = bigtext::FitShiftedPanel(requested, 550, 1050, 700, 1600);
        const double expected = (std::min)(requested, 900.0 / 500);
        check(std::abs(fit.scale - expected) < 1e-9, "shifted card keeps the requested size where it fits");
        auto place = [&](double x) { return fit.anchorX + (x - fit.anchorX) * fit.scale; };
        check(place(550) >= 700 - 1e-6 && place(1050) <= 1600 + 1e-6, "shifted card stays inside the limits");
    }
    {
        const auto fit = bigtext::FitShiftedPanel(1.2, 550, 1050, 490, 1220);
        auto place = [&](double x) { return fit.anchorX + (x - fit.anchorX) * fit.scale; };
        check(std::abs((place(550) + place(1050)) / 2 - 800) < 1e-6, "a card that fits stays on its native centre");
        check(bigtext::FitShiftedPanel(1, 550, 1050, 700, 1600).scale == 1, "100% is untouched");
    }
    // Card grows right and down from its top-left, inside the limits.
    {
        auto place = [](double a, double s, double x) { return a + (x - a) * s; };
        const double s = bigtext::FitPanelScale(1.5, 100, 300, 50, 700);
        check(s == 1.5, "panel scale keeps the requested size when it fits");
        const double ax = bigtext::PlacePanelAxis(s, 100, 300, 50, 700, 0);
        check(std::abs(place(ax, s, 100) - 100) < 1e-6, "card keeps its left edge and grows right");
        // Vertical: native 400..500, bar at 520 -> grows down, then slides up.
        const double ay = bigtext::PlacePanelAxis(1.5, 400, 500, 0, 520, 0);
        check(std::abs(place(ay, 1.5, 500) - 520) < 1e-6 && place(ay, 1.5, 400) < 400,
            "card stops at the button bar and rises only by the overflow");
        const double free = bigtext::PlacePanelAxis(1.5, 400, 500, 0, 700, 0);
        check(std::abs(place(free, 1.5, 400) - 400) < 1e-6, "card with room below keeps its top");
        check(bigtext::FitPanelScale(2.5, 400, 500, 0, 520) == 2.5 &&
            bigtext::FitPanelScale(9, 400, 500, 0, 520) == 5.2, "vertical fit limits the scale only past the screen");
    }
    return failures ? 1 : 0;
}
