#pragma once
#include "Scale.h"
#include <string_view>

namespace readable {
// Keep horizontal anchors, but give larger glyphs vertical space. Fitting into
// the original HEIGHT cancels font magnification even for short labels (0.2.2).
// Wrapped text needs extra lines as well as taller lines.
inline double ExpandedTextHeight(double height, double factor, bool wrapped)
{
    return height * factor * (wrapped ? factor : 1.0);
}
template <class Value>
void ResizeBoundedText(Value& field, Value& state, double factor)
{
    Value current, original, last;
    Value height, wrap;
    double baseHeight = 0;
    if (field.GetMember("_height", &height) && height.IsNumber()) {
        baseHeight = height.GetNumber();
        if (state.GetMember("height", &original) && original.IsNumber() &&
            state.GetMember("lastHeight", &last) && last.IsNumber())
            baseHeight = Baseline(baseHeight, original.GetNumber(), last.GetNumber());
        state.SetMember("height", Value(baseHeight));
    }

    constexpr const char* properties[]{"autoSize", "verticalAutoSize", "textAutoSize"};
    constexpr const char* applied[]{"none", "none", "shrink"};
    Value preserve;
    const bool expandable = field.GetMember("__readableExpandable", &preserve) && preserve.IsBool() && preserve.GetBool();
    for (unsigned i = 0; i < 3; ++i) {
        if (!field.GetMember(properties[i], &current) || !current.IsString()) continue;
        const auto key = std::string("original_") + properties[i];
        const auto lastKey = std::string("last_") + properties[i];
        if (!state.GetMember(key.c_str(), &original) || !original.IsString() ||
            !state.GetMember(lastKey.c_str(), &last) || !last.IsString() ||
            std::string_view(current.GetString()) != last.GetString()) {
            original = current;
            state.SetMember(key.c_str(), original);
        }
        const Value next = factor == 1.0 ? original :
            expandable && i == 0 ? Value("left") :
            expandable && i == 2 ? Value("none") : Value(applied[i]);
        if (field.SetMember(properties[i], next)) state.SetMember(lastKey.c_str(), next);
    }
    if (baseHeight > 0 && std::isfinite(baseHeight)) {
        const bool wrapped = field.GetMember("wordWrap", &wrap) && wrap.IsBool() && wrap.GetBool();
        double expanded = ExpandedTextHeight(baseHeight, factor, wrapped);
        Value limit;
        if (factor > 1 && field.GetMember("__readableHeightLimit", &limit) && limit.IsNumber())
            expanded = (std::min)(expanded, (std::max)(baseHeight, limit.GetNumber()));
        if (field.SetMember("_height", Value(expanded)) && field.GetMember("_height", &height) && height.IsNumber())
            state.SetMember("lastHeight", height); // Scaleform also quantizes geometry.
    }

}
}


