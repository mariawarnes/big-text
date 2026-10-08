#pragma once
#include <RE/Skyrim.h>

namespace readable {
// Returns true only after setTextFormat size writes read back successfully.
bool ResizeTextFonts(RE::GFxValue& field, RE::GFxValue& state, RE::GFxMovie* movie, double factor);
}
