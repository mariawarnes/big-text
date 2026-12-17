#pragma once
#include <cmath>

namespace bigtext {
// World units for a screen offset at the 3D item's depth. The UI camera's
// frustum gives the view height per unit of depth (Gamebryo stores it at
// distance 1); visibleHeight is the movie's visible stage height.
inline double Item3DUnits(double stagePixels, double depth, double frustumHeight, double visibleHeight)
{
    if (!std::isfinite(stagePixels) || !(depth > 0) || !(frustumHeight > 0) || !(visibleHeight > 0)) return 0;
    return stagePixels * depth * frustumHeight / visibleHeight;
}

// Move the inventory 3D item preview by a stage-pixel offset from its native
// position (right and up positive). Zero restores the native position.
void SetItem3DOffset(double rightPixels, double upPixels, double visibleHeight);
}
