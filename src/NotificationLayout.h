#pragma once
#include <RE/Skyrim.h>
#include <vector>

namespace readable {
// Call before generic widget/text processing. A true result means this node
// belongs to the native announcement animation and must not be walked further.
// The HUD root itself returns false after claiming its notification subtree.
bool PrepareNotification(RE::GFxValue& node, RE::GFxMovie* movie, double factor,
    std::vector<RE::GFxValue>& visited);
}
