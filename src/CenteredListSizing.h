#pragma once
#include <cmath>

namespace readable {
struct CenteredListTransform {
    double x, y, xScale, yScale;
};

struct CenteredListBounds {
    double left, top, right, bottom;
};

// Only the vertical viewport stays fixed in the parent's native coordinates.
// Horizontal bounds scale with the list, retaining room for enlarged names.
inline CenteredListBounds CenteredListMask(CenteredListBounds authored, double anchorY, double factor)
{
    return {authored.left, anchorY + (authored.top - anchorY) / factor,
        authored.right, anchorY + (authored.bottom - anchorY) / factor};
}

// The centre renderer stays beside its native indicator while the list's
// children retain the exact geometry used by UpdateList and hit testing.
inline CenteredListTransform ScaleCenteredList(CenteredListTransform native,
    double anchorX, double anchorY, double factor)
{
    return {
        native.x + anchorX * native.xScale / 100 * (1 - factor),
        native.y + anchorY * native.yScale / 100 * (1 - factor),
        native.xScale * factor, native.yScale * factor
    };
}

// Scaleform quantizes display transforms. Only adopt an externally changed
// transform, never the previous scaled output, as a new native baseline.
inline double NativeListValue(double current, double original, double previous)
{
    return std::abs(current - previous) <= .06 ? original : current;
}
}
