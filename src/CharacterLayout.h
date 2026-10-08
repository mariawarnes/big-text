#pragma once
#include <RE/Skyrim.h>
#include <vector>

namespace readable {
// Recognizes the vanilla character-creation hierarchy before generic text
// resizing. Claims the category strip and slider-list fields it owns.
bool PrepareCharacterMenu(RE::GFxValue& node, RE::GFxMovie* movie, double factor,
    std::vector<RE::GFxValue>& visited);
}
