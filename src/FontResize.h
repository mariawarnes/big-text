#pragma once
#include <RE/Skyrim.h>

namespace bigtext {
// Returns true only after setTextFormat size writes read back successfully.
// resizeBounds=false changes only the glyph sizes; the field keeps its own
// autosize and height, as the book pagination source requires.
bool ResizeTextFonts(RE::GFxValue& field, RE::GFxValue& state, RE::GFxMovie* movie, double factor, bool resizeBounds = true);
}
