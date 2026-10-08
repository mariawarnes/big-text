#include "CharacterLayout.h"
#include "CharacterSizing.h"
#include "FontResize.h"
#include <algorithm>
#include <cmath>
#include <optional>
#include <string>

namespace readable {
namespace {
std::optional<double> Number(RE::GFxValue& value, const char* name)
{
    RE::GFxValue result;
    if (!value.GetMember(name, &result) || !result.IsNumber() || !std::isfinite(result.GetNumber())) return {};
    return result.GetNumber();
}
bool Display(RE::GFxValue& value, const char* name, RE::GFxValue& out)
{
    return value.GetMember(name, &out) && out.IsDisplayObject();
}
void Set(RE::GFxValue& value, const char* key, double number) { value.SetMember(key, RE::GFxValue(number)); }
void Mark(RE::GFxValue& value, std::vector<RE::GFxValue>& visited)
{
    if (std::find(visited.begin(), visited.end(), value) == visited.end()) visited.push_back(value);
}
bool Geometry(RE::GFxValue& value, RE::GFxMovie* movie, RE::GFxValue& state)
{
    if (value.GetMember("__readableCharacter", &state) && state.IsObject()) return true;
    const auto sx = Number(value, "_xscale"), sy = Number(value, "_yscale");
    if (!sx || !sy || std::abs(*sx) < .01 || std::abs(*sy) < .01) return false;
    movie->CreateObject(&state);
    for (const char* key : {"_x", "_y", "_xscale", "_yscale", "_width", "_height"}) {
        const auto n = Number(value, key);
        if (!n || !state.SetMember(key, RE::GFxValue(*n))) return false;
    }
    for (const char* key : {"autoSize", "textAutoSize", "verticalAutoSize", "wordWrap", "multiline"}) {
        RE::GFxValue original;
        if (value.GetMember(key, &original)) state.SetMember(key, original);
    }
    return value.SetMember("__readableCharacter", state);
}
template<class Each>
void Entries(RE::GFxValue& list, Each each)
{
    RE::GFxValue row;
    if (Display(list, "SelectedEntry", row)) each(row);
    for (const char* halfName : {"TopHalf", "BottomHalf"}) {
        RE::GFxValue half;
        if (!Display(list, halfName, half)) continue;
        // Vanilla uses six slider slots / seven category slots. Keep a bounded
        // named lookup for variants without enumerating arbitrary movie handles.
        for (unsigned i = 0; i < 32; ++i) {
            const std::string key = "Entry" + std::to_string(i);
            if (Display(half, key.c_str(), row)) each(row);
        }
    }
}
void MarkEntry(RE::GFxValue& row, std::vector<RE::GFxValue>& visited)
{
    Mark(row, visited);
    for (const char* name : {"textField", "SliderInstance", "EquipIcon_mc", "EquipLeftIcon_mc", "EquipRightIcon_mc"}) {
        RE::GFxValue child;
        if (Display(row, name, child)) Mark(child, visited);
    }
}
void MarkList(RE::GFxValue& list, std::vector<RE::GFxValue>& visited)
{
    Mark(list, visited);
    for (const char* name : {"TopHalf", "BottomHalf"}) {
        RE::GFxValue half;
        if (Display(list, name, half)) Mark(half, visited);
    }
    Entries(list, [&](RE::GFxValue& row) { MarkEntry(row, visited); });
}
std::optional<double> GlobalX(RE::GFxValue& parent, RE::GFxMovie* movie, double x, double y)
{
    RE::GFxValue point;
    movie->CreateObject(&point);
    Set(point, "x", x); Set(point, "y", y);
    if (!parent.Invoke("localToGlobal", nullptr, &point, 1)) return {};
    return Number(point, "x");
}
void Categories(RE::GFxValue& strip, RE::GFxMovie* movie, double factor, std::vector<RE::GFxValue>& visited)
{
    RE::GFxValue list, state, parent;
    if (!Display(strip, "List_mc", list) || !Geometry(strip, movie, state) || !Display(strip, "_parent", parent)) return;
    // Scale native text, arrows, and frame together. Native carousel animations
    // and input remain inside this group, with no callbacks or row edits.
    Mark(strip, visited); MarkList(list, visited);
    for (const char* name : {"ButtonHintLeftInstance", "ButtonHintRightInstance"}) {
        RE::GFxValue child;
        if (Display(strip, name, child)) MarkEntry(child, visited);
    }
    const auto x = Number(strip, "_x"), y = Number(state, "_y");
    const double sx = *Number(state, "_xscale"), sy = *Number(state, "_yscale");
    if (!x || !y || sx <= 0 || sy <= 0) return;
    // These are the frame extents from the installed vanilla racesex_menu.swf.
    // Measuring strip._width would include the offscreen carousel slots.
    const auto centre = GlobalX(parent, movie, *x, *y);
    const auto edge = GlobalX(parent, movie, *x + 432 * sx / 100, *y);
    RE::GFxValue visible, safe, stage;
    double left = 0, right = 1280;
    if (movie->GetVariable(&visible, "Stage.visibleRect") && visible.IsObject()) {
        left = Number(visible, "x").value_or(0);
        right = left + Number(visible, "width").value_or(1280);
    } else if (movie->GetVariable(&stage, "Stage.width") && stage.IsNumber() && stage.GetNumber() > 0) {
        right = stage.GetNumber();
    }
    double inset = 16;
    if (movie->GetVariable(&safe, "Stage.safeRect") && safe.IsObject()) inset += (std::max)(0.0, Number(safe, "x").value_or(0));
    if (centre && edge) factor = FitCharacterStrip(factor, *centre, std::abs(*edge - *centre), left + inset, right - inset);
    RE::GFxValue::DisplayInfo info;
    info.SetScale(sx * factor, sy * factor);
    // Keep the frame's top edge fixed, so enlarging it does not cross the screen
    // edge. The parent's top safe-zone lock still owns the overall placement.
    info.SetY(*y + (factor - 1) * 21.65 * sy / 100);
    strip.SetDisplayInfo(info);
}
bool SliderRow(RE::GFxValue& row, RE::GFxMovie* movie, double factor, std::vector<RE::GFxValue>& visited)
{
    RE::GFxValue field, slider, textState, sliderState, fonts;
    if (!Display(row, "textField", field) || !Display(row, "SliderInstance", slider) ||
        !Geometry(field, movie, textState) || !Geometry(slider, movie, sliderState)) return false;
    MarkEntry(row, visited);
    const double beforeHeight = Number(row, "_height").value_or(0);
    const double beforeY = Number(slider, "_y").value_or(0);
    if (!field.GetMember("__readableSkyrimFontState", &fonts) || !fonts.IsObject()) {
        movie->CreateObject(&fonts);
        field.SetMember("__readableSkyrimFontState", fonts);
    }
    ResizeTextFonts(field, fonts, movie, factor);
    field.SetMember("autoSize", RE::GFxValue("none"));
    Set(field, "_width", *Number(textState, "_width"));
    Set(field, "_y", *Number(textState, "_y"));
    double height = *Number(textState, "_height");
    if (factor == 1) {
        Set(field, "_height", height);
        for (const char* key : {"wordWrap", "multiline", "textAutoSize", "verticalAutoSize", "autoSize"}) {
            RE::GFxValue original;
            if (textState.GetMember(key, &original)) field.SetMember(key, original);
        }
    } else {
        field.SetMember("wordWrap", RE::GFxValue(true));
        field.SetMember("multiline", RE::GFxValue(true));
        field.SetMember("textAutoSize", RE::GFxValue("none"));
        field.SetMember("verticalAutoSize", RE::GFxValue("none"));
        const double localTextHeight = Number(field, "textHeight").value_or(height * factor);
        height = (std::max)(height, localTextHeight * std::abs(*Number(textState, "_yscale")) / 100 + 6);
        Set(field, "_height", height);
    }
    // Layout owns the height. Do not let a later native text assignment turn
    // the previous measured height into a new font-resizer baseline.
    Set(fonts, "height", *Number(textState, "_height"));
    Set(fonts, "lastHeight", Number(field, "_height").value_or(height));
    const double trackY = CharacterTrackY(*Number(sliderState, "_y"), *Number(textState, "_y") + height, 5, factor);
    Set(slider, "_y", trackY);
    return std::abs(beforeY - Number(slider, "_y").value_or(trackY)) > .05 ||
        std::abs(beforeHeight - Number(row, "_height").value_or(beforeHeight)) > .05;
}
void Sliders(RE::GFxValue& list, RE::GFxMovie* movie, double factor, std::vector<RE::GFxValue>& visited)
{
    bool changed = false;
    Entries(list, [&](RE::GFxValue& row) { changed = SliderRow(row, movie, factor, visited) || changed; });
    MarkList(list, visited);
    // RepositionEntries only packs native row geometry; it does not select an
    // entry or restart the panel animation. Avoid calling it on stable ticks.
    if (changed) list.Invoke("RepositionEntries", nullptr);
}
}

bool PrepareCharacterMenu(RE::GFxValue& node, RE::GFxMovie* movie, double factor,
    std::vector<RE::GFxValue>& visited)
{
    RE::GFxValue categoryLock, panels, strip, wide, list;
    if (!Display(node, "CagetoryLockBaseInstance", categoryLock) || !Display(node, "RaceSexPanelsInstance", panels)) return false;
    if (Display(categoryLock, "CategoryInstance", strip)) Categories(strip, movie, factor, visited);
    if (Display(panels, "PanelTwoWideInstance", wide) && Display(wide, "List_mc", list)) Sliders(list, movie, factor, visited);
    return false;
}
}
