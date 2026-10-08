#pragma once
#include <algorithm>
#include <cmath>

namespace readable {
// Keep a card centred on its native 3D preview, and stop its frame at the
// inventory divider / screen margin. Inputs are all in the card parent's space.
inline double FitCenteredPanel(double requested, double left, double right, double limitLeft, double limitRight)
{
    if (!std::isfinite(left) || !std::isfinite(right) || !std::isfinite(limitLeft) ||
        !std::isfinite(limitRight) || right <= left || limitRight <= limitLeft) return 1;
    const double centre = (left + right) / 2;
    const double halfWidth = (right - left) / 2;
    const double available = (std::min)(centre - limitLeft, limitRight - centre);
    return std::clamp(available / halfWidth, 1.0, (std::max)(1.0, requested));
}
}
