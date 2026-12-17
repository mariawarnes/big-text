#pragma once
#include <RE/Skyrim.h>
#include <cmath>

namespace bigtext {
// HUDMenu's Messages class (top-left notifications such as "Big Text: 140%")
// pushes older lines down 2px per frame for Messages.Y_SPACING frames, so the
// line pitch is fixed at 2 * Y_SPACING. Enlarged lines are taller than that and
// overlapped (1.0.1-test5). Scale the class constant with the text; the
// native value is kept on the class and restored at 100%.
inline bool ScaleMessageSpacing(RE::GFxValue& messagesClass, double factor)
{
    if (!messagesClass.IsObject() && !messagesClass.IsDisplayObject()) return false;
    RE::GFxValue native, current;
    if (!messagesClass.GetMember("__bigTextYSpacing", &native) || !native.IsNumber()) {
        if (!messagesClass.GetMember("Y_SPACING", &current) || !current.IsNumber() ||
            !std::isfinite(current.GetNumber()) || current.GetNumber() <= 0) return false;
        native = current;
        if (!messagesClass.SetMember("__bigTextYSpacing", native)) return false;
    }
    if (!std::isfinite(factor) || factor < 1) factor = 1;
    const double target = std::round(native.GetNumber() * factor);
    if (!messagesClass.GetMember("Y_SPACING", &current) || !current.IsNumber() || current.GetNumber() != target)
        messagesClass.SetMember("Y_SPACING", RE::GFxValue(target));
    return true;
}
}
