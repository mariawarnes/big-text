#pragma once
#include <cmath>
#include <optional>
#include <string>

namespace bigtext {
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

// Debounce a measurement that is taken every tick. The first sample is used at
// once. When `key` (what is shown) changes, the next sample that stays the same
// for `ticks` readings is adopted and then kept until the key changes again, so
// transient (mid-update) and looping animated bounds never move the widget.
template <class Value>
WidgetBounds AdoptStableBounds(Value& state, WidgetBounds sample, const std::string& key, unsigned ticks = 8)
{
    auto number = [&](const char* key) -> std::optional<double> {
        Value value;
        if (!state.GetMember(key, &value) || !value.IsNumber() || !std::isfinite(value.GetNumber())) return {};
        return value.GetNumber();
    };
    auto store = [&](const char* prefix, const WidgetBounds& b) {
        const std::string p(prefix);
        state.SetMember((p + "Left").c_str(), Value(b.left)); state.SetMember((p + "Top").c_str(), Value(b.top));
        state.SetMember((p + "Right").c_str(), Value(b.right)); state.SetMember((p + "Bottom").c_str(), Value(b.bottom));
    };
    auto load = [&](const char* prefix) -> std::optional<WidgetBounds> {
        const std::string p(prefix);
        auto l = number((p + "Left").c_str()), t = number((p + "Top").c_str());
        auto r = number((p + "Right").c_str()), b = number((p + "Bottom").c_str());
        if (!l || !t || !r || !b) return {};
        return WidgetBounds{*l, *t, *r, *b};
    };
    auto same = [](const WidgetBounds& a, const WidgetBounds& b) {
        return std::abs(a.left - b.left) < .5 && std::abs(a.top - b.top) < .5 &&
            std::abs(a.right - b.right) < .5 && std::abs(a.bottom - b.bottom) < .5;
    };
    Value lastKey;
    if (!state.GetMember("stableKey", &lastKey) || !lastKey.IsString() || key != lastKey.GetString()) {
        state.SetMember("stableKey", Value(key.c_str()));
        state.SetMember("stableLocked", Value(false));
        state.SetMember("candidateTicks", Value(0.0));
    }
    Value locked;
    const auto active = load("stable");
    if (active && state.GetMember("stableLocked", &locked) && locked.IsBool() && locked.GetBool()) return *active;
    if (!active) { store("stable", sample); store("candidate", sample); state.SetMember("candidateTicks", Value(0.0)); return sample; }
    const auto candidate = load("candidate");
    double count = number("candidateTicks").value_or(0);
    if (candidate && same(*candidate, sample)) ++count;
    else { store("candidate", sample); count = 1; }
    state.SetMember("candidateTicks", Value(count));
    if (count >= ticks) {
        store("stable", sample);
        state.SetMember("stableLocked", Value(true));
        return sample;
    }
    return *active;
}
}
