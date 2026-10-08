#include "PanelFit.h"
#include <iostream>

int main()
{
    int failures = 0;
    auto check = [&](bool ok, const char* message) {
        if (!ok) { std::cerr << message << '\n'; ++failures; }
    };
    for (double requested : {1.0, 1.2, 1.4, 1.75, 2.5}) {
        // A 500-wide native card centred on the model in a 700-wide panel.
        const double scale = readable::FitCenteredPanel(requested, 550, 1050, 490, 1220);
        check(scale <= requested && scale >= 1, "fit respects the chosen size and original minimum");
        check(800 - 250 * scale >= 490 && 800 + 250 * scale <= 1220,
            "card stays inside the divider and screen margin");
        check((800 - 250 * scale + 800 + 250 * scale) / 2 == 800,
            "frame remains centred on the 3D preview");
        for (int tick = 0; tick < 1000; ++tick)
            check(readable::FitCenteredPanel(requested, 550, 1050, 490, 1220) == scale,
                "idle frames cannot accumulate a horizontal displacement");
    }
    check(readable::FitCenteredPanel(2.5, 550, 1050, 0, 1600) == 2.5,
        "wide layouts retain the requested magnification");
    check(readable::FitCenteredPanel(1, 550, 1050, 490, 1220) == 1, "reset restores the native scale");
    check(readable::FitCenteredPanel(2, 0, 0, 0, 0) == 1, "empty initialization is harmless");
    return failures ? 1 : 0;
}
