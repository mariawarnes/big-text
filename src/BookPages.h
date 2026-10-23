#pragma once
#include <algorithm>
#include <cstdint>
namespace bigtext {
// Book.swf paginates by measuring the hidden ReferenceTextField, then copies
// its htmlText into each display page. Enlarging that reference before
// pagination makes the engine repaginate, so no text is clipped on a page.
template <class Value>
bool IsBookMenu(Value& node)
{
    Value pages, reference;
    return node.GetMember("BookPages", &pages) && pages.IsArray() &&
        node.GetMember("ReferenceTextField", &reference) && reference.IsDisplayObject();
}

// Legacy path (General.RepaginateBooks=0): enlarge the display pages only. The
// hidden reference field must stay untouched for pagination and cloning.
template <class Value, class Visit>
bool VisitBookPages(Value& node, Visit&& visit)
{
    Value pages;
    if (!IsBookMenu(node) || !node.GetMember("BookPages", &pages)) return false;
    for (std::uint32_t i = 0; i < pages.GetArraySize() && i < 4096; ++i) {
        Value page;
        if (pages.GetElement(i, &page) && page.IsDisplayObject()) visit(page);
    }
    return true;
}
}
