#include "WidgetLayout.h"
#include "WidgetBounds.h"
#include "PanelFit.h"
#include "Item3DOffset.h"
#include <limits>
#include <utility>
#include "ButtonAlignment.h"
#include "FontResize.h"
#include "JournalConfirmation.h"
#include "JournalTabConstraints.h"
#include "ItemCardContainer.h"
#include <optional>
#include <string>

namespace bigtext {
namespace {
std::optional<double> Number(RE::GFxValue& value, const char* key)
{
    RE::GFxValue v;
    if (!value.GetMember(key, &v) || !v.IsNumber() || !std::isfinite(v.GetNumber())) return {};
    return v.GetNumber();
}
bool Display(RE::GFxValue& node, const char* key, RE::GFxValue& out)
{
    return node.GetMember(key, &out) && out.IsDisplayObject();
}
// Mark descendants and aliases so the text pass cannot magnify them a second time.
void Mark(RE::GFxValue value, std::vector<RE::GFxValue>& visited, unsigned depth = 0)
{
    if (depth > 32 || visited.size() >= 4096 || !value.IsDisplayObject() ||
        std::find(visited.begin(), visited.end(), value) != visited.end()) return;
    visited.push_back(value);
    std::vector<RE::GFxValue> children;
    value.VisitMembers([&](const char* key, const RE::GFxValue& child) {
        const std::string_view name(key ? key : "");
        if (child.IsDisplayObject() && !name.starts_with("__bigText") && name != "_parent" && name != "_root" && name != "_level0") children.push_back(child);
    });
    for (auto& child : children) Mark(child, visited, depth + 1);
}
bool Geometry(RE::GFxValue& value, RE::GFxMovie* movie, RE::GFxValue& state)
{
    if (value.GetMember("__bigTextWidget", &state) && state.IsObject()) return true;
    movie->CreateObject(&state);
    for (auto key : {"_x", "_y", "_xscale", "_yscale", "_width", "_height"}) {
        auto n = Number(value, key);
        if (!n || !state.SetMember(key, RE::GFxValue(*n))) return false;
    }
    return value.SetMember("__bigTextWidget", state);
}
void Transform(RE::GFxValue& value, RE::GFxValue& state, double factor, double ax, double ay)
{
    RE::GFxValue::DisplayInfo info;
    info.SetScale(*Number(state, "_xscale") * factor, *Number(state, "_yscale") * factor);
    info.SetPosition(AnchoredPosition(*Number(state, "_x"), ax, factor), AnchoredPosition(*Number(state, "_y"), ay, factor));
    value.SetDisplayInfo(info);
}
void Unit(RE::GFxValue value, RE::GFxMovie* movie, double factor, double right, double bottom, std::vector<RE::GFxValue>& visited)
{
    if (std::find(visited.begin(), visited.end(), value) != visited.end()) return;
    AlignButtonArt(value, movie, factor);
    RE::GFxValue state;
    if (!Geometry(value, movie, state)) return;
    Transform(value, state, factor, *Number(state, "_x") + right * *Number(state, "_width"),
        *Number(state, "_y") + bottom * *Number(state, "_height"));
    Mark(value, visited);
}
void JournalButtons(RE::GFxValue& footer, RE::GFxMovie* movie, double factor, std::vector<RE::GFxValue>& visited)
{
    RE::GFxValue row;
    if (!footer.HasMember("SetMode") || !footer.HasMember("InitBar") || !Display(footer, "ButtonRect", row) ||
        std::find(visited.begin(), visited.end(), row) != visited.end()) return;
    for (const char* name : {"Button1", "Button2"}) {
        RE::GFxValue button;
        if (Display(row, name, button)) AlignButtonArt(button, movie, factor);
    }
    // The journal pages alias these same buttons. Own the complete row before
    // walking pages so no alias scales an individual label/button a second time.
    Unit(row, movie, factor, 0, 0, visited);
}
void JournalTabs(RE::GFxValue& node, RE::GFxMovie* movie, double factor, std::vector<RE::GFxValue>& visited)
{
    if (!node.HasMember("SwitchPageToFront") || !node.HasMember("QuestsTab")) return;
    for (const char* name : {"QuestsTab", "StatsTab", "SystemTab"}) {
        RE::GFxValue tab, field, state, fonts;
        if (!Display(node, name, tab) || std::find(visited.begin(), visited.end(), tab) != visited.end()) continue;
        // Own the native radio button, including timeline-created selection
        // arrows and the hit region, before any textField alias is resized.
        if (!Display(tab, "textField", field) || !Geometry(tab, movie, state)) continue;
        if (field.GetMember("__bigTextFontState", &fonts) && fonts.IsObject()) ResizeTextFonts(field, fonts, movie, 1);
        if (!Number(state, "tabCentreX")) {
            const auto x = Number(field, "_x"), y = Number(field, "_y"), w = Number(field, "_width");
            RE::GFxValue metrics;
            const RE::GFxValue zero(0);
            if (!x || !y || !w) continue;
            double centreY = *y + 16;
            if (field.Invoke("getLineMetrics", &metrics, &zero, 1) && metrics.IsObject())
                centreY = *y + 2 + (Number(metrics, "ascent").value_or(22) + Number(metrics, "descent").value_or(4)) / 2;
            state.SetMember("tabCentreX", RE::GFxValue(*x + *w / 2));
            state.SetMember("tabCentreY", RE::GFxValue(centreY));
        }
        Transform(tab, state, factor,
            *Number(state, "_x") + *Number(state, "tabCentreX") * *Number(state, "_xscale") / 100,
            *Number(state, "_y") + *Number(state, "tabCentreY") * *Number(state, "_yscale") / 100);
        JournalTabConstraints(tab, field, factor);
        Mark(tab, visited);
    }
}
// MovieClip origins need not be at their visible top-left. Item cards in
// particular use centered artwork, so x + width is not their right edge.
void BoundsUnit(RE::GFxValue value, RE::GFxMovie* movie, double factor, double horizontal, double vertical,
    std::vector<RE::GFxValue>& visited, double maximumWidth = 0)
{
    if (std::find(visited.begin(), visited.end(), value) != visited.end()) return;
    RE::GFxValue state;
    if (!Geometry(value, movie, state)) return;
    // Claim the complete group even while it is on an empty initialization
    // frame, otherwise the text pass can scale its children before we capture.
    Mark(value, visited);
    const auto bounds = RememberWidgetBounds(value, state, [&] { Transform(value, state, 1, 0, 0); });
    if (!bounds) return;
    const double width = (bounds->right - bounds->left) * std::abs(*Number(state, "_xscale")) / 100;
    if (maximumWidth > 0 && width > 0) factor = std::clamp(maximumWidth / width, 1.0, factor);
    const double ax = *Number(state, "_x") + (bounds->left + (bounds->right - bounds->left) * horizontal) * *Number(state, "_xscale") / 100;
    const double ay = *Number(state, "_y") + (bounds->top + (bounds->bottom - bounds->top) * vertical) * *Number(state, "_yscale") / 100;
    Transform(value, state, factor, ax, ay);
}
std::optional<double> ConvertX(RE::GFxValue& from, RE::GFxValue& to, RE::GFxMovie* movie, double x)
{
    RE::GFxValue point, ignored;
    movie->CreateObject(&point);
    point.SetMember("x", RE::GFxValue(x)); point.SetMember("y", RE::GFxValue(0.0));
    if (!from.Invoke("localToGlobal", &ignored, &point, 1) || !to.Invoke("globalToLocal", &ignored, &point, 1)) return {};
    return Number(point, "x");
}
std::optional<double> ConvertY(RE::GFxValue& from, RE::GFxValue& to, RE::GFxMovie* movie, double y)
{
    RE::GFxValue point, ignored;
    movie->CreateObject(&point);
    point.SetMember("x", RE::GFxValue(0.0)); point.SetMember("y", RE::GFxValue(y));
    if (!from.Invoke("localToGlobal", &ignored, &point, 1) || !to.Invoke("globalToLocal", &ignored, &point, 1)) return {};
    return Number(point, "y");
}
std::optional<std::pair<double, double>> ToGlobal(RE::GFxValue& from, RE::GFxMovie* movie, double x, double y)
{
    RE::GFxValue point, ignored;
    movie->CreateObject(&point);
    point.SetMember("x", RE::GFxValue(x)); point.SetMember("y", RE::GFxValue(y));
    if (!from.Invoke("localToGlobal", &ignored, &point, 1)) return {};
    const auto gx = Number(point, "x"), gy = Number(point, "y");
    if (!gx || !gy) return {};
    return std::pair{*gx, *gy};
}
void InventoryCard(RE::GFxValue& node, RE::GFxMovie* movie, double factor, std::vector<RE::GFxValue>& visited)
{
    RE::GFxValue lists, card, holder, parent, state;
    const bool skyUI = Display(node, "inventoryLists", lists);
    if (!skyUI && !Display(node, "InventoryLists_mc", lists)) return;
    if (!(Display(node, "itemCard", card) || Display(node, "ItemCard_mc", card)) ||
        !card.HasMember("GetItemName") || !ItemCardContainer(card, holder, parent) ||
        std::find(visited.begin(), visited.end(), card) != visited.end()) return;
    // SkyUI positions its floating card after loading its user configuration.
    // Claim the children now, but leave that initial native positioning alone.
    RE::GFxValue positioned;
    if (skyUI && node.GetMember("_bItemCardPositioned", &positioned) && positioned.IsBool() && !positioned.GetBool()) {
        Mark(card, visited);
        Mark(holder, visited);
        return;
    }
    Mark(holder, visited);
    RE::GFxValue fadedIn;
    if ((!holder.GetMember("__bigTextWidget", &state) || !state.IsObject()) &&
        card.GetMember("bFadedIn", &fadedIn) && fadedIn.IsBool() && !fadedIn.GetBool()) return;
    // Wait until the first shown item, after native PositionElements has placed
    // the holder. Do not cache its temporary position from menu construction.
    if (!Geometry(holder, movie, state)) return;
    // The card's authored geometry remains untouched, including while hidden.
    // Its bounds are measured in its own space every tick, but only a
    // measurement that holds still for several ticks replaces the one in use:
    // - a per-frame cache could keep a mid-update measurement while the list
    //   was held scrolling, leaving the card small (1.0.1-test2);
    // - using every tick's measurement made the card drift and pulse with the
    //   card's own animation (1.0.1-test3).
    RE::GFxValue measured;
    if (!card.Invoke("getBounds", &measured, &card, 1) || !measured.IsObject()) return;
    const auto mLeft = Number(measured, "xMin"), mTop = Number(measured, "yMin");
    const auto mRight = Number(measured, "xMax"), mBottom = Number(measured, "yMax");
    if (!mLeft || !mTop || !mRight || !mBottom || *mRight - *mLeft <= .01 || *mBottom - *mTop <= .01) return;
    const WidgetBounds sample{*mLeft, *mTop, *mRight, *mBottom};
    // What the card shows: its timeline frame (item type) and the item name.
    std::string key = std::to_string(Number(card, "_currentframe").value_or(0));
    RE::GFxValue nameClip, nameField, nameText;
    if (Display(card, "ItemText", nameClip) && Display(nameClip, "ItemTextField", nameField) &&
        nameField.GetMember("text", &nameText) && nameText.IsString()) key += nameText.GetString();
    const auto adopted = AdoptStableBounds(state, sample, key);
    const auto* bounds = &adopted;
    const double sx = *Number(state, "_xscale") / 100;
    const double sy = *Number(state, "_yscale") / 100;
    if (sx <= 0 || sy <= 0) return;
    const double cardSX = Number(card, "_xscale").value_or(100) / 100;
    const double cardSY = Number(card, "_yscale").value_or(100) / 100;
    const double cardX = Number(card, "_x").value_or(0), cardY = Number(card, "_y").value_or(0);
    const double left = *Number(state, "_x") + (cardX + bounds->left * cardSX) * sx;
    const double right = *Number(state, "_x") + (cardX + bounds->right * cardSX) * sx;
    std::optional<double> limitLeft;
    if (skyUI) {
        RE::GFxValue content, x, width;
        if (lists.Invoke("getContentBounds", &content) && content.IsArray() &&
            content.GetElement(0, &x) && x.IsNumber() && content.GetElement(2, &width) && width.IsNumber())
            limitLeft = ConvertX(lists, parent, movie, x.GetNumber() + width.GetNumber() + 25);
    } else {
        RE::GFxValue holder, background, box;
        if (Display(lists, "ItemsListHolder", holder)) {
            if (!Display(holder, "ListBackground", background)) background = holder;
            if (background.Invoke("getBounds", &box, &parent, 1) && box.IsObject()) limitLeft = Number(box, "xMax");
        }
    }
    RE::GFxValue root, visible, safe;
    std::optional<double> limitRight;
    if (movie->GetVariable(&root, "_root") && root.IsDisplayObject() &&
        movie->GetVariable(&visible, "Stage.visibleRect") && visible.IsObject()) {
        const auto x = Number(visible, "x"), width = Number(visible, "width");
        double margin = 16;
        if (movie->GetVariable(&safe, "Stage.safeRect") && safe.IsObject()) margin += Number(safe, "x").value_or(0);
        if (x && width) limitRight = ConvertX(root, parent, movie, *x + *width - margin);
    }
    const double top = *Number(state, "_y") + (cardY + bounds->top * cardSY) * sy;
    const double bottom = *Number(state, "_y") + (cardY + bounds->bottom * cardSY) * sy;
    // The menu's button bar and the top of the screen bound the card vertically.
    std::optional<double> limitTop, limitBottom;
    RE::GFxValue bar;
    if (Display(node, "BottomBar_mc", bar) || Display(node, "bottomBar", bar))
        if (auto y = ConvertY(bar, parent, movie, 0)) limitBottom = *y - 8;
    if (root.IsDisplayObject() && visible.IsObject()) {
        const auto y = Number(visible, "y"), height = Number(visible, "height");
        if (y) limitTop = ConvertY(root, parent, movie, *y + 16);
        if (y && height && !limitBottom) limitBottom = ConvertY(root, parent, movie, *y + *height - 16);
    }
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const double hLow = limitLeft ? *limitLeft + 12 : nan, hHigh = limitRight ? *limitRight : nan;
    const double vLow = limitTop.value_or(nan), vHigh = limitBottom.value_or(nan);
    // 1.0.1-test6: growing upward from its bottom edge pushed the card's title
    // under the 3D item. It now grows right and down (Maria's request), up to
    // the screen edge and the button bar, and only slides up/left from there.
    const double scale = (std::min)(FitPanelScale(factor, left, right, hLow, hHigh),
        FitPanelScale(factor, top, bottom, vLow, vHigh));
    const double ax = PlacePanelAxis(scale, left, right, hLow, hHigh, 0);
    const double ay = PlacePanelAxis(scale, top, bottom, vLow, vHigh, 0);
    Transform(holder, state, scale, ax, ay);
    if (skyUI) return; // SkyUI places its 3D item from its own settings.
    // Move the 3D item with the card: right with the card's centre, and up by
    // however far the card's top had to rise to stay above the button bar.
    const double newTop = ay + (top - ay) * scale;
    const double newCentre = ax + ((left + right) / 2 - ax) * scale;
    const auto from = ToGlobal(parent, movie, (left + right) / 2, top);
    const auto to = ToGlobal(parent, movie, newCentre, (std::min)(top, newTop));
    const auto height = visible.IsObject() ? Number(visible, "height") : std::nullopt;
    if (from && to && height) SetItem3DOffset(to->first - from->first, from->second - to->second, *height);
}
void SkillsLayout(RE::GFxValue& node, RE::GFxMovie* movie, double factor, std::vector<RE::GFxValue>& visited)
{
    RE::GFxValue description, ring, footer, top;
    if (!Display(node, "DescriptionCardInstance", description) ||
        !Display(node, "AnimatingSkillTextInstance", ring) ||
        !Display(node, "BottomBarInstance", footer)) return;
    // Scale the complete card upward from its bottom so wrapped text does not
    // grow down into the health/magicka/stamina bar.
    BoundsUnit(description, movie, factor, .5, 1, visited, 1200);
    BoundsUnit(footer, movie, factor, .5, 1, visited, 1200);
    RE::GFxValue cardBounds, footerBounds;
    double bottomAnchor = 720, shift = 0;
    if (description.Invoke("getBounds", &cardBounds, &node, 1) && cardBounds.IsObject() &&
        footer.Invoke("getBounds", &footerBounds, &node, 1) && footerBounds.IsObject()) {
        if (auto bottom = Number(cardBounds, "yMax")) {
            bottomAnchor = *bottom;
            if (auto topEdge = Number(footerBounds, "yMin"); topEdge && factor > 1)
                shift = (std::min)(0.0, *topEdge - 12 - *bottom);
        }
    }
    if (auto y = Number(description, "_y")) description.SetMember("_y", RE::GFxValue(*y + shift));
    RE::GFxValue state;
    if (Geometry(ring, movie, state)) {
        // Native skill positions are a 1280-wide carousel centered on 640.
        // Scale its spacing and labels together; leave each animated child alone.
        Transform(ring, state, factor, *Number(state, "_x") + 640 * *Number(state, "_xscale") / 100,
            bottomAnchor);
        if (auto y = Number(ring, "_y")) ring.SetMember("_y", RE::GFxValue(*y + shift));
        Mark(ring, visited);
    }
    // Preserve the shared layout of meter labels, values, and bars.
    if (Display(node, "TopPlayerInfo", top)) BoundsUnit(top, movie, factor, .5, 0, visited, 1200);
}
void Confirmation(RE::GFxValue& parent, RE::GFxValue panel, RE::GFxMovie* movie, double factor, std::vector<RE::GFxValue>& visited)
{
    if (std::find(visited.begin(), visited.end(), panel) != visited.end()) return;
    RE::GFxValue text, field, fonts;
    if (Display(panel, "ConfirmText", text) && Display(text, "textField", field) &&
        field.GetMember("__bigTextFontState", &fonts) && fonts.IsObject()) ResizeTextFonts(field, fonts, movie, 1);
    if (ReflowJournalConfirmation(parent, panel, movie, factor)) { Mark(panel, visited); return; }
    RE::GFxValue state, bounds, parentBounds;
    if (!Geometry(panel, movie, state)) return;
    if (!Number(state, "left")) {
        if (!panel.Invoke("getBounds", &bounds, &parent, 1) || !bounds.IsObject() ||
            !parent.Invoke("getBounds", &parentBounds, &parent, 1) || !parentBounds.IsObject()) return;
        auto left = Number(bounds, "xMin"), top = Number(bounds, "yMin"), right = Number(bounds, "xMax"), bottom = Number(bounds, "yMax");
        auto parentRight = Number(parentBounds, "xMax");
        if (!left || !top || !right || !bottom || !parentRight) return;
        state.SetMember("left", RE::GFxValue(*left)); state.SetMember("top", RE::GFxValue(*top));
        state.SetMember("width", RE::GFxValue(*right - *left)); state.SetMember("height", RE::GFxValue(*bottom - *top));
        state.SetMember("availableWidth", RE::GFxValue((std::max)(*right - *left, *parentRight - *left - 16)));
        state.SetMember("availableHeight", RE::GFxValue((std::max)(*bottom - *top, 470 - *top - 12)));
    }
    const double fitted = FitWidgetScale(factor, *Number(state, "width"), *Number(state, "height"),
        *Number(state, "availableWidth"), *Number(state, "availableHeight"));
    Transform(panel, state, fitted, *Number(state, "left"), *Number(state, "top"));
    Mark(panel, visited);
}
void MapFooter(RE::GFxValue& node, RE::GFxMovie* movie, double factor, std::vector<RE::GFxValue>& visited)
{
    RE::GFxValue date, dateState;
    if (!node.HasMember("PlayerLocButton") || !node.HasMember("LocalMapButton") ||
        !Display(node, "DateText", date) || !Geometry(date, movie, dateState)) return;
    struct Button { RE::GFxValue clip, state; double left, top, width, height; };
    std::vector<Button> buttons;
    double left = *Number(dateState, "_x"), bottom = *Number(dateState, "_y") + *Number(dateState, "_height");
    const double right = *Number(dateState, "_x") + *Number(dateState, "_width");
    for (auto key : {"LeftButton", "RightButton", "JournalButton", "PlayerLocButton", "LocalMapButton"}) {
        RE::GFxValue child, state, visible, bounds;
        if (!Display(node, key, child) || std::find(visited.begin(), visited.end(), child) != visited.end()) continue;
        visited.push_back(child); // The map adapter never walks inside these groups.
        if (!Geometry(child, movie, state)) continue;
        Transform(child, state, 1, 0, 0);
        if (!child.GetMember("_visible", &visible) || !visible.IsBool() || !visible.GetBool()) continue;
        if (!child.Invoke("getBounds", &bounds, &node, 1) || !bounds.IsObject()) continue;
        auto x = Number(bounds, "xMin"), y = Number(bounds, "yMin"), r = Number(bounds, "xMax"), b = Number(bounds, "yMax");
        if (!x || !y || !r || !b) continue;
        left = (std::min)(left, *x); bottom = (std::max)(bottom, *b);
        buttons.push_back({child, state, *x, *y, *r - *x, *b - *y});
    }
    Transform(date, dateState, factor, right, bottom);
    visited.push_back(date);
    if (factor == 1 || buttons.empty()) return;
    std::sort(buttons.begin(), buttons.end(), [](const Button& a, const Button& b) { return a.left < b.left; });
    double rowHeight = 0;
    for (const auto& b : buttons) rowHeight = (std::max)(rowHeight, b.height * factor);
    double x = left, y = bottom - rowHeight;
    for (auto& b : buttons) {
        const double fitted = FitWidgetScale(factor, b.width, b.height, right - left, rowHeight);
        if (x > left && x + b.width * fitted > right) { x = left; y -= rowHeight + 12; }
        Transform(b.clip, b.state, fitted, b.left, b.top);
        b.clip.SetMember("_x", RE::GFxValue(Number(b.clip, "_x").value_or(0) + x - b.left));
        b.clip.SetMember("_y", RE::GFxValue(Number(b.clip, "_y").value_or(0) + y - b.top));
        x += b.width * fitted + 12;
    }
    date.SetMember("_y", RE::GFxValue(y - 12 - *Number(dateState, "_height") * factor));
}
// Lockpicking bottom bar: the three prompts sit at fixed x positions. Enlarged
// prompts ran into the next key icon (1.0.1-test6), so push each one right of
// the previous prompt's text. Native positions are kept and restored at 100%.
void LockpickingButtons(RE::GFxValue& row, double factor)
{
    double previousRight = 0;
    bool first = true;
    for (const char* name : {"RotatePickButton", "RotateLockButton", "ExitButton"}) {
        RE::GFxValue button, visible, nativeX, bounds, field, textWidth;
        if (!Display(row, name, button)) continue;
        if (!button.GetMember("__bigTextNativeX", &nativeX) || !nativeX.IsNumber()) {
            const auto x = Number(button, "_x");
            if (!x) continue;
            nativeX = RE::GFxValue(*x);
            if (!button.SetMember("__bigTextNativeX", nativeX)) continue;
        }
        if (button.GetMember("_visible", &visible) && visible.IsBool() && !visible.GetBool()) continue;
        const auto x = Number(button, "_x");
        if (!x || !button.Invoke("getBounds", &bounds, &row, 1) || !bounds.IsObject()) continue;
        const auto left = Number(bounds, "xMin");
        if (!left) continue;
        double target = nativeX.GetNumber();
        // getBounds includes the key art, which sits left of the clip's origin.
        if (factor > 1 && !first) target = (std::max)(target, previousRight + 8 + (*x - *left));
        if (std::abs(*x - target) > .25) button.SetMember("_x", RE::GFxValue(target));
        first = false;
        // The label box is wider than its text; measure the text itself.
        const double scale = Number(button, "_xscale").value_or(100) / 100;
        if (Display(button, "textField", field) && field.GetMember("textWidth", &textWidth) && textWidth.IsNumber())
            previousRight = target + (Number(field, "_x").value_or(0) + textWidth.GetNumber() + 4) * scale;
        else if (const auto right = Number(bounds, "xMax")) previousRight = *right + (target - *x);
    }
}
}
void ResizeMapFooter(RE::GFxValue& node, RE::GFxMovie* movie, double factor)
{
    std::vector<RE::GFxValue> visited;
    MapFooter(node, movie, factor, visited);
}
void ResizeWidgets(RE::GFxValue& node, RE::GFxMovie* movie, double factor, std::vector<RE::GFxValue>& visited)
{
    JournalTabs(node, movie, factor, visited);
    // SystemPage aliases its confirmation text. Claim the full prompt at the
    // journal root, before PageArray or those aliases can visit individual text.
    RE::GFxValue systemFader, systemPage, systemConfirmation;
    if (Display(node, "SystemFader", systemFader) && Display(systemFader, "Page_mc", systemPage) &&
        Display(systemPage, "ConfirmPanel", systemConfirmation))
        Confirmation(systemPage, systemConfirmation, movie, factor, visited);
    RE::GFxValue journalFooter;
    if (Display(node, "BottomBar_mc", journalFooter) || Display(node, "BottomBar", journalFooter))
        JournalButtons(journalFooter, movie, factor, visited);
    JournalButtons(node, movie, factor, visited);
    InventoryCard(node, movie, factor, visited);
    SkillsLayout(node, movie, factor, visited);
    MapFooter(node, movie, factor, visited);
    // StartMenu owns separate prompt clips and a shared button row, unlike
    // SystemPage's enclosing ConfirmPanel. Keep the row's bottom edge fixed.
    if (node.HasMember("ShowConfirmScreen") && node.HasMember("SaveLoadConfirmText")) {
        RE::GFxValue confirming, row, bounds, anchor;
        const bool active = node.Invoke("isConfirming", &confirming) && confirming.IsBool() && confirming.GetBool();
        if (active && Display(node, "ButtonRect", row) && Geometry(row, movie, anchor) && !Number(anchor, "confirmBottom") &&
            row.Invoke("getBounds", &bounds, &node, 1) && bounds.IsObject()) {
            auto left = Number(bounds, "xMin"), right = Number(bounds, "xMax"), bottom = Number(bounds, "yMax");
            if (left && right && bottom) {
                anchor.SetMember("confirmCenter", RE::GFxValue((*left + *right) / 2));
                anchor.SetMember("confirmBottom", RE::GFxValue(*bottom));
            }
        }
        for (auto key : {"ConfirmPanel_mc", "SaveLoadConfirmText", "ButtonRect"}) {
            RE::GFxValue child, visible, geometry;
            if (!Display(node, key, child)) continue;
            const bool shown = child.GetMember("_visible", &visible) && visible.IsBool() && visible.GetBool();
            if (active && shown && anchor.IsObject() && Number(anchor, "confirmBottom") && Geometry(child, movie, geometry))
                Transform(child, geometry, factor, *Number(anchor, "confirmCenter"), *Number(anchor, "confirmBottom"));
            Mark(child, visited);
        }
    }
    RE::GFxValue date;
    if (Display(node, "DateText", date)) Unit(date, movie, factor, 1, 1, visited);
    RE::GFxValue confirmation;
    if (Display(node, "ConfirmPanel", confirmation)) Confirmation(node, confirmation, movie, factor, visited);
    RE::GFxValue name, state;
    // HUD rollover is four siblings, including an image-bearing key field.
    if (Display(node, "RolloverNameInstance", name) && node.HasMember("ActivateButton_tf") && Geometry(name, movie, state)) {
        const double ax = *Number(state, "_x") + *Number(state, "_width") / 2;
        const double ay = *Number(state, "_y");
        for (auto key : {"RolloverNameInstance", "ActivateButton_tf", "RolloverInfoInstance", "GrayBarInstance"}) {
            RE::GFxValue child, geometry;
            if (Display(node, key, child) && Geometry(child, movie, geometry)) {
                if (std::string_view(key) == "ActivateButton_tf") {
                    // HUDMenu positions the key from the first line's alignment
                    // offset whenever the target changes. Keep that behavior in
                    // original coordinates before scaling the whole group.
                    RE::GFxValue metrics;
                    const RE::GFxValue firstLine(0);
                    if (name.Invoke("getLineMetrics", &metrics, &firstLine, 1) && metrics.IsObject())
                        if (auto offset = Number(metrics, "x"))
                            geometry.SetMember("_x", RE::GFxValue(*Number(state, "_x") + *offset - 103));
                }
                Transform(child, geometry, factor, ax, ay);
                Mark(child, visited);
            }
        }
    }
    for (auto key : {"ItemCard_mc", "itemCard"}) {
        RE::GFxValue child, holder, parent;
        // The 3D preview stays on the card's authored centre. Anchoring the
        // right edge moves the enlarged title left by half the added width.
        if (Display(node, key, child) && child.HasMember("GetItemName") && ItemCardContainer(child, holder, parent))
            BoundsUnit(holder, movie, factor, .5, 1, visited);
    }
    for (auto key : {"PlayerInfoCard_mc", "playerInfoCard"}) {
        RE::GFxValue child;
        if (Display(node, key, child)) BoundsUnit(child, movie, factor, 1, 1, visited);
    }
    RE::GFxValue quit;
    if (Display(node, "PCQuitPanel", quit)) Unit(quit, movie, factor, 0, 0, visited);
    RE::GFxValue panel;
    if (Display(node, "buttonPanel", panel)) Unit(panel, movie, factor, 0, 0, visited);
    // Vanilla footer buttons use an array and compute spacing in local units.
    RE::GFxValue buttons;
    if (node.HasMember("PositionButtons") && node.GetMember("Buttons", &buttons) && buttons.IsArray()) {
        for (std::uint32_t i = 0; i < buttons.GetArraySize() && i < 64; ++i) {
            RE::GFxValue child, geometry;
            if (buttons.GetElement(i, &child) && child.IsDisplayObject() && Geometry(child, movie, geometry)) {
                AlignButtonArt(child, movie, factor);
                Transform(child, geometry, 1, 0, 0);
            }
        }
        node.Invoke("PositionButtons");
        const double ax = Number(node, "iLeftOffset").value_or(0);
        for (std::uint32_t i = 0; i < buttons.GetArraySize() && i < 64; ++i) {
            RE::GFxValue child, geometry;
            if (buttons.GetElement(i, &child) && child.IsDisplayObject() && Geometry(child, movie, geometry)) {
                if (auto x = Number(child, "_x")) geometry.SetMember("_x", RE::GFxValue(*x));
                Transform(child, geometry, factor, ax, *Number(geometry, "_y"));
                Mark(child, visited);
            }
        }
    }
    // Book/dialogue/other compact button rows; their symbols and labels share scale.
    RE::GFxValue row;
    if (Display(node, "ButtonRect", row) && !node.HasMember("GetItemName")) Unit(row, movie, factor, 0, 0, visited);
    std::vector<RE::GFxValue> standaloneButtons;
    node.VisitMembers([&](const char* key, const RE::GFxValue& child) {
        const std::string_view name(key ? key : "");
        if (name != "_parent" && name != "_root" && name != "_level0" && child.IsDisplayObject() &&
            child.HasMember("RefreshArt") && child.HasMember("SetPlatform")) standaloneButtons.push_back(child);
    });
    for (auto& button : standaloneButtons) Unit(button, movie, factor, 0, 0, visited);
    if (node.HasMember("RotatePickButton") && node.HasMember("RotateLockButton")) LockpickingButtons(node, factor);
}
}



