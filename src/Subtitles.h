#pragma once
#include <array>
#include <vector>

namespace readable {
// These are the subtitle members used by Skyrim's HUDMenu and DialogueMenu.
// Probe directly: an ActionScript property need not be enumerable.
// Value is GFxValue in-game, with a small fake used by engine-free tests.
template <class Value, class Callback>
void ForEachSubtitle(const Value& owner, Callback&& callback)
{
    std::array<Value, 2> fields;
    owner.GetMember("SubtitleText", &fields[0]);
    Value holder;
    if (owner.GetMember("SubtitleTextHolder", &holder) && holder.IsDisplayObject())
        holder.GetMember("textField", &fields[1]);
    for (std::size_t i = 0; i < fields.size(); ++i) {
        if (!fields[i].IsDisplayObject()) continue;
        if (i == 1 && fields[i] == fields[0]) continue;
        callback(fields[i]);
    }
}
}
