#pragma once
#include <RE/Skyrim.h>

namespace bigtext {
// Scales the book's pagination source and, when the size changed, restarts the
// book's own pagination so enlarged text flows onto additional pages.
// Returns true when the node is a book menu (and so needs no generic traversal).
bool PrepareBook(RE::GFxValue& node, RE::GFxMovie* movie, double factor);
}
