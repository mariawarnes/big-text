#pragma once
#include <algorithm>
namespace readable {
inline double QuestWheelDelta(unsigned button)
{
    return button == 8 ? 1.0 : button == 9 ? -1.0 : 0.0;
}
template <class Value>
bool QuestEntries(Value& list, Value& entries)
{
    if (list.GetMember("entryList", &entries) && entries.IsArray()) return true;
    return list.GetMember("EntriesA", &entries) && entries.IsArray();
}
inline double ScrollOffset(double offset, double content, double viewport)
{
    return std::clamp(offset, 0.0, (std::max)(0.0, content - viewport));
}
inline double ScrollThumbHeight(double content, double viewport)
{
    return (std::min)(viewport, (std::max)(24.0, viewport * viewport / (std::max)(content, viewport)));
}
inline double RevealRow(double offset, double rowTop, double rowBottom, double viewportTop, double viewportBottom)
{
    if (rowBottom - offset > viewportBottom) offset = rowBottom - viewportBottom;
    if (rowTop - offset < viewportTop) offset = rowTop - viewportTop;
    return offset;
}
}
