#pragma once
#include "CenteredListSizing.h"
#include <algorithm>
#include <cmath>
#include <optional>

namespace readable {
// AS2 TextField has no getBounds/localToGlobal methods. Its rectangle is in
// the containing row's coordinates; only MovieClip performs the conversion.
template<class Value, class Movie>
std::optional<CenteredListBounds> ListTextBounds(Value& field, Value& row, Value& list, Movie* movie)
{
    auto number = [](Value& object, const char* key) -> std::optional<double> {
        Value value;
        if (!object.GetMember(key, &value) || !value.IsNumber() || !std::isfinite(value.GetNumber())) return {};
        return value.GetNumber();
    };
    const auto x = number(field, "_x"), y = number(field, "_y");
    const auto width = number(field, "_width"), height = number(field, "_height");
    if (!movie || !x || !y || !width || !height || *width <= 0 || *height <= 0) return {};
    std::optional<CenteredListBounds> bounds;
    for (unsigned corner = 0; corner < 4; ++corner) {
        Value point;
        movie->CreateObject(&point);
        if (!point.SetMember("x", Value(*x + ((corner & 1) ? *width : 0))) ||
            !point.SetMember("y", Value(*y + ((corner & 2) ? *height : 0))) ||
            !row.Invoke("localToGlobal", nullptr, &point, 1) ||
            !list.Invoke("globalToLocal", nullptr, &point, 1)) return {};
        const auto px = number(point, "x"), py = number(point, "y");
        if (!px || !py) return {};
        if (!bounds) bounds = CenteredListBounds{*px, *py, *px, *py};
        else {
            bounds->left = (std::min)(bounds->left, *px); bounds->right = (std::max)(bounds->right, *px);
            bounds->top = (std::min)(bounds->top, *py); bounds->bottom = (std::max)(bounds->bottom, *py);
        }
    }
    return bounds;
}
}
