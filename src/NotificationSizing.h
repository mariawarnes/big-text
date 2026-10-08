#pragma once
#include <algorithm>
#include <cmath>

namespace readable {
// AnimatedLetter computes Start = -sum(letter advances) / 2 - EndPosition
// before creating any duplicate clips. This is the complete line width even
// while only the first character is visible; animated bounds are not an input.
inline double AnnouncementWidth(double start, double endPosition)
{
    const double width = -2 * (start + endPosition);
    return std::isfinite(width) && width > 0 ? width : 0;
}

inline double FitAnnouncementScale(double requested, double lineWidth,
    double nativeScreenScale, double availableWidth)
{
    if (!std::isfinite(requested)) return 1;
    requested = std::clamp(requested, 1.0, 2.5);
    if (!std::isfinite(lineWidth) || lineWidth <= 0 ||
        !std::isfinite(nativeScreenScale) || nativeScreenScale <= 0 ||
        !std::isfinite(availableWidth) || availableWidth <= 0) return requested;
    // Native advances subtract five pixels per letter. Leave room for the
    // outside glyph's overhang and shadow, which are not part of those advances.
    const double footprint = (lineWidth + 32) * nativeScreenScale;
    return std::clamp(availableWidth / footprint, 1.0, requested);
}
}
