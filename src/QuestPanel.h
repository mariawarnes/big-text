#pragma once
#include <RE/Skyrim.h>
namespace readable {
bool PrepareQuestPanel(RE::GFxValue& node, RE::GFxMovie* movie, double factor);
void FinishQuestPanel(RE::GFxValue& node, RE::GFxMovie* movie, double factor);
}
