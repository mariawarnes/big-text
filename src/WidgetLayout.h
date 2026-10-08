#pragma once
#include <RE/Skyrim.h>
#include <vector>
#include "Scale.h"
namespace readable {

void ResizeWidgets(RE::GFxValue& node, RE::GFxMovie* movie, double factor, std::vector<RE::GFxValue>& visited);
void ResizeMapFooter(RE::GFxValue& node, RE::GFxMovie* movie, double factor);
}

