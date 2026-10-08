#pragma once

namespace readable {
// CLIK's scaled constraints cancel a parent scale on every hover transition.
// These three fixed journal titles do not need that compensating layout. Keep
// native radio-button states and events, and restore constraints on reset.
template<class Value>
void JournalTabConstraints(Value& tab, Value& field, double factor)
{
    Value constraints, detached;
    if (!tab.GetMember("constraints", &constraints) || !constraints.IsObject()) return;
    const bool owned = field.GetMember("__readableTabDetached", &detached) && detached.IsBool() && detached.GetBool();
    if (factor > 1) {
        if (constraints.Invoke("removeElement", nullptr, &field, 1))
            field.SetMember("__readableTabDetached", Value(true));
    } else if (owned) {
        const Value args[]{field, Value(15)}; // gfx.utils.Constraints.ALL
        if (constraints.Invoke("addElement", nullptr, args, 2))
            field.SetMember("__readableTabDetached", Value(false));
    }
}
}
