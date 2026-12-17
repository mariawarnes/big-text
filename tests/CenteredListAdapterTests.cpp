#include "CenteredListLayout.h"
#include "CenteredListGeometry.h"
#include <cmath>
#include <iostream>

namespace bigtext {
bool ResizeTextFonts(RE::GFxValue&, RE::GFxValue&, RE::GFxMovie*, double, bool) { return true; }
}
using Value = RE::GFxValue;
Value Clip() { return Value::Make(Value::Kind::Clip); }
Value Text(double x, double y, double width, double height) {
    auto field = Value::Make(Value::Kind::Text);
    field.SetMember("_x", Value(x)); field.SetMember("_y", Value(y));
    field.SetMember("_width", Value(width)); field.SetMember("_height", Value(height));
    field.SetMember("align", Value("right")); return field;
}
Value List() {
    auto list = Clip(), border = Clip();
    for (const char* method : {"UpdateList", "GetClipByIndex", "numTopHalfEntries"})
        list.SetMember(method, Value("native API"));
    list.SetMember("iNumTopHalfEntries", Value(1)); list.SetMember("iMaxItemsShown", Value(3));
    border.SetMember("_width", Value(200)); border.SetMember("_height", Value(200));
    border.SetMember("_parent", list); list.SetMember("border", border);
    for (int i = 0; i < 3; ++i) {
        auto row = Clip(), field = Text(2, 3, 196, 30);
        row.SetMember("_y", Value(45 + i * 35)); row.SetMember("_parent", list);
        field.SetMember("_parent", row); row.SetMember("textField", field);
        list.SetMember(("Entry" + std::to_string(i)).c_str(), row);
    }
    return list;
}
int main() {
    int failures = 0;
    auto check = [&](bool ok, const char* message) { if (!ok) { ++failures; std::cerr << message << '\n'; } };
    auto near = [](double a, double b) { return std::abs(a - b) < .0001; };
    RE::GFxMovie movie;
    auto run = [&](Value& list, double factor) {
        std::vector<Value> visited{list}; // Same entry state as Plugin::Walk.
        return bigtext::ResizeCenteredList(list, &movie, factor, visited);
    };
    auto list = List(); Value row, field;
    list.GetMember("Entry1", &row); row.GetMember("textField", &field);
    for (double factor : {1.45, 2.0, 2.5, 1.0, 1.5}) {
        check(run(list, factor), "native list is owned by the adapter");
        check(near(RE::TestNumber(list, "_xscale"), 100 * factor) &&
            near(RE::TestNumber(list, "_yscale"), 100 * factor), "production adapter applies requested magnification");
        double x = 198, y = 98; RE::TestToGlobal(list, x, y);
        check(near(x, 198) && near(y, 98), "selected label stays at the fixed native alignment point");
        check(near(RE::TestNumber(field, "_height"), 30) && near(RE::TestNumber(row, "_y"), 80),
            "native row geometry stays unmodified while its parent enlarges");
        check(field.node->unsupportedTextMethods == 0, "adapter never calls MovieClip methods on TextField");
    }
    run(list, 2);
    check(near(RE::TestNumber(field, "_x"), 99) && near(RE::TestNumber(field, "_width"), 99),
        "enlarged right-aligned label is narrowed to the visible column");
    {
        double l = 99, r = 99 + 99, y = 0, y2 = 0; RE::TestToGlobal(row, l, y); RE::TestToGlobal(row, r, y2);
        check(l >= -.001 && r <= 200.001, "label stays inside the native 200px column at 200%");
    }
    Value label; field.GetMember("textAutoSize", &label);
    check(label.IsString() && std::string(label.GetString()) == "shrink", "names that still overflow use native shrink-to-fit");
    run(list, 1);
    check(near(RE::TestNumber(field, "_x"), 2) && near(RE::TestNumber(field, "_width"), 196),
        "100% restores the native label box");
    for (int tick = 0; tick < 1000; ++tick) run(list, 1.5);
    check(near(RE::TestNumber(list, "_yscale"), 150), "idle adapter refreshes do not compound enlargement");
    run(list, 1);
    Value mask; list.GetMember("testMask", &mask);
    check(mask.kind == Value::Kind::Null && near(RE::TestNumber(list, "_y"), 0), "reset removes owned mask and restores position");

    auto unavailableViewport = List(); unavailableViewport.node->failDrawing = true;
    run(unavailableViewport, 1.75);
    check(near(RE::TestNumber(unavailableViewport, "_yscale"), 175), "optional mask failure cannot disable text enlargement");

    auto dialogue = List(), holder = Clip(), menu = Clip();
    dialogue.SetMember("SetSelectedTopic", Value("native dialogue API"));
    dialogue.SetMember("_parent", holder); dialogue.SetMember("fCenterY", Value(98));
    dialogue.SetMember("_x", Value(50)); dialogue.SetMember("_y", Value(270));
    holder.SetMember("List_mc", dialogue); menu.SetMember("TopicListHolder", holder);
    menu.SetMember("TopicList", dialogue); menu.SetMember("PopulateDialogueLists", Value("native API"));
    auto prepare = [&](double factor) { std::vector<Value> visited;
        bigtext::PrepareDialogueList(menu, &movie, factor, visited); return visited; };
    menu.SetMember("eMenuState", Value(3)); dialogue.SetMember("_alpha", Value(0));
    auto claimed = prepare(1.75);
    check(claimed.size() == 2 && holder.node->transformWrites == 0 && dialogue.node->transformWrites == 0,
        "dialogue aliases are claimed during reveal without freezing its timeline");
    menu.SetMember("eMenuState", Value(1)); dialogue.SetMember("_alpha", Value(100));
    for (double factor : {1.75, 2.5, 1.0, 1.75}) {
        prepare(factor);
        check(near(RE::TestNumber(holder, "_yscale"), 100 * factor), "dialogue holder applies requested magnification");
        check(dialogue.node->transformWrites == 0 && near(RE::TestNumber(dialogue, "_yscale"), 100),
            "animated dialogue list never receives a script transform");
        double x = 248, y = 368; RE::TestToGlobal(holder, x, y);
        check(near(x, 248) && near(y, 368), "dialogue selected row retains its native anchor");
    }
    menu.SetMember("eMenuState", Value(2)); dialogue.SetMember("_alpha", Value(0)); prepare(1.75);
    menu.SetMember("eMenuState", Value(1)); dialogue.SetMember("_alpha", Value(100)); prepare(1.75);
    check(near(RE::TestNumber(dialogue, "_alpha"), 100) && dialogue.node->transformWrites == 0,
        "subsequent topics can fade out and reveal again under native control");
    check(!dialogue.HasMember("testMask"), "dialogue reveal keeps its native holder mask without a second dynamic mask");

    auto initializing = List(); initializing.SetMember("iMaxItemsShown", Value(0));
    check(run(initializing, 2), "initializing native list is claimed without resizing fonts");
    initializing.SetMember("iMaxItemsShown", Value(3)); run(initializing, 2);
    check(near(RE::TestNumber(initializing, "_yscale"), 200), "completed initialization applies selected magnification");

    // Left-aligned item list in a holder with a ListBackground: the column
    // widens with the text and names keep their full size (no narrowing).
    auto items = List(), itemHolder = Clip(), background = Clip();
    background.SetMember("_xscale", Value(80));
    itemHolder.SetMember("_name", Value("ItemsListHolder"));
    itemHolder.SetMember("ListBackground", background); items.SetMember("_parent", itemHolder);
    Value itemRow, itemField; items.GetMember("Entry1", &itemRow); itemRow.GetMember("textField", &itemField);
    itemField.SetMember("align", Value("left"));
    for (double factor : {1.5, 2.5}) {
        run(items, factor);
        check(near(RE::TestNumber(background, "_xscale"), 80 * factor), "item column background widens with the text");
        check(near(RE::TestNumber(itemField, "_x"), 2) && near(RE::TestNumber(itemField, "_width"), 196),
            "long names keep their full box instead of shrinking");
    }
    run(items, 1);
    check(near(RE::TestNumber(background, "_xscale"), 80), "100% restores the native column width");

    // The category column is also left-aligned but must not grow into the
    // item column; its labels are narrowed to the visible column instead.
    auto categories = List(), categoryHolder = Clip(), categoryBackground = Clip();
    categoryBackground.SetMember("_xscale", Value(80));
    categoryHolder.SetMember("_name", Value("CategoriesListHolder"));
    categoryHolder.SetMember("ListBackground", categoryBackground); categories.SetMember("_parent", categoryHolder);
    Value categoryRow, categoryField; categories.GetMember("Entry1", &categoryRow); categoryRow.GetMember("textField", &categoryField);
    categoryField.SetMember("align", Value("left"));
    // The menu's button bar covers the bottom of the category border.
    auto lists = Clip(), barterMenu = Clip(), bar = Clip();
    categoryHolder.SetMember("_parent", lists); lists.SetMember("_parent", barterMenu);
    bar.SetMember("_parent", barterMenu); bar.SetMember("_y", Value(150)); barterMenu.SetMember("BottomBar_mc", bar);
    run(categories, 2);
    {
        Value state; categories.GetMember("__bigTextCenteredList", &state);
        check(near(RE::TestNumber(state, "viewBottom"), 150), "category viewport stops at the button bar");
        check(near(RE::TestNumber(state, "viewTop"), 0), "category viewport keeps its native top");
    }
    check(near(RE::TestNumber(categoryBackground, "_xscale"), 80), "category column background keeps its native width");
    check(RE::TestNumber(categoryField, "_width") < 196, "category labels narrow to the visible column instead");
    run(categories, 1);
    check(near(RE::TestNumber(categoryField, "_width"), 196), "100% restores category labels");

    auto skyUI = List(), layout = Value::Make(Value::Kind::Object);
    layout.SetMember("columnLayoutData", Value::Make(Value::Kind::Array)); skyUI.SetMember("layout", layout);
    check(!run(skyUI, 2) && near(RE::TestNumber(skyUI, "_yscale"), 100), "SkyUI table retains its own adapter");
    return failures ? 1 : 0;
}
