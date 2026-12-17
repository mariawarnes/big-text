#include "MenuLayouts.h"
#include <cmath>
#include <iostream>
#include <string>

namespace {
int fontCalls = 0, boundedCalls = 0;
double lastFactor = 0;
double maxScrollAfterResize = 0; // Larger glyphs make more lines.
}
namespace bigtext {
bool ResizeTextFonts(RE::GFxValue& field, RE::GFxValue&, RE::GFxMovie*, double factor, bool resizeBounds)
{
    if (maxScrollAfterResize > 0) field.SetMember("maxscroll", RE::GFxValue(maxScrollAfterResize));
    ++fontCalls; if (resizeBounds) ++boundedCalls; lastFactor = factor; return true;
}
}
using Value = RE::GFxValue;
static Value Clip() { return Value::Make(Value::Kind::Clip); }
static Value Field(double height)
{
    auto field = Value::Make(Value::Kind::Text);
    field.SetMember("type", Value("dynamic")); field.SetMember("textAutoSize", Value("shrink"));
    field.SetMember("_height", Value(height)); field.SetMember("text", Value("help"));
    return field;
}
static std::string Text(const Value& v, const char* key)
{
    Value out; return v.GetMember(key, &out) && out.IsString() ? out.GetString() : "";
}

int main()
{
    int failures = 0;
    auto check = [&](bool ok, const char* message) { if (!ok) { ++failures; std::cerr << message << '\n'; } };
    auto contains = [](const std::vector<Value>& visited, const Value& v) {
        for (auto& item : visited) if (item == v) return true;
        return false;
    };
    RE::GFxMovie movie;

    // Tutorial popup: HelpText is a scrolling component wrapping textField.
    auto tutorial = Clip(), help = Clip(), field = Field(180), title = Field(30), buttons = Clip();
    help.SetMember("textField", field);
    // Layout of Skyrim SE tutorialmenu.swf: HelpTitle, not LE's TitleText.
    tutorial.SetMember("HelpText", help); tutorial.SetMember("HelpScrollingText", help);
    tutorial.SetMember("HelpTitle", title); tutorial.SetMember("ButtonRect", buttons);
    field.SetMember("autoSize", Value("left"));
    field.SetMember("scroll", Value(6)); field.SetMember("maxscroll", Value(4));
    for (double factor : {1.5, 2.5}) {
        std::vector<Value> visited;
        bigtext::PrepareScrollingPanels(tutorial, &movie, factor, visited);
        check(contains(visited, field) && contains(visited, help), "help text is owned before the generic pass can grow it");
        check(!contains(visited, title), "title keeps the generic treatment");
        check(RE::TestNumber(field, "_height") == 180, "help box keeps its authored height inside the frame");
        check(Text(field, "autoSize") == "none", "help box cannot auto-size past the frame");
        field.SetMember("_height", Value(260)); // a native/CLIK redraw grows it
        bigtext::PrepareScrollingPanels(tutorial, &movie, factor, visited);
        check(RE::TestNumber(field, "_height") == 180, "help box is pinned back to its authored height");
        check(Text(field, "textAutoSize") == "none", "enlarged help text is not shrunk back to fit");
        check(lastFactor == factor && boundedCalls == 0, "glyphs are enlarged without resizing the box");
        check(RE::TestNumber(field, "scroll") == 4, "scroll position is clamped to the new last line");
    }
    {
        std::vector<Value> visited;
        bigtext::PrepareScrollingPanels(tutorial, &movie, 1, visited);
        check(Text(field, "textAutoSize") == "shrink" && Text(field, "autoSize") == "left" && lastFactor == 1,
            "100% restores native auto-size and glyphs");
    }

    // Console: the history sits between CurrentSelection and CommandEntry.
    auto console = Clip(), history = Field(300), entry = Field(20), selection = Field(20);
    entry.SetMember("type", Value("input"));
    console.SetMember("CommandHistory", history); console.SetMember("CommandEntry", entry);
    console.SetMember("CurrentSelection", selection);
    history.SetMember("scroll", Value(10)); history.SetMember("maxscroll", Value(10));
    {
        std::vector<Value> visited;
        bigtext::PrepareScrollingPanels(console, &movie, 2, visited);
        check(contains(visited, history) && !contains(visited, selection), "only the history box is owned");
        check(RE::TestNumber(history, "_height") == 300 && Text(history, "textAutoSize") == "none",
            "history keeps the height PositionTextFields gave it");
        maxScrollAfterResize = 25;
        bigtext::PrepareScrollingPanels(console, &movie, 2, visited);
        check(RE::TestNumber(history, "scroll") == 25, "newest console line stays visible above the input line");
        history.SetMember("scroll", Value(5));
        bigtext::PrepareScrollingPanels(console, &movie, 2, visited);
        check(RE::TestNumber(history, "scroll") == 5, "a Page Up position is left alone");
    }
    // Main menu confirmation prompt keeps its authored box and shrinks to fit.
    auto start = Clip(), confirm = Clip(), prompt = Field(137);
    confirm.SetMember("textField", prompt); start.SetMember("ConfirmPanel_mc", confirm);
    prompt.SetMember("textAutoSize", Value("none"));
    {
        std::vector<Value> visited;
        bigtext::PrepareMainMenu(start, &movie, 1.35, visited);
        check(contains(visited, prompt) && RE::TestNumber(prompt, "_height") == 137 &&
            Text(prompt, "textAutoSize") == "shrink", "continue prompt stays in its box");
        bigtext::PrepareMainMenu(start, &movie, 1, visited);
        check(Text(prompt, "textAutoSize") == "none", "100% restores the prompt");
    }
    {
        // Lockpicking: Lock Level / Lockpicks grow upward from the bottom edge.
        auto menu = Clip(), bar = Clip(), info = Clip(), row = Clip(), level = Field(55.7), picks = Field(55.7);
        level.SetMember("_y", Value(3.4)); picks.SetMember("_y", Value(3.4));
        info.SetMember("LockLevelText", level); info.SetMember("NumLockpicksText", picks);
        row.SetMember("RotatePickButton", Clip());
        bar.SetMember("InfoRect_mc", info); bar.SetMember("ButtonRect_mc", row); menu.SetMember("BottomBar_mc", bar);
        for (double factor : {1.8, 1.0}) {
            std::vector<Value> visited;
            bigtext::PrepareScrollingPanels(menu, &movie, factor, visited);
            const double height = RE::TestNumber(level, "_height"), y = RE::TestNumber(level, "_y");
            check(std::abs(height - 55.7 * factor) < .3, "lock level box grows with the text");
            check(std::abs(y + height - (3.4 + 55.7)) < .3, "lock level box keeps its native bottom edge");
        }
    }
    return failures ? 1 : 0;
}
