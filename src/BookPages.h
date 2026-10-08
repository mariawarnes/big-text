#pragma once
#include <cstdint>
namespace readable {
// Display-page clips live in BookPages, not reliably in enumerable display
// members. Never resize the hidden reference field used for pagination/cloning.
template <class Value, class Visit>
bool VisitBookPages(Value& node, Visit&& visit)
{
    Value pages, reference;
    if (!node.GetMember("BookPages", &pages) || !pages.IsArray() ||
        !node.GetMember("ReferenceTextField", &reference) || !reference.IsDisplayObject()) return false;
    for (std::uint32_t i = 0; i < pages.GetArraySize() && i < 4096; ++i) {
        Value page;
        if (pages.GetElement(i, &page) && page.IsDisplayObject()) visit(page);
    }
    return true;
}
}
