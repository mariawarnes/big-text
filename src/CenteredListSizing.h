#pragma once
#include <algorithm>
#include <cmath>

namespace bigtext {
struct CenteredListTransform {
    double x, y, xScale, yScale;
};

struct CenteredListBounds {
    double left, top, right, bottom;
};

// The viewport stays fixed in the parent's native coordinates on both axes.
// Earlier builds let the horizontal bounds grow with the list, which carried
// long names and divider art across the neighbouring column (1.0.1 report).
inline CenteredListBounds CenteredListMask(CenteredListBounds authored, double anchorX, double anchorY, double factor)
{
    return {anchorX + (authored.left - anchorX) / factor, anchorY + (authored.top - anchorY) / factor,
        anchorX + (authored.right - anchorX) / factor, anchorY + (authored.bottom - anchorY) / factor};
}

struct ListSpan {
    double left, right;
};

// A row label's native horizontal extent (list coordinates) narrowed to the part
// of the column that stays visible once the list is enlarged. The label keeps
// its native alignment inside the narrower box and its native "shrink" auto-size
// reduces only names that would otherwise cross the column edge.
inline ListSpan FitListLabel(ListSpan native, ListSpan visibleColumn)
{
    const ListSpan fitted{(std::max)(native.left, visibleColumn.left), (std::min)(native.right, visibleColumn.right)};
    if (!(fitted.right - fitted.left > 1)) return native;
    return fitted;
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
