#pragma once
#include <RE/Skyrim.h>
#include <vector>

namespace readable {
// Owns vanilla centred vertical lists, including their native row art and hit
// regions. Does not edit selection, scroll positions, or native callbacks.
// Claims recognizable lists while their renderers initialize. Native lists with
// a border retain its vertical viewport; legacy lists have no guessed clipping.
bool ResizeCenteredList(RE::GFxValue& list, RE::GFxMovie* movie, double factor,
    std::vector<RE::GFxValue>& visited);
void PrepareDialogueList(RE::GFxValue& menu, RE::GFxMovie* movie, double factor,
    std::vector<RE::GFxValue>& visited);
}
