#pragma once
#include <RE/Skyrim.h>

namespace readable {
// Returns true for a recognized SkyUI tabular list; its children must not also
// receive transform scaling. Non-list UI continues through the regular walker.
bool ResizeSkyUIList(RE::GFxValue& list, RE::GFxMovie* movie, double factor);
}
