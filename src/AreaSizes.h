#pragma once
#include "Scale.h"
#include <array>
#include <cctype>

namespace bigtext {
enum class TextArea : unsigned {
    HUD, Dialogue, Inventory, Magic, Barter, Container, Journal, Books, Other,
    Map, Skills, MainMenu, MessageBoxes, Subtitles, SkyUI, Console, Count
};
constexpr unsigned AreaIndex(TextArea area) { return static_cast<unsigned>(area); }
inline constexpr std::array AreaNames{"HUD", "Dialogue", "Inventory", "Magic", "Barter", "Container", "Journal", "Books", "Other",
    "Map", "Skills", "MainMenu", "MessageBoxes", "Subtitles", "SkyUI", "Console"};
using AreaSizes = std::array<double, AreaIndex(TextArea::Count)>;

inline TextArea MovieArea(std::string url)
{
    std::transform(url.begin(), url.end(), url.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    const auto slash = url.find_last_of("/\\");
    auto name = slash == std::string::npos ? url : url.substr(slash + 1);
    // Skyrim reports Quest_Journal.swf URL-encoded as Quest%5FJournal.swf.
    for (auto at = name.find("%5f"); at != std::string::npos; at = name.find("%5f", at)) name.replace(at, 3, "_");
    if (name == "hudmenu.swf") return TextArea::HUD;
    if (name == "dialoguemenu.swf") return TextArea::Dialogue;
    if (name == "inventorymenu.swf") return TextArea::Inventory;
    if (name == "magicmenu.swf") return TextArea::Magic;
    if (name == "bartermenu.swf") return TextArea::Barter;
    if (name == "containermenu.swf") return TextArea::Container;
    if (name == "journal.swf" || name == "quest_journal.swf" || name == "journalmenu.swf") return TextArea::Journal;
    if (name == "book.swf" || name == "bookmenu.swf") return TextArea::Books;
    if (name == "map.swf" || name == "mapmenu.swf") return TextArea::Map;
    if (name == "statsmenu.swf") return TextArea::Skills;
    if (name == "startmenu.swf" || name == "mainmenu.swf") return TextArea::MainMenu;
    if (name == "console.swf" || name == "consolenativeui.swf") return TextArea::Console;
    if (name == "messagebox.swf" || name == "messageboxmenu.swf") return TextArea::MessageBoxes;
    return TextArea::Other;
}
// Explicit percentages are independent of General.Scale and legacy multipliers.
// Zero inherits the old behavior. F8 restores every area, including overrides.
inline double AreaScale(bool enabled, double global, double legacyMultiplier, double percent)
{
    if (!enabled) return 1;
    if (std::isfinite(percent) && percent > 0) return std::clamp(percent / 100, 1.0, 2.5);
    return EffectiveScale(true, global, legacyMultiplier);
}
template<class Value>
bool IsSkyUIMenu(const Value& node)
{
    Value lists, list, layout, columns;
    return node.GetMember("inventoryLists", &lists) && lists.IsObject() &&
        lists.GetMember("itemList", &list) && list.IsObject() &&
        list.GetMember("layout", &layout) && layout.IsObject() &&
        layout.GetMember("columnLayoutData", &columns) && columns.IsArray();
}
}
