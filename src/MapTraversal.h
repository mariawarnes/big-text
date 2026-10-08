#pragma once
#include <algorithm>
#include <cmath>
#include <string>

namespace readable {
// Do not enumerate arbitrary map members. Scaleform converts stale MovieClip
// handles before calling a GFxValue visitor and dereferences null in that step.
// Resolve only authored text paths and live display-list entries instead.
template<class Value, class Movie, class Resize, class Footer>
void VisitMapText(Movie& movie, Resize resize, Footer footer)
{
    auto text = [&](const std::string& path) {
        Value field;
        if (movie.GetVariable(&field, path.c_str()) && field.IsDisplayObject()) resize(field);
    };
    Value bottom;
    if (movie.GetVariable(&bottom, "_root.Bottom") && bottom.IsDisplayObject()) footer(bottom);
    for (const auto* base : {"_root", "_root.LocalMapFader.MapClip"}) {
        const std::string prefix(base);
        text(prefix + ".LocationTextClip.LocationText");
        text(prefix + ".ClearedText");
        const auto description = prefix + ".MarkerDescriptionHolder.Description";
        text(description + ".Title");
        Value lines;
        if (movie.GetVariable(&lines, (description + ".DescriptionList").c_str()) && lines.IsArray()) {
            for (unsigned i = 0; i < (std::min)(lines.GetArraySize(), 128u); ++i) {
                const auto line = description + ".LineItem" + std::to_string(i);
                text(line + ".Item");
                text(line + ".Value");
            }
        }
        Value container, end;
        if (!movie.GetVariable(&container, (prefix + ".MarkerClips").c_str()) || !container.IsDisplayObject() ||
            !container.Invoke("getNextHighestDepth", &end) || !end.IsNumber() || !std::isfinite(end.GetNumber())) continue;
        const auto count = static_cast<unsigned>(std::clamp(end.GetNumber(), 0.0, 4096.0));
        for (unsigned depth = 0; depth < count; ++depth) {
            Value marker, clip, field;
            const Value index(static_cast<double>(depth));
            if (container.Invoke("getInstanceAtDepth", &marker, &index, 1) && marker.IsDisplayObject() &&
                marker.GetMember("TextClip", &clip) && clip.IsDisplayObject() &&
                clip.GetMember("MarkerNameField", &field) && field.IsDisplayObject()) resize(field);
        }
    }
}
}
