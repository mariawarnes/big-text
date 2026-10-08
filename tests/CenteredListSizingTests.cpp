#include "CenteredListSizing.h"
#include <cmath>
#include <iostream>

int main()
{
    int failures = 0;
    auto check = [&](bool ok, const char* message) {
        if (!ok) { std::cerr << message << '\n'; ++failures; }
    };
    auto near = [](double a, double b) { return std::abs(a - b) < .00001; };
    const readable::CenteredListTransform native{34, 72, 80, 110};
    // These anchors cover left-aligned inventory, right-aligned categories and
    // a centred label. Geometry is expressed in the list's native coordinates.
    for (double anchorX : {0.0, 100.0, 200.0}) {
        for (double factor : {1.0, 1.2, 1.5, 2.5, 1.0}) {
            const auto scaled = readable::ScaleCenteredList(native, anchorX, 176, factor);
            check(near(scaled.x + anchorX * scaled.xScale / 100,
                native.x + anchorX * native.xScale / 100), "horizontal alignment remains at its native anchor");
            check(near(scaled.y + 176 * scaled.yScale / 100,
                native.y + 176 * native.yScale / 100), "centre renderer remains beside its fixed indicator");
            // Native children, borders and hit areas share the same transform;
            // the list's local heights / scroll capacity are never rewritten.
            const double textY = 165, iconY = 166, lowerRowY = 203;
            check(near((iconY - textY) * scaled.yScale / 100,
                (iconY - textY) * native.yScale / 100 * factor), "row icon scales with its native label offset");
            check(near((lowerRowY - textY) * scaled.yScale / 100,
                (lowerRowY - textY) * native.yScale / 100 * factor), "native row spacing scales uniformly");
            if (factor == 1) check(near(scaled.x, native.x) && near(scaled.y, native.y) &&
                near(scaled.xScale, native.xScale) && near(scaled.yScale, native.yScale), "reset restores native transform");
            auto current = scaled;
            for (unsigned i = 0; i < 10000; ++i) {
                const readable::CenteredListTransform base{
                    readable::NativeListValue(current.x + .02, native.x, scaled.x),
                    readable::NativeListValue(current.y - .02, native.y, scaled.y),
                    readable::NativeListValue(current.xScale, native.xScale, scaled.xScale),
                    readable::NativeListValue(current.yScale, native.yScale, scaled.yScale)};
                current = readable::ScaleCenteredList(base, anchorX, 176, factor);
            }
            check(near(current.x, scaled.x) && near(current.y, scaled.y) &&
                near(current.xScale, scaled.xScale), "idle refreshes and rounding never accumulate drift");
        }
    }
    check(readable::NativeListValue(40, 34, -12) == 40, "native animation can update a list position");
    check(readable::NativeListValue(90, 80, 200) == 90, "native scale change becomes the new baseline");
    const readable::CenteredListBounds authored{-12, 10, 212, 362};
    for (double scale : {65.0, 100.0, 140.0, -100.0}) {
        const readable::CenteredListTransform basis{34, 72, scale, scale};
        for (double factor : {1.0, 1.2, 2.0, 2.5, 1.0}) {
            const auto scaled = readable::ScaleCenteredList(basis, 200, 176, factor);
            const auto mask = readable::CenteredListMask(authored, 176, factor);
            check(near(scaled.y + mask.top * scaled.yScale / 100, basis.y + authored.top * scale / 100) &&
                near(scaled.y + mask.bottom * scaled.yScale / 100, basis.y + authored.bottom * scale / 100),
                "viewport top and bottom stay at native parent-space positions at every scale");
            check(near(mask.left, authored.left) && near(mask.right, authored.right) &&
                near((mask.right - mask.left) * std::abs(scaled.xScale) / 100,
                    (authored.right - authored.left) * std::abs(scale) / 100 * factor),
                "horizontal viewport enlarges with text instead of clipping names to their original width");
            check(mask.top <= 176 && mask.bottom >= 176, "fixed viewport retains the centred selection");
            if (factor == 1) check(near(mask.top, authored.top) && near(mask.bottom, authored.bottom),
                "reset has native viewport geometry before removing the owned mask");
            for (unsigned tick = 0; tick < 10000; ++tick) {
                const auto next = readable::CenteredListMask(authored, 176, factor);
                check(near(next.top, mask.top) && near(next.bottom, mask.bottom),
                    "idle mask refresh never reuses transformed output as a new baseline");
            }
        }
    }
    return failures ? 1 : 0;
}
