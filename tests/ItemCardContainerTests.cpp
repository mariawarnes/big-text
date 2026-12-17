#include <RE/Skyrim.h>
#include "ItemCardContainer.h"
#include <algorithm>
#include <iostream>
#include <vector>

int main()
{
    using V = RE::GFxValue;
    auto menu = V::Make(V::Kind::Clip), wrapper = V::Make(V::Kind::Clip), card = V::Make(V::Kind::Clip);
    wrapper.SetMember("_parent", menu); card.SetMember("_parent", wrapper);
    card.SetMember("FadeInCard", V("native fade")); card.SetMember("FadeOutCard", V("native fade"));
    V target, parent;
    if (!bigtext::ItemCardContainer(card, target, parent) || !(target == wrapper) || !(parent == menu)) return 1;
    // Model the native fade's shared matrix/colour override rule: it can update
    // the card only while no script transform has been assigned to that card.
    for (double factor : {1.25, 2.5, 1.0, 1.75}) {
        V::DisplayInfo transform; transform.SetScale(100 * factor, 100 * factor);
        target.SetDisplayInfo(transform);
        for (double alpha : {100.0, 50.0, 0.0, 50.0, 100.0}) {
            if (card.node->transformWrites != 0) { std::cerr << "Animated card transform overridden\n"; return 1; }
            card.SetMember("_alpha", V(alpha));
            if (RE::TestNumber(card, "_alpha") != alpha) return 1;
        }
    }
    if (RE::TestNumber(card, "_xscale") != 100 || wrapper.node->transformWrites != 4) return 1;
    // Selling part of a stack leaves the card's "Quantity" frame while script
    // members still name removed clips. Claiming must never enumerate them:
    // this test double has no VisitMembers, so any enumeration fails to build.
    auto removedSlider = V::Make(V::Kind::Clip);
    card.SetMember("QuantitySlider_mc", removedSlider);
    card.SetMember("PrevFocus", removedSlider);
    std::vector<V> visited;
    for (int pass = 0; pass < 3; ++pass) bigtext::ClaimItemCard(card, target, visited);
    if (visited.size() != 2 || !(visited[0] == wrapper) || !(visited[1] == card)) {
        std::cerr << "Item card was not claimed exactly once as an opaque unit\n"; return 1;
    }
    if (std::find(visited.begin(), visited.end(), removedSlider) != visited.end()) return 1;
    auto unsupported = V::Make(V::Kind::Clip);
    if (bigtext::ItemCardContainer(unsupported, target, parent)) return 1;
    return 0;
}
