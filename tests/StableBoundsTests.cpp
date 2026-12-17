#include <RE/Skyrim.h>
#include "WidgetBounds.h"
#include <cmath>
#include <iostream>

int main()
{
    int failures = 0;
    auto check = [&](bool ok, const char* message) { if (!ok) { ++failures; std::cerr << message << '\n'; } };
    using bigtext::WidgetBounds;
    auto state = RE::GFxValue::Make(RE::GFxValue::Kind::Object);
    const WidgetBounds normal{-200, -150, 200, 0}, wide{-260, -150, 260, 0}, pulse{-210, -160, 210, 0};
    auto width = [](const WidgetBounds& b) { return b.right - b.left; };

    // Held-down scrolling: a wide mid-update reading is used at first, then the
    // settled card replaces it once it holds still.
    check(width(bigtext::AdoptStableBounds(state, wide, "bowl")) == 520, "first reading is used at once");
    for (int tick = 0; tick < 7; ++tick) bigtext::AdoptStableBounds(state, normal, "bowl");
    check(width(bigtext::AdoptStableBounds(state, normal, "bowl")) == 400, "settled card size replaces the transient one");

    // Looping animation inside the card: once settled, the size stays put.
    for (int tick = 0; tick < 200; ++tick) {
        const auto& sample = (tick / 10) % 2 ? pulse : normal;
        check(width(bigtext::AdoptStableBounds(state, sample, "bowl")) == 400, "card never pulses with its own animation");
    }

    // A different item settles to its own size.
    for (int tick = 0; tick < 3; ++tick) bigtext::AdoptStableBounds(state, wide, "sword");
    check(width(bigtext::AdoptStableBounds(state, wide, "sword")) == 400, "new item waits until its bounds settle");
    for (int tick = 0; tick < 8; ++tick) bigtext::AdoptStableBounds(state, wide, "sword");
    check(width(bigtext::AdoptStableBounds(state, wide, "sword")) == 520, "new item adopts its settled size");
    return failures ? 1 : 0;
}
