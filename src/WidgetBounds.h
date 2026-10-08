#pragma once
#include <cmath>
#include <optional>

namespace readable {
struct WidgetBounds {
    double left, top, right, bottom;
};

// Bounds are an input to placement, not an output to measure again on the next
// timer tick. Timeline changes (e.g. weapons -> apparel) invalidate the cache.
// Restore the authored transform before measuring a new frame so Scaleform's
// coordinate conversion cannot feed our last translation back into the anchor.
template <class Value, class Restore>
std::optional<WidgetBounds> RememberWidgetBounds(Value& clip, Value& state, Restore restore)
{
    auto number = [](Value& object, const char* key) -> std::optional<double> {
        Value value;
        if (!object.GetMember(key, &value) || !value.IsNumber() || !std::isfinite(value.GetNumber())) return {};
        return value.GetNumber();
    };
    const double frame = number(clip, "_currentframe").value_or(0);
    const auto previousFrame = number(state, "boundsFrame");
    if (previousFrame && *previousFrame == frame) {
        auto left = number(state, "boundsLeft"), top = number(state, "boundsTop");
        auto right = number(state, "boundsRight"), bottom = number(state, "boundsBottom");
        if (left && top && right && bottom) return WidgetBounds{*left, *top, *right, *bottom};
    }
    restore();
    Value measured;
    if (!clip.Invoke("getBounds", &measured, &clip, 1) || !measured.IsObject()) return {};
    auto left = number(measured, "xMin"), top = number(measured, "yMin");
    auto right = number(measured, "xMax"), bottom = number(measured, "yMax");
    // Empty frames occur before the first item is populated. Retry on the next
    // tick without allowing that empty geometry to become the permanent anchor.
    if (!left || !top || !right || !bottom || *right - *left <= 0.01 || *bottom - *top <= 0.01) return {};
    if (!state.SetMember("boundsLeft", Value(*left)) || !state.SetMember("boundsTop", Value(*top)) ||
        !state.SetMember("boundsRight", Value(*right)) || !state.SetMember("boundsBottom", Value(*bottom)) ||
        !state.SetMember("boundsFrame", Value(frame))) return {};
    return WidgetBounds{*left, *top, *right, *bottom};
}
}
