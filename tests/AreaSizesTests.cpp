#include "AreaSizes.h"
#include <iostream>
#include <map>

struct Value {
    std::map<std::string, Value> members;
    bool array = false;
    bool IsObject() const { return !members.empty() || array; }
    bool IsArray() const { return array; }
    bool GetMember(const char* name, Value* out) const {
        const auto it = members.find(name);
        if (it == members.end()) return false;
        *out = it->second; return true;
    }
};
int main()
{
    using namespace bigtext;
    int failures = 0;
    auto check = [&](bool ok, const char* name) { if (!ok) { ++failures; std::cerr << name << '\n'; } };
    check(MovieArea("Interface/Book.swf") == TextArea::Books, "book area");
    check(MovieArea("INTERFACE\\BOOKMENU.SWF") == TextArea::Books, "case/path normalization");
    check(MovieArea("Interface/StartMenu.swf") == TextArea::MainMenu, "title screen area");
    check(MovieArea("Interface/MessageBox.swf") == TextArea::MessageBoxes, "confirmation area");
    check(MovieArea("Interface/StatsMenu.swf") == TextArea::Skills, "skills area");
    check(MovieArea("Interface/Quest_Journal.swf") == TextArea::Journal, "journal compatibility");
    check(MovieArea("Interface/Console.swf") == TextArea::Console, "console dedicated area");
    check(MovieArea("Interface/Map.swf") == TextArea::Map, "map dedicated path");
    check(AreaScale(true, 1.25, 1.2, 0) == 1.5, "legacy multiplier inheritance");
    check(AreaScale(true, 1.25, 0, 175) == 1.75, "absolute override beats legacy disabled area");
    check(AreaScale(true, 2, 1, 150) == 1.5, "per-area size independent of global");
    check(AreaScale(true, 2, 1, 100) == 1, "100 means original size");
    check(AreaScale(false, 2, 1, 175) == 1, "F8 restores overridden areas");
    check(AreaScale(true, 1.25, 0, 0) == 1, "old zero multiplier retained");
    Value sky, vanilla;
    sky.members["inventoryLists"].members["itemList"].members["layout"].members["columnLayoutData"].array = true;
    vanilla.members["InventoryLists_mc"].members["ItemsList"] = {};
    check(MovieArea("Interface/Quest%5FJournal.swf") == TextArea::Journal, "URL-encoded journal movie uses the Journal size");
    check(IsSkyUIMenu(sky), "detect entire SkyUI item menu");
    check(!IsSkyUIMenu(vanilla), "do not override vanilla inventory with SkyUI setting");
    return failures ? 1 : 0;
}
