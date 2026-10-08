#pragma once
#include <cmath>
#include <optional>

namespace RE { class GFxValue; class GFxMovie; }

namespace readable {
namespace button_detail {
template<class Value>
std::optional<double> Number(Value& value, const char* key)
{
    Value result;
    if (!value.GetMember(key, &result) || !result.IsNumber() || !std::isfinite(result.GetNumber())) return {};
    return result.GetNumber();
}

template<class Value>
bool RememberNativeY(Value& button, Value& art, Value& state)
{
    if (Number(state, "nativeY")) return true;
    const auto y = Number(art, "_y");
    if (!y) return false;
    double nativeY = *y;
    Value widget;
    if (button.GetMember("__readableWidget", &widget) && widget.IsObject()) {
        const auto current = Number(button, "_yscale"), authored = Number(widget, "_yscale");
        if (!current || !authored || std::abs(*current) < .01 || std::abs(*authored) < .01) return false;
        const double applied = std::abs(*current / *authored);
        if (std::abs(applied - 1) > .0001) {
            const auto height = Number(art, "_height");
            if (!height || *height <= 0) return false;
            // RefreshArt used (scaled button height - local glyph height) / 2.
            // Invert that equation before saving the original glyph position.
            // A surrounding row transform does not affect button._yscale.
            nativeY = (*y + *height / 2) / applied - *height / 2;
        }
    }
    return std::isfinite(nativeY) && state.SetMember("nativeY", Value(nativeY));
}
}

// All measurements are in the button's local coordinates, independent of its
// own scale and any enclosing footer scale. State belongs to the current live
// artwork, so a platform switch cannot reuse the preceding glyph's baseline.
template<class Value>
bool AlignButtonArtGeometry(Value& button, Value& field, Value& art, Value& state, double factor)
{
    using button_detail::Number;
    if (!std::isfinite(factor) || factor < 1) return false;
    // Capture even on reset: a platform can switch while enlarged immediately
    // before F8, without ever receiving an alignment tick at the larger factor.
    if (!button_detail::RememberNativeY(button, art, state)) return false;
    if (factor == 1) {
        const auto originalY = Number(state, "nativeY");
        return !originalY || art.SetMember("_y", Value(*originalY));
    }
    const auto artY = Number(art, "_y"), fieldY = Number(field, "_y"), fieldScale = Number(field, "_yscale");
    if (!artY || !fieldY || !fieldScale || *fieldScale <= 0) return false;
    Value metrics, bounds;
    const Value firstLine(0.0);
    if (!field.Invoke("getLineMetrics", &metrics, &firstLine, 1) || !metrics.IsObject() ||
        !art.Invoke("getBounds", &bounds, &button, 1) || !bounds.IsObject()) return false;
    const auto ascent = Number(metrics, "ascent"), descent = Number(metrics, "descent");
    const auto top = Number(bounds, "yMin"), bottom = Number(bounds, "yMax");
    if (!ascent || !descent || !top || !bottom || *ascent <= 0 || *descent < 0 || *bottom <= *top) return false;
    // Flash text has a two-unit internal gutter. Use the text's line metrics,
    // not button._height: RefreshArt measures that height after the parent may
    // already have been enlarged, which displaces the icon below the label.
    const double textCentre = *fieldY + (2 + (*ascent + *descent) / 2) * *fieldScale / 100;
    const double alignedY = *artY + textCentre - (*top + *bottom) / 2;
    if (!std::isfinite(alignedY)) return false;
    return art.SetMember("_y", Value(alignedY));
}

// Call before scaling or claiming a CrossPlatformButtons group. Does not
// recreate glyphs, install callbacks, or touch click handlers/hit regions.
void AlignButtonArt(RE::GFxValue& button, RE::GFxMovie* movie, double factor);
}
