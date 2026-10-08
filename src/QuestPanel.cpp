#include "QuestPanel.h"
#include "QuestScroll.h"
#include <cmath>
#include <string>

namespace readable {
namespace {
double N(RE::GFxValue& v, const char* key, double fallback = 0)
{
    RE::GFxValue out;
    return v.GetMember(key, &out) && out.IsNumber() && std::isfinite(out.GetNumber()) ? out.GetNumber() : fallback;
}
void Put(RE::GFxValue& v, const char* key, double number) { v.SetMember(key, RE::GFxValue(number)); }
bool Child(RE::GFxValue& v, const char* key, RE::GFxValue& out)
{ return v.GetMember(key, &out) && out.IsDisplayObject(); }
bool Visible(RE::GFxValue node)
{
    for (unsigned i = 0; i < 32; ++i) {
        RE::GFxValue v, parent;
        if (node.GetMember("_visible", &v) && v.IsBool() && !v.GetBool()) return false;
        if (!node.GetMember("_parent", &parent) || !parent.IsDisplayObject()) return true;
        node = parent;
    }
    return false;
}
bool Clip(RE::GFxValue& parent, const char* name, RE::GFxValue& out)
{
    if (Child(parent, name, out)) return true;
    RE::GFxValue depth;
    return parent.Invoke("getNextHighestDepth", &depth) && depth.IsNumber() &&
        parent.CreateEmptyMovieClip(&out, name, static_cast<std::int32_t>(depth.GetNumber()));
}
void Rect(RE::GFxValue& clip, double x, double y, double width, double height, double alpha)
{
    clip.Invoke("clear");
    const RE::GFxValue fill[]{RE::GFxValue(0xFFFFFF), RE::GFxValue(alpha)};
    clip.Invoke("beginFill", nullptr, fill, 2);
    const RE::GFxValue a[]{RE::GFxValue(x), RE::GFxValue(y)};
    const RE::GFxValue b[]{RE::GFxValue(x + width), RE::GFxValue(y)};
    const RE::GFxValue c[]{RE::GFxValue(x + width), RE::GFxValue(y + height)};
    const RE::GFxValue d[]{RE::GFxValue(x), RE::GFxValue(y + height)};
    clip.Invoke("moveTo", nullptr, a, 2);
    clip.Invoke("lineTo", nullptr, b, 2); clip.Invoke("lineTo", nullptr, c, 2);
    clip.Invoke("lineTo", nullptr, d, 2); clip.Invoke("lineTo", nullptr, a, 2);
    clip.Invoke("endFill");
}
void ApplyScroll(RE::GFxValue& node, RE::GFxValue& state)
{
    const double viewport = N(state, "bottom") - N(state, "top");
    const double content = N(state, "contentHeight");
    const double offset = ScrollOffset(N(state, "offset"), content, viewport);
    Put(state, "offset", offset);
    RE::GFxValue clip;
    if (Child(node, "__readableQuestContent", clip)) Put(clip, "_y", -offset);
    for (auto key : {"ObjectivesHeader", "ObjectiveList", "questTitleEndpieces"})
        if (Child(node, key, clip)) Put(clip, "_y", N(state, (std::string("y_") + key).c_str()) - offset);
    RE::GFxValue list, scrollbar;
    if (Child(node, "ObjectiveList", list) && Child(list, "scrollbar", scrollbar)) {
        // Same native control as StatsList, held stationary while its parent moves.
        Put(scrollbar, "_x", N(state, "left") - N(list, "_x"));
        Put(scrollbar, "_y", N(state, "top") - N(list, "_y"));
        Put(scrollbar, "height", viewport);
        Put(scrollbar, "pageScrollSize", 40);
        Put(scrollbar, "trackScrollPageSize", viewport * .8);
        Put(state, "syncScrollbar", 1);
        const RE::GFxValue args[]{RE::GFxValue(viewport), RE::GFxValue(0), RE::GFxValue((std::max)(0.0, content - viewport))};
        scrollbar.Invoke("setScrollProperties", nullptr, args, 3);
        Put(scrollbar, "position", offset);
        Put(state, "syncScrollbar", 0);
        scrollbar.SetMember("_visible", RE::GFxValue(content > viewport + 1));
    }
}
class ScrollInput final : public RE::GFxFunctionHandler {
public:
    explicit ScrollInput(unsigned mode) : mode_(mode) {}
    void Call(Params& args) override {
        if (!args.thisPtr) return;
        auto node = *args.thisPtr;
        RE::GFxValue owner, state;
        if (node.GetMember("__readableOwner", &owner) && owner.IsDisplayObject()) node = owner;
        if (!node.GetMember("__readableQuestState", &state) || !state.IsObject() ||
            N(state, "active") == 0 || !Visible(node)) return;
        const double x = N(node, "_xmouse"), y = N(node, "_ymouse");
        const bool inside = x >= N(state, "left") && x <= N(state, "right") + 16 &&
            y >= N(state, "top") && y <= N(state, "bottom");
        if (mode_ == 0) {
            if (!inside || !args.argCount || !args.args[0].IsNumber()) return;
            Put(state, "offset", N(state, "offset") - args.args[0].GetNumber() * 40);
        } else if (mode_ == 5) {
            if (N(state, "syncScrollbar") != 0 || !args.argCount || !args.args[0].IsObject()) return;
            auto event = args.args[0];
            Put(state, "offset", N(event, "position", N(state, "offset")));
        } else if (mode_ == 6) {
            if (args.argCount < 2 || !args.args[1].IsNumber() || std::abs(args.args[1].GetNumber()) < .15) return;
            Put(state, "offset", N(state, "offset") + (args.args[1].GetNumber() < 0 ? 40 : -40));
        } else if (mode_ == 4) {
            RE::GFxValue code;
            if (!args.movie->Invoke("_global.Key.getCode", &code, nullptr, 0) || !code.IsNumber()) return;
            const double key = code.GetNumber();
            if (key != 33 && key != 34) return;
            Put(state, "offset", N(state, "offset") + (key == 34 ? 1 : -1) * (N(state, "bottom") - N(state, "top")) * .8);
        }
        ApplyScroll(node, state);
    }
private: unsigned mode_;
};
void Handler(RE::GFxValue& target, RE::GFxMovie* movie, const char* name, unsigned mode)
{
    RE::GFxValue fn;
    auto* handler = new ScrollInput(mode);
    movie->CreateFunction(&fn, handler); handler->Release(); target.SetMember(name, fn);
}
bool CopyText(RE::GFxValue& content, const char* name, RE::GFxValue& source, double y, RE::GFxValue& copy)
{
    if (!Child(content, name, copy)) {
        RE::GFxValue depth;
        if (!content.Invoke("getNextHighestDepth", &depth) || !depth.IsNumber()) return false;
        const RE::GFxValue args[]{RE::GFxValue(name), depth, RE::GFxValue(N(source, "_x")), RE::GFxValue(y),
            RE::GFxValue(N(source, "_width")), RE::GFxValue(40)};
        if (!content.Invoke("createTextField", nullptr, args, 6) || !Child(content, name, copy)) return false;
    }
    Put(copy, "_x", N(source, "_x")); Put(copy, "_y", y); Put(copy, "_width", N(source, "_width"));
    copy.SetMember("multiline", RE::GFxValue(true)); copy.SetMember("wordWrap", RE::GFxValue(true));
    copy.SetMember("selectable", RE::GFxValue(false)); copy.SetMember("autoSize", RE::GFxValue("left"));
    copy.SetMember("textAutoSize", RE::GFxValue("none")); copy.SetMember("html", RE::GFxValue(true));
    RE::GFxValue format, html;
    if (source.Invoke("getTextFormat", &format) && format.IsObject()) copy.Invoke("setNewTextFormat", nullptr, &format, 1);
    return source.GetMember("htmlText", &html) && html.IsString() && copy.SetMember("htmlText", html);
}
bool Mask(RE::GFxValue& node, RE::GFxValue& child, const char* name, RE::GFxValue& state)
{
    RE::GFxValue mask;
    if (!Clip(node, name, mask)) return false;
    mask.SetMember("_visible", RE::GFxValue(true));
    Rect(mask, N(state, "left"), N(state, "top"), N(state, "right") - N(state, "left"), N(state, "bottom") - N(state, "top"), 100);
    return child.Invoke("setMask", nullptr, &mask, 1);
}
}

bool PrepareQuestPanel(RE::GFxValue& node, RE::GFxMovie* movie, double factor)
{
    RE::GFxValue title, description, list, state;
    if (!node.HasMember("SetDescriptionText") || !Child(node, "QuestTitleText", title) ||
        !Child(node, "DescriptionText", description) || !Child(node, "ObjectiveList", list)) return false;
    if (!node.GetMember("__readableQuestState", &state) || !state.IsObject()) {
        if (factor == 1) return false;
        movie->CreateObject(&state);
        Put(state, "top", N(title, "_y") - 8); Put(state, "bottom", 470);
        Put(state, "left", N(description, "_x") - 24); Put(state, "right", N(description, "_x") + N(description, "_width") + 2);
        RE::GFxValue scrollbar;
        if (Child(list, "scrollbar", scrollbar)) {
            Put(state, "scrollX", N(scrollbar, "_x")); Put(state, "scrollY", N(scrollbar, "_y"));
            Put(state, "scrollHeight", N(scrollbar, "height"));
            Put(state, "scrollStep", N(scrollbar, "pageScrollSize", 1));
            Put(state, "scrollTrackStep", N(scrollbar, "trackScrollPageSize", 1));
        }
        Put(state, "active", 0); Put(state, "offset", 0);
        node.SetMember("__readableQuestState", state);
        RE::GFxValue rightStick;
        if (node.GetMember("onRightStickInput", &rightStick)) state.SetMember("originalRightStick", rightStick);
    }
    if (factor == 1) {
        if (N(state, "active") != 0) {
            Put(state, "active", 0); Put(state, "offset", 0);
            RE::GFxValue clip, nullValue; nullValue.SetNull();
            for (auto key : {"ObjectivesHeader", "ObjectiveList", "questTitleEndpieces"})
                if (Child(node, key, clip)) { clip.Invoke("setMask", nullptr, &nullValue, 1); Put(clip, "_y", N(state, (std::string("y_") + key).c_str())); }
            for (auto key : {"__readableQuestContent", "__readableQuestTrack", "__readableQuestThumb",
                "__readableQuestTextMask", "__readableQuestHeaderMask", "__readableQuestListMask", "__readableQuestDecorationMask"})
                if (Child(node, key, clip)) clip.SetMember("_visible", RE::GFxValue(false));
            title.SetMember("_visible", RE::GFxValue(true)); description.SetMember("_visible", RE::GFxValue(true));
            movie->Invoke("_global.Mouse.removeListener", nullptr, &node, 1);
            movie->Invoke("_global.Key.removeListener", nullptr, &node, 1);
            movie->Invoke("_global.Mouse.addListener", nullptr, &list, 1);
            RE::GFxValue rightStick;
            if (state.GetMember("originalRightStick", &rightStick)) node.SetMember("onRightStickInput", rightStick);
            RE::GFxValue scrollbar;
            if (Child(list, "scrollbar", scrollbar)) {
                list.SetMember("ListScrollbar", scrollbar);
                movie->Invoke("_global.Mouse.addListener", nullptr, &scrollbar, 1);
                const RE::GFxValue listener[]{RE::GFxValue("scroll"), state, RE::GFxValue("onScroll")};
                const RE::GFxValue original[]{RE::GFxValue("scroll"), list, RE::GFxValue("onScroll")};
                scrollbar.Invoke("removeEventListener", nullptr, listener, 3);
                scrollbar.Invoke("addEventListener", nullptr, original, 3);
                Put(scrollbar, "_x", N(state, "scrollX")); Put(scrollbar, "_y", N(state, "scrollY"));
                Put(scrollbar, "height", N(state, "scrollHeight"));
                Put(scrollbar, "pageScrollSize", N(state, "scrollStep", 1));
                Put(scrollbar, "trackScrollPageSize", N(state, "scrollTrackStep", 1));
            }
            node.Invoke("SetDescriptionText"); list.Invoke("InvalidateData");
            Put(state, "restorePending", 1);
        }
        return true;
    }
    // Populate all objectives before the regular font pass, retaining native
    // renderers and their mouse/controller selection handlers.
    RE::GFxValue entries, border;
    if (QuestEntries(list, entries) && Child(list, "border", border)) {
        const auto count = entries.GetArraySize();
        if (count > 256) return false;
        const auto existing = static_cast<unsigned>(N(list, "iMaxItemsShown"));
        for (unsigned i = existing; i < count; ++i) {
            RE::GFxValue first, row, depth;
            const RE::GFxValue zero(0);
            if (!list.Invoke("GetClipByIndex", &first, &zero, 1) || !first.IsDisplayObject() || !list.Invoke("getNextHighestDepth", &depth)) return false;
            const auto name = std::string("Entry") + std::to_string(i);
            const RE::GFxValue args[]{RE::GFxValue(name.c_str()), depth};
            if (!first.Invoke("duplicateMovieClip", &row, args, 2) || !row.IsDisplayObject()) return false;
            Put(row, "clipIndex", i); Put(list, "iMaxItemsShown", i + 1);
        }
        RE::GFxValue signature, previous;
        description.GetMember("text", &signature);
        const bool changed = N(state, "active") == 0 ||
            N(state, "questID", -1) != N(node, "selectedQuestID", -1) ||
            !state.GetMember("description", &previous) || !previous.IsString() ||
            !signature.IsString() || std::string_view(previous.GetString()) != signature.GetString() ||
            N(state, "factor", -1) != factor || N(state, "count", -1) != count;
        if (changed) {
            Put(state, "offset", 0); Put(state, "count", count); Put(state, "factor", factor);
            state.SetMember("description", signature);
            Put(state, "questID", N(node, "selectedQuestID", -1));
            Put(border, "_height", 100000); Put(list, "iScrollPosition", 0);
            list.Invoke("InvalidateData");
        }
    }
    return true;
}

void FinishQuestPanel(RE::GFxValue& node, RE::GFxMovie* movie, double factor)
{
    RE::GFxValue state, title, description, list, header, content, titleCopy, descriptionCopy;
    if (factor == 1) {
        if (node.GetMember("__readableQuestState", &state) && state.IsObject() && N(state, "restorePending") != 0) {
            node.Invoke("SetDescriptionText");
            if (Child(node, "ObjectiveList", list)) list.Invoke("InvalidateData");
            Put(state, "restorePending", 0);
        }
        return;
    }
    if (!node.GetMember("__readableQuestState", &state) || !state.IsObject() ||
        !Child(node, "QuestTitleText", title) || !Child(node, "DescriptionText", description) ||
        !Child(node, "ObjectiveList", list) || !Child(node, "ObjectivesHeader", header) ||
        !Clip(node, "__readableQuestContent", content)) return;
    if (!CopyText(content, "title", title, N(title, "_y"), titleCopy)) return;
    const double descY = (std::max)(N(description, "_y"), N(titleCopy, "_y") + N(titleCopy, "_height") + 12);
    if (!CopyText(content, "description", description, descY, descriptionCopy)) return;
    const double headerY = descY + N(descriptionCopy, "_height") + 20;
    RE::GFxValue headerVisible;
    const bool misc = header.GetMember("_visible", &headerVisible) && headerVisible.IsBool() && !headerVisible.GetBool();
    const double listY = misc ? descY : headerY + N(header, "_height") + 12;
    double height = 0;
    for (unsigned i = 0; i < static_cast<unsigned>(N(state, "count")); ++i) {
        RE::GFxValue row;
        const RE::GFxValue index(i);
        if (list.Invoke("GetClipByIndex", &row, &index, 1) && row.IsDisplayObject()) {
            Put(row, "_y", height); row.SetMember("_visible", RE::GFxValue(true));
            height += (std::max)(N(row, "_height"), 20.0) + 6;
        }
    }
    RE::GFxValue border, scrollbar, decoration;
    if (Child(list, "border", border)) Put(border, "_height", (std::max)(height, 40.0));
    Put(list, "fListHeight", (std::max)(height, 40.0)); Put(list, "iMaxScrollPosition", 0); Put(list, "iScrollPosition", 0);
    if (Child(list, "scrollbar", scrollbar)) scrollbar.SetMember("_visible", RE::GFxValue(false));
    Put(state, "y_ObjectivesHeader", headerY); Put(state, "y_ObjectiveList", listY);
    if (Child(node, "questTitleEndpieces", decoration)) {
        RE::GFxValue saved;
        if (!state.GetMember("y_questTitleEndpieces", &saved)) Put(state, "y_questTitleEndpieces", N(decoration, "_y"));
        if (!Mask(node, decoration, "__readableQuestDecorationMask", state)) return;
    }
    Put(state, "contentHeight", listY + height + 12 - N(state, "top"));
    const double selected = N(list, "iSelectedIndex", -1);
    if (selected >= 0 && selected != N(state, "selected", -1)) {
        RE::GFxValue row;
        const RE::GFxValue index(selected);
        if (list.Invoke("GetClipByIndex", &row, &index, 1) && row.IsDisplayObject()) {
            const double rowTop = listY + N(row, "_y");
            const double rowBottom = rowTop + N(row, "_height");
            Put(state, "offset", RevealRow(N(state, "offset"), rowTop, rowBottom, N(state, "top"), N(state, "bottom")));
        }
    }
    Put(state, "selected", selected);
    if (!Mask(node, content, "__readableQuestTextMask", state) || !Mask(node, header, "__readableQuestHeaderMask", state) ||
        !Mask(node, list, "__readableQuestListMask", state)) return;
    if (N(state, "active") == 0) {
        Handler(node, movie, "__readableWheel", 0); Handler(node, movie, "onKeyDown", 4);
        movie->SetVariable("_root.__readableQuestOwner", node);
        Handler(node, movie, "onRightStickInput", 6);
        if (Child(list, "scrollbar", scrollbar)) {
            // Native list refreshes must not replace the full-pane pixel range
            // with an objective-row range or hide this scrollbar on a timer.
            RE::GFxValue timer, nullValue;
            if (list.GetMember("iScrollbarDrawTimerID", &timer) && timer.IsNumber())
                movie->Invoke("_global.clearInterval", nullptr, &timer, 1);
            nullValue.SetNull();
            list.SetMember("ListScrollbar", nullValue);
            movie->Invoke("_global.Mouse.removeListener", nullptr, &scrollbar, 1);
            state.SetMember("__readableOwner", node);
            Handler(state, movie, "onScroll", 5);
            const RE::GFxValue oldListener[]{RE::GFxValue("scroll"), list, RE::GFxValue("onScroll")};
            const RE::GFxValue listener[]{RE::GFxValue("scroll"), state, RE::GFxValue("onScroll")};
            scrollbar.Invoke("removeEventListener", nullptr, oldListener, 3);
            scrollbar.Invoke("addEventListener", nullptr, listener, 3);
        }
        movie->Invoke("_global.Key.addListener", nullptr, &node, 1);
        movie->Invoke("_global.Mouse.removeListener", nullptr, &list, 1);
        SKSE::log::info("Quest detail viewport active: objectives={}, content={}, viewport={}",
            N(state, "count"), N(state, "contentHeight"), N(state, "bottom") - N(state, "top"));
    }
    Put(state, "active", 1);
    content.SetMember("_visible", RE::GFxValue(true));
    title.SetMember("_visible", RE::GFxValue(false)); description.SetMember("_visible", RE::GFxValue(false));

    ApplyScroll(node, state);
}
}

