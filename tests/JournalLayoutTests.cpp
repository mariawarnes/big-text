#include <RE/Skyrim.h>
#include "JournalConfirmation.h"
#include "CenteredListSizing.h"
#include "JournalTabConstraints.h"
#include <cmath>
#include <iostream>

int main() {
    using V = RE::GFxValue;
    int failures = 0;
    auto check = [&](bool ok, const char* message) { if (!ok) { ++failures; std::cerr << message << '\n'; } };
    auto near = [](double a, double b) { return std::abs(a-b) < .001; };
    RE::GFxMovie movie;
    auto page = V::Make(V::Kind::Clip), panel = V::Make(V::Kind::Clip), viewport = V::Make(V::Kind::Clip);
    auto text = V::Make(V::Kind::Clip), field = V::Make(V::Kind::Text), row = V::Make(V::Kind::Clip);
    viewport.SetMember("_x", V(275)); viewport.SetMember("_y", V(15));
    viewport.SetMember("_width", V(627)); viewport.SetMember("_height", V(460)); page.SetMember("PanelRect", viewport);
    panel.SetMember("_x", V(375)); panel.SetMember("_y", V(397.75));
    text.SetMember("_x", V(100)); text.SetMember("textField", field);
    field.SetMember("_x", V(2)); field.SetMember("_y", V(2)); field.SetMember("_width", V(421)); field.SetMember("_height", V(64));
    field.SetMember("textHeight", V(54)); field.SetMember("wordWrap", V(false)); field.SetMember("multiline", V(false));
    field.SetMember("autoSize", V("none")); field.SetMember("textAutoSize", V("shrink"));
    row.SetMember("_x", V(230)); row.SetMember("_y", V(45)); row.SetMember("_width", V(300)); row.SetMember("_height", V(30));
    panel.SetMember("ConfirmText", text); panel.SetMember("ButtonRect", row);
    page.SetMember("confirming", V(false));
    text.SetMember("_alpha", V(0)); row.SetMember("_alpha", V(0));
    check(readable::ReflowJournalConfirmation(page, panel, &movie, 1.45), "hidden confirmation is claimed");
    check(panel.node->transformWrites == 0 && near(RE::TestNumber(text, "_x"), 100),
        "hidden fade frame is not transformed or captured");
    V state; check(!panel.GetMember("__readableJournalConfirmation", &state), "hidden geometry is not stored as visible baseline");
    page.SetMember("confirming", V(true));
    text.SetMember("_x", V(0)); row.SetMember("_x", V(130));
    text.SetMember("_alpha", V(100)); row.SetMember("_alpha", V(100));
    for (double factor : {1.45, 2.0, 2.5, 1.45}) {
        check(readable::ReflowJournalConfirmation(page, panel, &movie, factor), "native journal confirmation is adapted");
        check(near(RE::TestNumber(panel, "_yscale"), factor * 100), "prompt retains requested magnification rather than a bottom-space cap");
        const double width = RE::TestNumber(field, "_width");
        check(near(width * factor, 603), "prompt wraps inside the available pane width");
        check(RE::TestNumber(row, "_y") >= 70, "Yes/No row is below the expanded prompt");
        check(near(RE::TestNumber(row, "_x") + 150 * RE::TestNumber(row, "_xscale") / 100, width / 2),
            "Yes/No row stays centred beneath the wrapped confirmation");
        const double height = 70 + 30 * RE::TestNumber(row, "_yscale") / 100;
        check(near(RE::TestNumber(panel, "_y") + height * factor, 463), "confirmation grows upward with its bottom kept inside the pane");
        check(field.node->unsupportedTextMethods == 0, "layout never calls MovieClip methods on text fields");
    }
    for (int i = 0; i < 1000; ++i) readable::ReflowJournalConfirmation(page, panel, &movie, 1.45);
    check(near(RE::TestNumber(panel, "_yscale"), 145), "repeated prompt updates do not compound scaling");
    readable::ReflowJournalConfirmation(page, panel, &movie, 1);
    check(near(RE::TestNumber(panel, "_x"), 375) && near(RE::TestNumber(panel, "_y"), 397.75), "reset restores original prompt position");
    check(near(RE::TestNumber(field, "_width"), 421) && near(RE::TestNumber(row, "_y"), 45), "reset restores text width and choice row");
    V setting; field.GetMember("textAutoSize", &setting);
    check(setting.IsString() && std::string(setting.GetString()) == "shrink", "reset restores native text fitting policy");
    field.GetMember("wordWrap", &setting); check(setting.IsBool() && !setting.GetBool(), "reset restores native wrapping policy");
    check(near(RE::TestNumber(text, "_alpha"), 100) && near(RE::TestNumber(row, "_alpha"), 100), "prompt preserves native reveal alpha");
    page.SetMember("confirming", V(false));
    const auto writes = panel.node->transformWrites;
    readable::ReflowJournalConfirmation(page, panel, &movie, 2);
    check(panel.node->transformWrites == writes, "closing transition remains under native timeline control");

    auto button = V::Make(V::Kind::Clip), title = V::Make(V::Kind::Text), constraints = V::Make(V::Kind::Object);
    button.SetMember("constraints", constraints); constraints.SetMember("constrained", V(true));
    readable::JournalTabConstraints(button, title, 1.45);
    constraints.GetMember("constrained", &setting);
    check(setting.IsBool() && !setting.GetBool(), "hover constraints cannot cancel enlarged title scale");
    auto recreatedTitle = V::Make(V::Kind::Text); constraints.SetMember("constrained", V(true));
    readable::JournalTabConstraints(button, recreatedTitle, 2);
    constraints.GetMember("constrained", &setting);
    check(!setting.GetBool(), "replacement timeline title is also protected from hover compensation");
    readable::JournalTabConstraints(button, recreatedTitle, 1);
    constraints.GetMember("constrained", &setting);
    check(setting.GetBool(), "reset restores native tab constraints");

    for (double factor : {1.0, 1.45, 2.5}) {
        const auto tab = readable::ScaleCenteredList({566, 53.45, 100, 100}, 79, 16, factor);
        const double arrowGap = (190 - -35) * tab.xScale / 100;
        check(near(arrowGap, 225 * factor), "selected tab indicators widen together with the title");
        check(near(tab.x + 79 * tab.xScale / 100, 645), "title centre stays fixed while tab indicators widen");
    }
    return failures ? 1 : 0;
}
