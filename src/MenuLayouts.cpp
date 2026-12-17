#include "MenuLayouts.h"
#include "FontResize.h"
#include "WidgetBounds.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <optional>
#include <string>
#include <string_view>

namespace bigtext {
namespace {
std::optional<double> Number(RE::GFxValue& value, const char* key)
{
    RE::GFxValue result;
    if (!value.GetMember(key, &result) || !result.IsNumber() || !std::isfinite(result.GetNumber())) return {};
    return result.GetNumber();
}
void Set(RE::GFxValue& value, const char* key, double number) { value.SetMember(key, RE::GFxValue(number)); }
bool Display(RE::GFxValue& value, const char* key, RE::GFxValue& result)
{
    return value.GetMember(key, &result) && result.IsDisplayObject();
}
void Mark(RE::GFxValue& value, std::vector<RE::GFxValue>& visited)
{
    if (std::find(visited.begin(), visited.end(), value) == visited.end()) visited.push_back(value);
}
struct Rect { double left, top, right, bottom; };
std::optional<Rect> Bounds(RE::GFxValue& value, RE::GFxValue& space)
{
    RE::GFxValue bounds;
    if (!value.Invoke("getBounds", &bounds, &space, 1) || !bounds.IsObject()) return {};
    auto l = Number(bounds, "xMin"), t = Number(bounds, "yMin"), r = Number(bounds, "xMax"), b = Number(bounds, "yMax");
    if (!l || !t || !r || !b || *r <= *l || *b <= *t) return {};
    return Rect{*l, *t, *r, *b};
}
bool Geometry(RE::GFxValue& value, RE::GFxMovie* movie, RE::GFxValue& state)
{
    if (value.GetMember("__bigTextMenuGeometry", &state) && state.IsObject()) return true;
    const auto x = Number(value, "_x"), y = Number(value, "_y"), sx = Number(value, "_xscale"), sy = Number(value, "_yscale");
    const auto width = Number(value, "_width"), height = Number(value, "_height");
    // Do not freeze a timeline's zero-scale reveal frame as its baseline.
    if (!x || !y || !sx || !sy || !width || !height || std::abs(*sx) < .01 || std::abs(*sy) < .01) return false;
    movie->CreateObject(&state);
    Set(state, "_x", *x); Set(state, "_y", *y); Set(state, "_xscale", *sx); Set(state, "_yscale", *sy);
    Set(state, "_width", *width); Set(state, "_height", *height);
    for (const char* key : {"autoSize", "wordWrap", "multiline", "textAutoSize", "verticalAutoSize"}) {
        RE::GFxValue original;
        if (value.GetMember(key, &original)) state.SetMember(key, original);
    }
    return value.SetMember("__bigTextMenuGeometry", state);
}
void Transform(RE::GFxValue& value, RE::GFxValue& state, double factor, double ax, double ay)
{
    RE::GFxValue::DisplayInfo info;
    info.SetScale(*Number(state, "_xscale") * factor, *Number(state, "_yscale") * factor);
    info.SetPosition(ax + (*Number(state, "_x") - ax) * factor,
        ay + (*Number(state, "_y") - ay) * factor);
    value.SetDisplayInfo(info);
}
void RestoreText(RE::GFxValue& field, RE::GFxValue& geometry, RE::GFxMovie* movie)
{
    RE::GFxValue fonts;
    if (field.GetMember("__bigTextFontState", &fonts) && fonts.IsObject()) ResizeTextFonts(field, fonts, movie, 1);
    // Width/height are restored while auto-size is disabled to avoid a restore
    // moving the field's origin before we restore its authored position.
    field.SetMember("autoSize", RE::GFxValue("none"));
    Set(field, "_width", *Number(geometry, "_width")); Set(field, "_height", *Number(geometry, "_height"));
    for (const char* key : {"wordWrap", "multiline", "textAutoSize", "verticalAutoSize", "autoSize"}) {
        RE::GFxValue original;
        if (geometry.GetMember(key, &original)) field.SetMember(key, original);
    }
    Transform(field, geometry, 1, 0, 0);
}
// The layout owns these text fields, including their bounds. Reflow happens after
// font mutation, so a cached height never lets one label grow into the next one.
double FlowText(RE::GFxValue& field, RE::GFxValue& geometry, RE::GFxMovie* movie,
    double factor, double width, double x, double y)
{
    RE::GFxValue fonts;
    if (!field.GetMember("__bigTextFontState", &fonts) || !fonts.IsObject()) {
        movie->CreateObject(&fonts);
        field.SetMember("__bigTextFontState", fonts);
    }
    ResizeTextFonts(field, fonts, movie, factor);
    field.SetMember("autoSize", RE::GFxValue("none"));
    field.SetMember("textAutoSize", RE::GFxValue("none"));
    field.SetMember("verticalAutoSize", RE::GFxValue("none"));
    field.SetMember("wordWrap", RE::GFxValue(true));
    field.SetMember("multiline", RE::GFxValue(true));
    Set(field, "_width", width);
    Set(field, "_x", x); Set(field, "_y", y);
    const double height = (std::max)(8.0, Number(field, "textHeight").value_or(*Number(geometry, "_height") * factor) + 6);
    Set(field, "_height", height);
    return height;
}
void SaveInformation(RE::GFxValue& panel, RE::GFxMovie* movie, double factor, std::vector<RE::GFxValue>& visited)
{
    RE::GFxValue information, infoGeometry, list;
    if (!Display(panel, "PlayerInfoText", information) || !Display(panel, "List_mc", list) ||
        !Geometry(information, movie, infoGeometry)) return;
    std::array<RE::GFxValue, 3> fields, geometry;
    constexpr std::array keys{"textField", "PlayTimeText", "DateText"};
    for (std::size_t i = 0; i < keys.size(); ++i)
        if (!Display(information, keys[i], fields[i]) || !Geometry(fields[i], movie, geometry[i])) return;
    Mark(information, visited);
    for (auto& field : fields) Mark(field, visited);
    // The frame and loaded image are siblings. Scaling ScreenShotRect_mc alone
    // leaves the actual ScreenshotHolder image covering the first metadata row.
    std::array<RE::GFxValue, 2> screenshots, screenshotGeometry;
    std::array<bool, 2> hasScreenshot{};
    constexpr std::array screenshotKeys{"ScreenShotRect_mc", "ScreenshotHolder"};
    for (std::size_t i = 0; i < screenshots.size(); ++i) {
        hasScreenshot[i] = Display(panel, screenshotKeys[i], screenshots[i]) && Geometry(screenshots[i], movie, screenshotGeometry[i]);
        if (hasScreenshot[i]) {
            Mark(screenshots[i], visited);
            Transform(screenshots[i], screenshotGeometry[i], 1, 0, 0);
        }
    }
    if (factor == 1) {
        for (std::size_t i = 0; i < fields.size(); ++i) RestoreText(fields[i], geometry[i], movie);
        Transform(information, infoGeometry, 1, 0, 0);
        return;
    }
    const double width = *Number(geometry[0], "_width");
    auto flow = [&](double size) {
        double y = *Number(geometry[0], "_y");
        for (std::size_t i = 0; i < fields.size(); ++i)
            y += FlowText(fields[i], geometry[i], movie, size, width, *Number(geometry[0], "_x"), y) + 5;
        return y - 5;
    };
    double height = flow(factor);
    const double listTop = Number(list, "_y").value_or(*Number(infoGeometry, "_y") + height + 12);
    const double bottom = listTop - 12;
    double top = *Number(infoGeometry, "_y");
    if (hasScreenshot[0] || hasScreenshot[1]) {
        // Save metadata gains vertical room by reducing the preview image, not
        // by pushing dates into the save list or scaling it outside its column.
        const auto bounds = Bounds(screenshots[hasScreenshot[0] ? 0 : 1], panel);
        if (bounds) {
            const double imageHeight = bounds->bottom - bounds->top;
            const double minimumTop = bounds->top + imageHeight * .3 + 8;
            const double available = (std::max)(1.0, bottom - minimumTop);
            if (height > available) height = flow((std::max)(1.0, factor * available / height));
            top = (std::min)(top, bottom - height);
            const double imageScale = std::clamp((top - 8 - bounds->top) / imageHeight, .1, 1.0);
            for (std::size_t i = 0; i < screenshots.size(); ++i)
                if (hasScreenshot[i]) Transform(screenshots[i], screenshotGeometry[i], imageScale,
                    (bounds->left + bounds->right) / 2, bounds->top);
        }
    }
    Set(information, "_y", top);
}
// Enlarge glyphs inside a text box whose size and position the menu owns.
// The box keeps the authored height it had when first seen (no autoSize growth).
// shrink=false: overflow scrolls in a native scrolling component.
// shrink=true: overflow shrinks back toward the native size to fit the box.
void ResizeInPlace(RE::GFxValue& field, RE::GFxMovie* movie, double factor, bool shrink, double heightScale = 1)
{
    RE::GFxValue fonts, saved, value;
    if (!field.GetMember("__bigTextFontState", &fonts) || !fonts.IsObject()) {
        if (factor == 1) return;
        movie->CreateObject(&fonts);
        if (!field.SetMember("__bigTextFontState", fonts)) return;
    }
    if (!fonts.GetMember("panelHeight", &saved)) {
        for (const char* key : {"textAutoSize", "autoSize"}) {
            if (field.GetMember(key, &value) && value.IsString())
                fonts.SetMember((std::string("panel_") + key).c_str(), value);
        }
        if (const auto height = Number(field, "_height")) Set(fonts, "panelHeight", *height);
        else return;
    }
    if (factor == 1) {
        for (const char* key : {"textAutoSize", "autoSize"}) {
            if (fonts.GetMember((std::string("panel_") + key).c_str(), &saved) && saved.IsString())
                field.SetMember(key, saved);
        }
    } else {
        field.SetMember("autoSize", RE::GFxValue("none"));
        field.SetMember("textAutoSize", RE::GFxValue(shrink ? "shrink" : "none"));
    }
    if (const auto height = Number(fonts, "panelHeight")) {
        const double target = *height * (factor == 1 ? 1 : heightScale);
        if (const auto current = Number(field, "_height"); !current || std::abs(*current - target) > .25)
            Set(field, "_height", target);
    }
    ResizeTextFonts(field, fonts, movie, factor, false);
}
// A text box on a bottom bar: enlarge it upward from its native bottom edge,
// so its last line stays on screen (lockpicking Lock Level / Lockpicks, 1.0.1-test6).
void GrowUpward(RE::GFxValue& field, RE::GFxMovie* movie, double factor, std::vector<RE::GFxValue>& visited)
{
    Mark(field, visited);
    const auto y = Number(field, "_y");
    ResizeInPlace(field, movie, factor, false, factor);
    RE::GFxValue fonts;
    if (!field.GetMember("__bigTextFontState", &fonts) || !fonts.IsObject()) return;
    if (!Number(fonts, "panelY")) {
        if (!y) return;
        Set(fonts, "panelY", *y);
    }
    const auto nativeY = Number(fonts, "panelY"), height = Number(fonts, "panelHeight");
    if (!nativeY || !height) return;
    const double target = *nativeY - *height * (factor - 1);
    if (const auto current = Number(field, "_y"); !current || std::abs(*current - target) > .25) Set(field, "_y", target);
}
void Promotion(RE::GFxValue& holder, RE::GFxMovie* movie, double factor, bool narrowColumn, std::vector<RE::GFxValue>& visited)
{
    RE::GFxValue background, backgroundGeometry, label, labelGeometry, field, fieldGeometry, hint, hintGeometry, list;
    if (!Display(holder, "bg_Sky10", background) || !Geometry(background, movie, backgroundGeometry) ||
        !Display(holder, "Sky10Text", label) || !Geometry(label, movie, labelGeometry) ||
        !Display(label, "EntrySky10", field) || !Geometry(field, movie, fieldGeometry) ||
        !Display(holder, "Sky10SelectionHint_mc", hint) || !Geometry(hint, movie, hintGeometry) ||
        !Display(holder, "List_mc", list)) return;
    std::array promotionChildren{background, label, hint};
    for (auto& child : promotionChildren) {
        Mark(child, visited);
        // Include the authored aliases used by StartMenu's instance variables.
        for (const char* name : {"EntrySky10", "textField", "KEY_T", "PS_Y", "DURANGO_Y", "NX_X"}) {
            RE::GFxValue descendant;
            if (Display(child, name, descendant)) Mark(descendant, visited);
        }
    }
    Transform(background, backgroundGeometry, 1, 0, 0);
    Transform(label, labelGeometry, 1, 0, 0);
    Transform(hint, hintGeometry, factor, *Number(hintGeometry, "_x"), *Number(hintGeometry, "_y"));
    if (factor == 1) { RestoreText(field, fieldGeometry, movie); return; }
    const auto backgroundBounds = Bounds(background, holder), listBounds = Bounds(list, holder);
    if (!backgroundBounds || !listBounds) return;
    if (!narrowColumn) {
        // The title-screen news panel already reserves room for the wide
        // banner; restore its authored text layout when leaving the load page.
        RestoreText(field, fieldGeometry, movie);
        const double fitted = (std::min)(factor, (std::max)(1.0, 440.0 / (backgroundBounds->right - backgroundBounds->left)));
        Transform(background, backgroundGeometry, fitted, backgroundBounds->right, backgroundBounds->bottom);
        Transform(label, labelGeometry, fitted, backgroundBounds->right, backgroundBounds->bottom);
        Transform(hint, hintGeometry, fitted, backgroundBounds->right, backgroundBounds->bottom);
        return;
    }

    // Load page: the banner sits in the narrow main-list column. Reflowing it
    // there drew two wrapped copies over each other in 1.0.1-test2. Keep the
    // authored single-line box and let larger glyphs shrink to fit it.
    Transform(hint, hintGeometry, 1, 0, 0);
    for (const char* key : {"_x", "_y", "_width"})
        if (const auto value = Number(fieldGeometry, key); value && Number(field, key) != value) Set(field, key, *value);
    for (const char* key : {"wordWrap", "multiline"}) {
        RE::GFxValue original;
        if (fieldGeometry.GetMember(key, &original)) field.SetMember(key, original);
    }
    ResizeInPlace(field, movie, factor, true);
}
void News(RE::GFxValue& node, RE::GFxMovie* movie, double factor, std::vector<RE::GFxValue>& visited)
{
    RE::GFxValue news, header, body, headerGeometry, bodyGeometry, holder, background;
    if (!Display(node, "MessageOfTheDay_mc", news) || !Display(news, "Header_tf", header) || !Display(news, "Motd_tf", body) ||
        !Geometry(header, movie, headerGeometry) || !Geometry(body, movie, bodyGeometry)) return;
    Mark(news, visited); Mark(header, visited); Mark(body, visited);
    if (factor == 1) { RestoreText(header, headerGeometry, movie); RestoreText(body, bodyGeometry, movie); return; }
    const double right = *Number(bodyGeometry, "_x") + *Number(bodyGeometry, "_width");
    const double width = (std::min)(800.0, *Number(bodyGeometry, "_width") * factor * factor);
    const double top = *Number(headerGeometry, "_y");
    double bottom = *Number(bodyGeometry, "_y") + *Number(bodyGeometry, "_height");
    if (Display(node, "MainListHolder", holder) && Display(holder, "bg_Sky10", background))
        if (const auto bounds = Bounds(background, news)) bottom = (std::min)(bottom, bounds->top - 12);
    auto flow = [&](double size) {
        const double h = FlowText(header, headerGeometry, movie, size, width, right - width, top);
        return h + 10 + FlowText(body, bodyGeometry, movie, size, width, right - width, top + h + 10);
    };
    double height = flow(factor);
    const double available = (std::max)(40.0, bottom - top);
    if (height > available) {
        const double fitted = (std::max)(1.0, factor * available / height);
        height = flow(fitted);
        // Line wrapping changes discontinuously; a second fit accounts for the
        // extra line created at a font-size boundary.
        if (height > available && fitted > 1) flow((std::max)(1.0, fitted * available / height));
    }
}
}

bool ResizeMessageBox(RE::GFxMovie* movie, double factor)
{
    RE::GFxValue panel, state;
    // MessageMenu is the authored instance in vanilla and SkyUI messagebox.swf.
    // No references to buttons, removed clips, or map objects are enumerated.
    if (!movie->GetVariable(&panel, "_root.MessageMenu") || !panel.IsDisplayObject() ||
        !Geometry(panel, movie, state)) return false;
    if (factor == 1) { Transform(panel, state, 1, 0, 0); return true; }
    // A menu can reuse this clip for a new question. Re-measure only when its
    // text/button count changes, and never use our transformed output as input.
    RE::GFxValue message, text, lastText, buttons;
    if (Display(panel, "MessageText", message) && message.GetMember("text", &text) && text.IsString()) {
        const double count = panel.GetMember("MessageButtons", &buttons) && buttons.IsArray() ? buttons.GetArraySize() : 0;
        if (!state.GetMember("messageText", &lastText) || !lastText.IsString() ||
            std::string_view(text.GetString()) != lastText.GetString() || Number(state, "buttonCount") != count) {
            Set(state, "boundsFrame", -1);
            state.SetMember("messageText", text);
            Set(state, "buttonCount", count);
        }
    }
    const auto bounds = RememberWidgetBounds(panel, state, [&] { Transform(panel, state, 1, 0, 0); });
    if (!bounds) return false;
    const double width = (bounds->right - bounds->left) * std::abs(*Number(state, "_xscale")) / 100;
    const double height = (bounds->bottom - bounds->top) * std::abs(*Number(state, "_yscale")) / 100;
    RE::GFxValue sw, sh;
    const double stageWidth = movie->GetVariable(&sw, "Stage.width") && sw.IsNumber() ? sw.GetNumber() : 1280;
    const double stageHeight = movie->GetVariable(&sh, "Stage.height") && sh.IsNumber() ? sh.GetNumber() : 720;
    const double fitted = (std::max)(1.0, (std::min)({factor, stageWidth * .9 / width, stageHeight * .8 / height}));
    // The panel origin is already at the authored screen centre. Scaling that
    // one parent enlarges its background, text, buttons, and hit regions alike.
    Transform(panel, state, fitted, *Number(state, "_x"), *Number(state, "_y"));
    return true;
}

bool PrepareMainMenu(RE::GFxValue& node, RE::GFxMovie* movie, double factor, std::vector<RE::GFxValue>& visited)
{
    RE::GFxValue holder;
    if (Display(node, "MainListHolder", holder) && node.HasMember("MessageOfTheDay_mc")) {
        RE::GFxValue state, panel, visible;
        // Own the metadata before a StartMenu alias can lead the generic pass
        // to DateText or the image independently of SaveLoadPanel_mc.
        if (Display(node, "SaveLoadPanel_mc", panel)) SaveInformation(panel, movie, factor, visited);
        bool loadPanel = false;
        if (node.GetMember("strCurrentState", &state) && state.IsString()) {
            const std::string_view current(state.GetString());
            loadPanel = current.find("SaveLoad") != std::string_view::npos || current.find("DeleteSave") != std::string_view::npos;
        } else if (Display(node, "SaveLoadPanel_mc", panel) && panel.GetMember("_visible", &visible) && visible.IsBool()) {
            loadPanel = visible.GetBool();
        }
        Promotion(holder, movie, factor, loadPanel, visited);
        News(node, movie, factor, visited);
    }
    if (node.HasMember("PlayerInfoText") && node.HasMember("List_mc")) SaveInformation(node, movie, factor, visited);
    // Confirmation prompts ("Continue from your last saved game?", "Load this
    // game?") keep their authored boxes so they cannot grow over the lists.
    for (const char* name : {"ConfirmPanel_mc", "SaveLoadConfirmText"}) {
        RE::GFxValue panel, field;
        if (!Display(node, name, panel) || !Display(panel, "textField", field)) continue;
        Mark(field, visited);
        ResizeInPlace(field, movie, factor, true);
    }
    return false;
}

void PrepareScrollingPanels(RE::GFxValue& node, RE::GFxMovie* movie, double factor, std::vector<RE::GFxValue>& visited)
{
    // TutorialMenu (tutorialmenu.swf): HelpText is a scrolling text component
    // with its own scrollbar, framed by a fixed border and the Exit button.
    // Growing its height spilled the text past the frame (1.0.1 report).
    RE::GFxValue help, field, title, buttons;
    // SE names the title HelpTitle (LE: TitleText); HelpText is a CLIK TextArea.
    if (Display(node, "HelpText", help) && Display(node, "ButtonRect", buttons) &&
        (Display(node, "HelpTitle", title) || Display(node, "TitleText", title))) {
        if (!Display(help, "textField", field)) field = help;
        RE::GFxValue type;
        if (field.GetMember("type", &type) && type.IsString() && std::string_view(type.GetString()) == "dynamic") {
            Mark(help, visited); Mark(field, visited);
            RE::GFxValue scroll, maxScroll;
            const double before = field.GetMember("scroll", &scroll) && scroll.IsNumber() ? scroll.GetNumber() : 1;
            ResizeInPlace(field, movie, factor, false);
            // Keep the reader's position valid after line count changes.
            if (field.GetMember("maxscroll", &maxScroll) && maxScroll.IsNumber() && before > maxScroll.GetNumber())
                field.SetMember("scroll", maxScroll);
        }
    }
    // LockpickingMenu (lockpickingmenu.swf).
    RE::GFxValue bar, info, row;
    // Its prompts are spaced in WidgetLayout, after the generic button pass.
    if (Display(node, "BottomBar_mc", bar) && Display(bar, "InfoRect_mc", info) && Display(bar, "ButtonRect_mc", row) &&
        row.HasMember("RotatePickButton") && info.HasMember("LockLevelText")) {
        for (const char* name : {"LockLevelText", "NumLockpicksText"}) {
            RE::GFxValue text;
            if (Display(info, name, text)) GrowUpward(text, movie, factor, visited);
        }
    }
    // Console (console.swf): PositionTextFields fixes CommandHistory between
    // CurrentSelection and CommandEntry. A taller history overlapped the input
    // line and its own bottom lines (1.0.1 report).
    RE::GFxValue history, entry, selection;
    if (Display(node, "CommandHistory", history) && Display(node, "CommandEntry", entry) &&
        Display(node, "CurrentSelection", selection)) {
        Mark(history, visited);
        RE::GFxValue scroll, maxScroll;
        const bool atBottom = !history.GetMember("scroll", &scroll) || !scroll.IsNumber() ||
            !history.GetMember("maxscroll", &maxScroll) || !maxScroll.IsNumber() ||
            scroll.GetNumber() >= maxScroll.GetNumber();
        ResizeInPlace(history, movie, factor, false);
        // Native AddHistory pins the newest line; keep that after enlargement,
        // but leave a Page Up position alone.
        if (atBottom && history.GetMember("maxscroll", &maxScroll) && maxScroll.IsNumber())
            history.SetMember("scroll", maxScroll);
    }
}
}
