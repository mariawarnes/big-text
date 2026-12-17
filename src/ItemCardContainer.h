#pragma once
#include <algorithm>
#include <vector>

namespace bigtext {
// Native FadeInCard/FadeOutCard animate this card from its parent timeline.
// Resize the stable fade holder, never the animated card instance itself.
template<class Value>
bool ItemCardContainer(Value& card, Value& holder, Value& parent)
{
    return card.HasMember("FadeInCard") && card.HasMember("FadeOutCard") &&
        card.GetMember("_parent", &holder) && holder.IsDisplayObject() &&
        holder.GetMember("_parent", &parent) && parent.IsDisplayObject();
}
// Claim the card and its fade holder as one opaque unit. The holder transform
// already scales everything inside, so the text pass must not enter it, and
// its members are never enumerated. ItemCard keeps script references such as
// QuantitySlider_mc, SliderValueText, ButtonRect_mc and PrevFocus. Once the
// card leaves its "Quantity" frame (after selling, dropping or storing part
// of a stack) those can name clips the timeline has removed. Enumerating them
// crashes inside native member conversion, as with the 0.2.15 fast-travel crash.
template<class Value>
void ClaimItemCard(const Value& card, const Value& holder, std::vector<Value>& visited)
{
    for (const Value* value : {&holder, &card})
        if (std::find(visited.begin(), visited.end(), *value) == visited.end()) visited.push_back(*value);
}
}
