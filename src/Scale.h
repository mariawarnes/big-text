#pragma once
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <string>

namespace readable {
inline double FitWidgetScale(double requested, double width, double height, double availableWidth, double availableHeight)
{
    if (width <= 0 || height <= 0) return 1;
    return std::clamp((std::min)({requested, availableWidth / width, availableHeight / height}), 1.0, requested);
}
inline double AnchoredPosition(double position, double anchor, double factor)
{
    return anchor + (position - anchor) * factor;
}
inline double ParseNumber(const std::string& text, double fallback, double low, double high)
{
    char* end = nullptr;
    const double value = std::strtod(text.c_str(), &end);
    if (end == text.c_str() || !std::isfinite(value)) return fallback;
    while (*end == ' ' || *end == '\t') ++end;
    if (*end != '\0') return fallback;
    return std::clamp(value, low, high);
}
inline double EffectiveScale(bool enabled, double global, double menu)
{
    return enabled && menu > 0 ? std::clamp(global * menu, 1.0, 2.5) : 1.0;
}
inline void AdjustScale(bool& enabled, double& scale, double step, bool larger)
{
    // F8 shows 100% while retaining a value for toggling back. An adjustment
    // starts a new selection from the displayed 100%, not that hidden value.
    scale = std::clamp((enabled ? scale : 1.0) + (larger ? step : -step), 1.0, 2.5);
    if (scale > 1.0) enabled = true;
}
// A UI animation may change a field's transform. Adopt that new baseline;
// never multiply our own previous output a second time.
inline double Baseline(double current, double original, double last)
{
    return std::abs(current - last) < 0.01 ? original : current;
}
}
