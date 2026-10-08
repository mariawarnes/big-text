#pragma once

namespace readable {
// Native FadeInCard/FadeOutCard animate this card from its parent timeline.
// Resize the stable fade holder, never the animated card instance itself.
template<class Value>
bool ItemCardContainer(Value& card, Value& holder, Value& parent)
{
    return card.HasMember("FadeInCard") && card.HasMember("FadeOutCard") &&
        card.GetMember("_parent", &holder) && holder.IsDisplayObject() &&
        holder.GetMember("_parent", &parent) && parent.IsDisplayObject();
}
}
