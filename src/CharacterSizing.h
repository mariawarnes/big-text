#pragma once
#include <algorithm>
#include <cmath>

namespace readable {
// A category strip grows about its native centre, which may be offset by the
// game's safe-zone setting. Both edges must stay inside the visible stage.
inline double FitCharacterStrip(double requested, double centre, double halfWidth,
    double visibleLeft, double visibleRight)
{
    if (!std::isfinite(halfWidth) || halfWidth <= 0 || visibleRight <= visibleLeft) return 1;
    const double room = (std::min)(centre - visibleLeft, visibleRight - centre);
    return std::clamp(room / halfWidth, 1.0, requested);
}

// Keep the slider where vanilla put it when possible; move it down only when
// the label has grown into the track. Native list packing uses the new bounds.
inline double CharacterTrackY(double originalTrackY, double labelBottom, double gap, double factor)
{
    return factor == 1 ? originalTrackY : (std::max)(originalTrackY, labelBottom + gap);
}
}
