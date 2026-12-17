#include "CenteredListLayout.h"
#include "CenteredListSizing.h"
#include "CenteredListGeometry.h"
#include "FontResize.h"
#include <SKSE/SKSE.h>
#include <algorithm>
#include <cmath>
#include <optional>
#include <string>
#include <string_view>

namespace bigtext {
namespace {
std::optional<double> Number(RE::GFxValue& value, const char* name)
{
    RE::GFxValue number;
    if (!value.GetMember(name, &number) || !number.IsNumber() || !std::isfinite(number.GetNumber())) return {};
    return number.GetNumber();
}
bool Display(RE::GFxValue& value, const char* key, RE::GFxValue& result)
{
    return value.GetMember(key, &result) && result.IsDisplayObject();
}
void Set(RE::GFxValue& value, const char* name, double number)
{
    value.SetMember(name, RE::GFxValue(number));
}
void Mark(RE::GFxValue& value, std::vector<RE::GFxValue>& visited)
{
    if (std::find(visited.begin(), visited.end(), value) == visited.end()) visited.push_back(value);
}
void MarkRow(RE::GFxValue& row, RE::GFxMovie* movie, std::vector<RE::GFxValue>& visited)
{
    Mark(row, visited);
    for (const char* name : {"textField", "EquipIcon", "EquipIcon_mc", "EquipLeftIcon_mc",
        "EquipRightIcon_mc", "statusIcon", "FavoriteIconInstance"}) {
        RE::GFxValue child;
        if (!Display(row, name, child)) continue;
        Mark(child, visited);
        if (std::string_view(name) == "textField") {
            // A list may become recognizable after its first initialization
            // frame. Undo a generic font pass before owning its parent scale.
            RE::GFxValue fonts;
            if (child.GetMember("__bigTextFontState", &fonts) && fonts.IsObject())
                ResizeTextFonts(child, fonts, movie, 1);
        } else {
            RE::GFxValue nested;
            if (Display(child, "FavoriteIconInstance", nested)) Mark(nested, visited);
        }
    }
}
struct ListShape {
    RE::GFxValue centre;
    std::vector<RE::GFxValue> rows;
    std::vector<RE::GFxValue> halves;
    bool scrolling = false;
};
std::optional<ListShape> Shape(RE::GFxValue& list, bool& recognized)
{
    recognized = false;
    // SkyUI tabular lists manage their own columns, entries and scrolling.
    RE::GFxValue layout, columns, reposition;
    if (list.GetMember("layout", &layout) && layout.IsObject() &&
        layout.GetMember("columnLayoutData", &columns) && columns.IsArray()) return {};
    if (list.GetMember("bRepositionEntries", &reposition) && reposition.IsBool() && !reposition.GetBool()) return {};
    if (!list.HasMember("UpdateList")) return {};
    ListShape shape;
    // The inherited API identifies the type before its constructor/timeline has
    // populated all entry clips. Claim it now so the generic pass cannot alter
    // field heights before native UpdateList measures and positions those rows.
    shape.scrolling = list.HasMember("GetClipByIndex") && list.HasMember("numTopHalfEntries");
    recognized = shape.scrolling || (list.HasMember("RepositionEntries") &&
        list.HasMember("SelectedEntry") && list.HasMember("TopHalf") && list.HasMember("BottomHalf"));
    if (!recognized) return {};
    const auto centre = Number(list, "iNumTopHalfEntries");
    const auto count = Number(list, "iMaxItemsShown");
    RE::GFxValue border;
    if (shape.scrolling) {
        if (!centre || !count || *centre < 0 || *centre != std::floor(*centre) || *count <= *centre ||
            *count > 128 || *count != std::floor(*count) || !Display(list, "border", border)) return {};
        const auto key = "Entry" + std::to_string(static_cast<unsigned>(*centre));
        if (!Display(list, key.c_str(), shape.centre)) return {};
        for (unsigned i = 0; i < static_cast<unsigned>(*count); ++i) {
            RE::GFxValue row;
            const auto name = "Entry" + std::to_string(i);
            if (Display(list, name.c_str(), row)) shape.rows.push_back(row);
        }
    } else {
        RE::GFxValue top, bottom;
        if (!Number(list, "fCenterY") || !list.HasMember("RepositionEntries") ||
            !Display(list, "SelectedEntry", shape.centre) ||
            !Display(list, "TopHalf", top) || !Display(list, "BottomHalf", bottom)) return {};
        shape.rows.push_back(shape.centre);
        shape.halves = {top, bottom};
        for (auto& half : shape.halves) {
            for (unsigned i = 0; i < 64; ++i) {
                RE::GFxValue row;
                const auto name = "Entry" + std::to_string(i);
                if (Display(half, name.c_str(), row)) shape.rows.push_back(row);
            }
        }
    }
    RE::GFxValue field, slider;
    if (Display(shape.centre, "SliderInstance", slider)) { recognized = false; return {}; }
    if (!Display(shape.centre, "textField", field) || !field.HasMember("getTextFormat")) return {};
    return shape;
}
std::optional<CenteredListTransform> ReadTransform(RE::GFxValue& list)
{
    const auto x = Number(list, "_x"), y = Number(list, "_y");
    const auto sx = Number(list, "_xscale"), sy = Number(list, "_yscale");
    if (!x || !y || !sx || !sy || std::abs(*sx) < .01 || std::abs(*sy) < .01) return {};
    return CenteredListTransform{*x, *y, *sx, *sy};
}
void SaveTransform(RE::GFxValue& state, const char* prefix, CenteredListTransform transform)
{
    const char* names[]{"x", "y", "sx", "sy"};
    const double values[]{transform.x, transform.y, transform.xScale, transform.yScale};
    for (unsigned i = 0; i < 4; ++i) Set(state, (std::string(prefix) + names[i]).c_str(), values[i]);
}

// Inventory, barter, container and gift menus draw a button bar over the
// bottom of the lists. The category border runs under it (to y=710 against a
// bar at 645), so enlarged categories were drawn beneath the bar
// (1.0.1-test5). Returns the bar's top edge in the list's native space.
std::optional<double> BarTop(RE::GFxValue& list, RE::GFxMovie* movie, double top)
{
    RE::GFxValue owner = list, bar;
    for (int level = 0; level < 4 && !bar.IsDisplayObject(); ++level) {
        RE::GFxValue parent;
        if (!Display(owner, "_parent", parent)) return {};
        owner = parent;
        Display(owner, "BottomBar_mc", bar);
    }
    if (!bar.IsDisplayObject()) return {};
    RE::GFxValue point;
    movie->CreateObject(&point);
    Set(point, "x", 0); Set(point, "y", 0);
    if (!bar.Invoke("localToGlobal", nullptr, &point, 1) || !list.Invoke("globalToLocal", nullptr, &point, 1)) return {};
    const auto y = Number(point, "y");
    // Ignore a bar that is not below the list's top (another layout).
    if (!y || *y <= top) return {};
    return *y;
}
bool Viewport(RE::GFxValue& list, RE::GFxMovie* movie, RE::GFxValue& state, double anchorX, double anchorY,
    double factor, std::vector<RE::GFxValue>& visited)
{
    constexpr const char* name = "__bigTextCenteredMask";
    RE::GFxValue mask;
    if (factor == 1) {
        // AS2 cannot read an arbitrary prior dynamic mask. Attach only to the
        // recognized native centered-list classes (their sources use no dynamic
        // mask), and never clear masking unless this state attached our mask.
        // Authored ancestor/timeline masks are left alone. Custom mods assigning
        // their own dynamic mask to the same list require a dedicated adapter.
        if (Number(state, "maskActive").value_or(0) != 0) {
            RE::GFxValue none; none.SetNull();
            if (!list.Invoke("setMask", nullptr, &none, 1)) return false;
            Set(state, "maskActive", 0);
            if (Display(list, name, mask)) mask.SetMember("_visible", RE::GFxValue(false));
        }
        return true;
    }
    if (!Number(state, "viewTop")) {
        RE::GFxValue border, bounds;
        if (!Display(list, "border", border) || !border.Invoke("getBounds", &bounds, &list, 1) || !bounds.IsObject()) return false;
        const auto left = Number(bounds, "xMin"), top = Number(bounds, "yMin");
        const auto right = Number(bounds, "xMax"), bottom = Number(bounds, "yMax");
        if (!left || !top || !right || !bottom || *right <= *left || *bottom <= *top) return false;
        // The column is the border, widened to the native label where an authored
        // label already reaches past it, so enlargement never clips less than 100%.
        Set(state, "viewLeft", (std::min)(*left, Number(state, "fieldLeft").value_or(*left)));
        Set(state, "viewTop", *top);
        Set(state, "viewRight", (std::max)(*right, Number(state, "fieldRight").value_or(*right)));
        Set(state, "viewBottom", (std::min)(*bottom, BarTop(list, movie, *top).value_or(*bottom)));
    }
    if (!Display(list, name, mask)) {
        RE::GFxValue depth;
        if (!list.Invoke("getNextHighestDepth", &depth) || !depth.IsNumber() ||
            !list.CreateEmptyMovieClip(&mask, name, static_cast<std::int32_t>(depth.GetNumber()))) return false;
        Set(state, "maskCreated", 1);
        mask.SetMember("_visible", RE::GFxValue(false));
    } else if (Number(state, "maskCreated").value_or(0) == 0) return false; // Never take over another clip.
    Mark(mask, visited);
    if (Number(state, "maskActive").value_or(0) != 0 && Number(state, "maskFactor") == factor) return true;
    auto rect = CenteredListMask({*Number(state, "viewLeft"), *Number(state, "viewTop"),
        *Number(state, "viewRight"), *Number(state, "viewBottom")}, anchorX, anchorY, factor);
    if (Number(state, "widened").value_or(0) != 0) {
        // The column background grows with the text, so the horizontal clip does too.
        rect.left = *Number(state, "viewLeft"); rect.right = *Number(state, "viewRight");
    }
    RE::GFxValue::DisplayInfo transform;
    transform.SetPosition(0, 0); transform.SetScale(100, 100);
    if (!mask.SetDisplayInfo(transform) || !mask.Invoke("clear")) return false;
    const RE::GFxValue fill[]{RE::GFxValue(0xFFFFFF), RE::GFxValue(100)};
    const RE::GFxValue a[]{RE::GFxValue(rect.left), RE::GFxValue(rect.top)};
    const RE::GFxValue b[]{RE::GFxValue(rect.right), RE::GFxValue(rect.top)};
    const RE::GFxValue c[]{RE::GFxValue(rect.right), RE::GFxValue(rect.bottom)};
    const RE::GFxValue d[]{RE::GFxValue(rect.left), RE::GFxValue(rect.bottom)};
    if (!mask.Invoke("beginFill", nullptr, fill, 2) || !mask.Invoke("moveTo", nullptr, a, 2) ||
        !mask.Invoke("lineTo", nullptr, b, 2) || !mask.Invoke("lineTo", nullptr, c, 2) ||
        !mask.Invoke("lineTo", nullptr, d, 2) || !mask.Invoke("lineTo", nullptr, a, 2) || !mask.Invoke("endFill")) return false;
    mask.SetMember("_visible", RE::GFxValue(true));
    if (!list.Invoke("setMask", nullptr, &mask, 1)) {
        mask.SetMember("_visible", RE::GFxValue(false));
        return false;
    }
    Set(state, "maskActive", 1); Set(state, "maskFactor", factor);
    return true;
}
// Keep each enlarged row label inside the native column. Only the label box is
// narrowed (and restored at 100%); row clips, hit areas, spacing and the native
// scroll capacity are untouched. Long names use the native shrink auto-size.
void FitRowLabels(ListShape& shape, RE::GFxValue& list, RE::GFxValue& state, RE::GFxMovie* movie, double factor)
{
    const auto viewLeft = Number(state, "viewLeft"), viewRight = Number(state, "viewRight");
    const auto anchorX = Number(state, "anchorX");
    for (auto& row : shape.rows) {
        RE::GFxValue field, saved;
        if (!Display(row, "textField", field)) continue;
        const bool owned = field.GetMember("__bigTextListLabel", &saved) && saved.IsObject();
        if (factor == 1 || !viewLeft || !viewRight || !anchorX) {
            if (!owned) continue;
            const auto x = Number(saved, "x"), width = Number(saved, "width");
            if (x && Number(field, "_x") != x) Set(field, "_x", *x);
            if (width && Number(field, "_width") != width) Set(field, "_width", *width);
            RE::GFxValue autoSize;
            if (saved.GetMember("textAutoSize", &autoSize) && autoSize.IsString()) field.SetMember("textAutoSize", autoSize);
            continue;
        }
        const auto x = Number(field, "_x"), width = Number(field, "_width");
        if (!x || !width || *width <= 1) continue;
        if (!owned) {
            movie->CreateObject(&saved);
            Set(saved, "x", *x); Set(saved, "width", *width);
            RE::GFxValue autoSize;
            if (field.GetMember("textAutoSize", &autoSize) && autoSize.IsString()) saved.SetMember("textAutoSize", autoSize);
            if (!field.SetMember("__bigTextListLabel", saved)) continue;
        }
        const auto nativeX = Number(saved, "x"), nativeWidth = Number(saved, "width");
        if (!nativeX || !nativeWidth) continue;
        // Affine map from field-space x to list-space x, from the current box.
        const auto bounds = ListTextBounds(field, row, list, movie);
        if (!bounds || bounds->right - bounds->left <= 0) continue;
        const double ratio = (bounds->right - bounds->left) / *width;
        const double origin = bounds->left - ratio * *x;
        const ListSpan native{origin + ratio * *nativeX, origin + ratio * (*nativeX + *nativeWidth)};
        const auto visible = CenteredListMask({*viewLeft, 0, *viewRight, 1}, *anchorX, 0, factor);
        const auto fitted = FitListLabel(native, {visible.left, visible.right});
        const double nextX = (fitted.left - origin) / ratio, nextWidth = (fitted.right - fitted.left) / ratio;
        if (std::abs(nextX - *x) > .25) Set(field, "_x", nextX);
        if (std::abs(nextWidth - *width) > .25) Set(field, "_width", nextWidth);
        field.SetMember("textAutoSize", RE::GFxValue("shrink"));
    }
}
// Left-aligned item lists (inventory, barter, container, magic) sit in a holder
// whose ListBackground draws the column and its divider. Widen that background
// with the text so long names keep the full size (Maria, 1.0.1-test3), instead
// of narrowing them to the native column. Returns true when the column widened.
bool WidenColumn(RE::GFxValue& list, RE::GFxValue& state, double factor)
{
    if (Number(state, "leftAligned").value_or(0) == 0) return false;
    RE::GFxValue holder, background;
    if (!Display(list, "_parent", holder) || !Display(holder, "ListBackground", background)) return false;
    // Only the item column may grow. The category column is left-aligned too,
    // and widening its background runs it over the item list's divider.
    RE::GFxValue name;
    if (!holder.GetMember("_name", &name) || !name.IsString() ||
        std::string_view(name.GetString()) != "ItemsListHolder")
        return false;
    if (!Number(state, "backgroundXScale")) {
        const auto scale = Number(background, "_xscale");
        if (!scale || std::abs(*scale) < .01) return false;
        Set(state, "backgroundXScale", *scale);
    }
    const double target = *Number(state, "backgroundXScale") * factor;
    if (const auto current = Number(background, "_xscale"); !current || std::abs(*current - target) > .05)
        Set(background, "_xscale", target);
    Set(state, "widened", factor > 1 ? 1 : 0);
    return true;
}
}

bool ResizeCenteredList(RE::GFxValue& list, RE::GFxMovie* movie, double factor,
    std::vector<RE::GFxValue>& visited)
{
    bool recognized = false;
    auto shape = Shape(list, recognized);
    if (!recognized) return false;
    Mark(list, visited);
    const bool dialogue = list.HasMember("SetSelectedTopic");
    RE::GFxValue scaled = list;
    if (dialogue) {
        // TopicListHolder animates List_mc's matrix AND colour transform. A
        // script matrix write to List_mc suppresses those timeline updates,
        // leaving its alpha at zero. Scale the stable holder instead, including
        // its divider and clicked-topic copies, without touching List_mc.
        if (!Display(list, "_parent", scaled)) return true;
        Mark(scaled, visited);
    }
    auto current = ReadTransform(scaled);
    if (!shape || !current || !std::isfinite(factor) || factor < 1) return true;
    for (auto& row : shape->rows) MarkRow(row, movie, visited);
    for (auto& half : shape->halves) Mark(half, visited);
    RE::GFxValue state;
    if (!scaled.GetMember("__bigTextCenteredList", &state) || !state.IsObject()) {
        RE::GFxValue field, format, align;
        if (!Display(shape->centre, "textField", field)) return true;
        const auto bounds = ListTextBounds(field, shape->centre, scaled, movie);
        if (!bounds) return true;
        double anchorX = bounds->left;
        const RE::GFxValue range[]{RE::GFxValue(0), RE::GFxValue(1)};
        if (field.Invoke("getTextFormat", &format, range, 2) && format.IsObject() &&
            format.GetMember("align", &align) && align.IsString()) {
            const std::string_view alignment(align.GetString());
            if (alignment == "right") anchorX = bounds->right;
            else if (alignment == "center") anchorX = (bounds->left + bounds->right) / 2;
        }
        movie->CreateObject(&state);
        SaveTransform(state, "base_", *current);
        SaveTransform(state, "last_", *current);
        Set(state, "anchorX", anchorX);
        Set(state, "fieldLeft", bounds->left); Set(state, "fieldRight", bounds->right);
        Set(state, "leftAligned", anchorX == bounds->left ? 1 : 0);
        double anchorY = Number(list, "fCenterY").value_or((bounds->top + bounds->bottom) / 2);
        if (dialogue) {
            RE::GFxValue point;
            movie->CreateObject(&point);
            Set(point, "x", 0); Set(point, "y", Number(list, "fCenterY").value_or(0));
            if (!list.Invoke("localToGlobal", nullptr, &point, 1) ||
                !scaled.Invoke("globalToLocal", nullptr, &point, 1)) return true;
            anchorY = Number(point, "y").value_or((bounds->top + bounds->bottom) / 2);
        }
        Set(state, "anchorY", anchorY);
        if (!scaled.SetMember("__bigTextCenteredList", state)) return true;
    }
    const char* names[]{"x", "y", "sx", "sy"};
    double native[]{current->x, current->y, current->xScale, current->yScale};
    for (unsigned i = 0; i < 4; ++i) {
        const auto base = Number(state, (std::string("base_") + names[i]).c_str());
        const auto last = Number(state, (std::string("last_") + names[i]).c_str());
        if (!base || !last) return true;
        native[i] = NativeListValue(native[i], *base, *last);
    }
    const auto anchorX = Number(state, "anchorX"), anchorY = Number(state, "anchorY");
    if (!anchorX || !anchorY) return true;
    const CenteredListTransform original{native[0], native[1], native[2], native[3]};
    const auto target = ScaleCenteredList(original, *anchorX, *anchorY, factor);
    // Legacy CenteredList has no authored border: do not invent a viewport or
    // change its native scroll capacity. Border-based lists keep vertical bounds
    // fixed without changing rows, indices, focus, callbacks, or native masks.
    // DialogueCenteredList lives in an animated, masked TopicListHolder. Its
    // native holder owns clipping; attaching another dynamic mask to the list
    // interferes with the dialogue reveal animation. Still enlarge its rows
    // together around the selected entry, preserving native input/scrolling.
    const bool widened = shape->scrolling && !dialogue && WidenColumn(list, state, factor);
    if (shape->scrolling && !dialogue && !Viewport(list, movie, state, *anchorX, *anchorY, factor, visited) &&
        Number(state, "viewportWarning").value_or(0) == 0) {
        SKSE::log::warn("Centered list viewport unavailable; retaining requested text magnification {}", factor);
        Set(state, "viewportWarning", 1);
    }
    RE::GFxValue::DisplayInfo info;
    info.SetPosition(target.x, target.y);
    info.SetScale(target.xScale, target.yScale);
    if (!scaled.SetDisplayInfo(info)) return true;
    // A widened column already fits enlarged names; only narrow (shrink) labels
    // in lists whose column cannot grow, such as the right-aligned categories.
    if (shape->scrolling && !dialogue) FitRowLabels(*shape, list, state, movie, widened ? 1 : factor);
    SaveTransform(state, "base_", original);
    // Store readback so Scaleform's transform rounding cannot compound scaling.
    SaveTransform(state, "last_", ReadTransform(scaled).value_or(target));
    if (Number(state, "loggedFactor") != factor) {
        SKSE::log::info("Centered list resized: requested={}, actualXScale={}, actualYScale={}",
            factor, Number(scaled, "_xscale").value_or(-1), Number(scaled, "_yscale").value_or(-1));
        Set(state, "loggedFactor", factor);
    }
    return true;
}

void PrepareDialogueList(RE::GFxValue& menu, RE::GFxMovie* movie, double factor,
    std::vector<RE::GFxValue>& visited)
{
    RE::GFxValue holder, list;
    if (!menu.HasMember("PopulateDialogueLists") || !Display(menu, "TopicListHolder", holder) ||
        !Display(holder, "List_mc", list) || !list.HasMember("SetSelectedTopic")) return;
    // Claim both paths before generic traversal sees TopicList and the holder's
    // text-copy aliases. Capture the anchor only after native slide/fade-in.
    Mark(holder, visited); Mark(list, visited);
    if (Number(menu, "eMenuState") != 1) return; // TOPIC_LIST_SHOWN
    ResizeCenteredList(list, movie, factor, visited);
}
}
