#pragma once
#include <algorithm>
#include <cmath>
#include <optional>
#include <string_view>

namespace readable {
namespace journal_detail {
template<class Value> std::optional<double> Number(Value& object, const char* key) {
    Value v;
    if (!object.GetMember(key, &v) || !v.IsNumber() || !std::isfinite(v.GetNumber())) return {};
    return v.GetNumber();
}
template<class Value, class Movie> bool Remember(Value& clip, Value& owner, const char* key, Movie* movie, Value& state) {
    if (owner.GetMember(key, &state) && state.IsObject()) return true;
    movie->CreateObject(&state);
    for (const char* name : {"_x", "_y", "_xscale", "_yscale", "_width", "_height",
        "autoSize", "textAutoSize", "verticalAutoSize", "wordWrap", "multiline"}) {
        Value v; if (clip.GetMember(name, &v)) state.SetMember(name, v);
    }
    return owner.SetMember(key, state);
}
template<class Value> void Restore(Value& clip, Value& state, bool field = false) {
    for (const char* name : {"autoSize", "textAutoSize", "verticalAutoSize", "wordWrap", "multiline",
        "_xscale", "_yscale", "_width", "_height", "_x", "_y"}) {
        // MovieClip width/height setters change its scale according to the
        // current child bounds. Those bounds change as native buttons animate.
        if (!field && (std::string_view(name) == "_width" || std::string_view(name) == "_height")) continue;
        Value v; if (state.GetMember(name, &v)) clip.SetMember(name, v);
    }
}
}

// Reflow inside the native journal pane, then enlarge the complete prompt and
// choice row upward from the pane's bottom. No click handlers are replaced.
template<class Value, class Movie>
bool ReflowJournalConfirmation(Value& parent, Value& panel, Movie* movie, double factor)
{
    using journal_detail::Number;
    Value viewport, text, field, row, frame, state, ps, ts, fs, rs, bs;
    // Do not write transforms on the hidden/start/end frames: Scaleform treats
    // script-written transforms as overrides of the native reveal animation.
    // The native state changes to a confirmation only after its fade completes.
    Value confirming;
    if (!parent.Invoke("isConfirming", &confirming) || !confirming.IsBool() || !confirming.GetBool()) return true;
    if (!parent.GetMember("PanelRect", &viewport) || !viewport.IsDisplayObject() ||
        !panel.GetMember("ConfirmText", &text) || !text.IsDisplayObject() ||
        !text.GetMember("textField", &field) || !field.IsDisplayObject() ||
        !panel.GetMember("ButtonRect", &row) || !row.IsDisplayObject() || !std::isfinite(factor) || factor < 1) return false;
    if (!panel.GetMember("__readableJournalConfirmation", &state) || !state.IsObject()) {
        movie->CreateObject(&state); if (!panel.SetMember("__readableJournalConfirmation", state)) return false;
    }
    if (!journal_detail::Remember(panel, state, "panel", movie, ps) ||
        !journal_detail::Remember(text, state, "text", movie, ts) ||
        !journal_detail::Remember(field, state, "field", movie, fs) ||
        !journal_detail::Remember(row, state, "row", movie, rs)) return false;
    const bool hasFrame = panel.GetMember("ConfirmRect", &frame) && frame.IsDisplayObject() &&
        journal_detail::Remember(frame, state, "frame", movie, bs);
    if (factor == 1) {
        journal_detail::Restore(field, fs, true); journal_detail::Restore(text, ts);
        journal_detail::Restore(row, rs); if (hasFrame) journal_detail::Restore(frame, bs);
        journal_detail::Restore(panel, ps); return true;
    }
    Value bounds;
    if (!viewport.Invoke("getBounds", &bounds, &parent, 1) || !bounds.IsObject()) return false;
    const auto left = Number(bounds, "xMin"), right = Number(bounds, "xMax");
    const auto top = Number(bounds, "yMin"), bottom = Number(bounds, "yMax");
    const auto sx = Number(ps, "_xscale"), sy = Number(ps, "_yscale");
    if (!left || !right || !top || !bottom || !sx || !sy || *sx <= 0 || *sy <= 0 ||
        *right - *left <= 32 || *bottom - *top <= 32) return false;
    const double width = (*right - *left - 24) / (factor * *sx / 100);
    journal_detail::Restore(text, ts); journal_detail::Restore(row, rs);
    text.SetMember("_x", Value(0)); text.SetMember("_y", Value(0));
    text.SetMember("_xscale", Value(100)); text.SetMember("_yscale", Value(100));
    field.SetMember("multiline", Value(true)); field.SetMember("wordWrap", Value(true));
    field.SetMember("textAutoSize", Value("none")); field.SetMember("verticalAutoSize", Value("top"));
    field.SetMember("autoSize", Value("left"));
    field.SetMember("_x", Value(0)); field.SetMember("_y", Value(0)); field.SetMember("_width", Value(width));
    const double textHeight = Number(field, "textHeight").value_or(Number(fs, "_height").value_or(30)) + 4;
    if (!row.Invoke("getBounds", &bounds, &row, 1) || !bounds.IsObject()) return false;
    const auto rl = Number(bounds, "xMin"), rr = Number(bounds, "xMax");
    const auto rt = Number(bounds, "yMin"), rb = Number(bounds, "yMax");
    if (!rl || !rr || !rt || !rb || *rr <= *rl || *rb <= *rt) return false;
    const double rowScale = (std::min)(1.0, width / (*rr - *rl));
    row.SetMember("_xscale", Value(100 * rowScale)); row.SetMember("_yscale", Value(100 * rowScale));
    row.SetMember("_x", Value(width / 2 - (*rl + *rr) / 2 * rowScale));
    row.SetMember("_y", Value(textHeight + 12 - *rt * rowScale));
    const double height = textHeight + 12 + (*rb - *rt) * rowScale;
    // Only exceptionally long localized prompts need an overall height cap.
    const double fitted = (std::min)(factor, (*bottom - *top - 24) / (height * *sy / 100));
    if (hasFrame) {
        frame.SetMember("_x", Value(0)); frame.SetMember("_y", Value(0));
        frame.SetMember("_width", Value(width)); frame.SetMember("_height", Value(height));
    }
    typename Value::DisplayInfo info;
    info.SetScale(*sx * fitted, *sy * fitted);
    info.SetPosition((*left + *right) / 2 - width * *sx / 100 * fitted / 2,
        *bottom - 12 - height * *sy / 100 * fitted);
    return panel.SetDisplayInfo(info);
}
}
