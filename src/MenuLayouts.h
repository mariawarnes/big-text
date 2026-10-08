#pragma once
#include <RE/Skyrim.h>
#include <vector>

namespace readable {
// Dedicated message-box route. The caller must return afterwards, even when a
// replacement SWF does not expose a supported panel; never enumerate its members.
bool ResizeMessageBox(RE::GFxMovie* movie, double factor);

// Run before the generic text pass. Returns true for a wholly-owned subtree.
bool PrepareMainMenu(RE::GFxValue& node, RE::GFxMovie* movie, double factor,
    std::vector<RE::GFxValue>& visited);
}
