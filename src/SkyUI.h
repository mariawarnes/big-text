#pragma once
#include <algorithm>
#include <cmath>

namespace readable {
inline unsigned SkyUIVisibleRows(double listHeight, double rowHeight)
{
    if (!std::isfinite(listHeight) || !std::isfinite(rowHeight) || listHeight <= 0 || rowHeight <= 0) return 0;
    return static_cast<unsigned>(std::clamp(std::floor(listHeight / rowHeight + .05), 1.0, 4096.0));
}
}
