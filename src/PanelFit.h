#pragma once
#include <algorithm>
#include <cmath>

namespace bigtext {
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
struct PanelFit {
    double scale;   // applied scale
    double anchorX; // scaling anchor that places the panel inside the limits
};
// Like FitCenteredPanel, but the panel may slide off its native centre to use
// the whole span between the limits. A widened inventory item column pushed
// the left limit right and the centred card shrank (1.0.1-test5); sliding it
// toward the free space keeps it at the requested size wherever that fits.
inline PanelFit FitShiftedPanel(double requested, double left, double right, double limitLeft, double limitRight)
{
    const double centre = (left + right) / 2;
    if (!std::isfinite(requested) || !std::isfinite(left) || !std::isfinite(right) || !std::isfinite(limitLeft) ||
        !std::isfinite(limitRight) || right <= left || limitRight <= limitLeft) return {1, centre};
    const double width = right - left;
    const double scale = std::clamp((limitRight - limitLeft) / width, 1.0, (std::max)(1.0, requested));
    if (scale - 1 < 1e-6) return {1, centre};
    const double half = width * scale / 2;
    const double lowest = limitLeft + half, highest = limitRight - half;
    const double target = lowest <= highest ? std::clamp(centre, lowest, highest) : centre;
    // Anchor a so that a + (centre - a) * scale == target.
    return {scale, (target - centre * scale) / (1 - scale)};
}
// Scaling anchor along one axis that keeps the point at `align` (0 = low edge,
// .5 = centre) of [low, high] fixed where possible, then slides the scaled span
// inside [limitLow, limitHigh].
inline double PlacePanelAxis(double scale, double low, double high, double limitLow, double limitHigh, double align)
{
    const double size = high - low, pivot = low + align * size;
    if (!(scale - 1 > 1e-6) || !(size > 0)) return pivot;
    const double half = size * scale / 2;
    double centre = pivot + (.5 - align) * size * scale;
    if (std::isfinite(limitLow) && std::isfinite(limitHigh) && limitLow + half <= limitHigh - half)
        centre = std::clamp(centre, limitLow + half, limitHigh - half);
    return (centre - (low + high) / 2 * scale) / (1 - scale);
}
// Largest scale up to `requested` at which a span fits between its limits.
inline double FitPanelScale(double requested, double low, double high, double limitLow, double limitHigh)
{
    if (!std::isfinite(requested) || !(high > low)) return 1;
    if (!std::isfinite(limitLow) || !std::isfinite(limitHigh) || !(limitHigh > limitLow))
        return (std::max)(1.0, requested);
    return std::clamp((limitHigh - limitLow) / (high - low), 1.0, (std::max)(1.0, requested));
}
}
