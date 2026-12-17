#include "NotificationLayout.h"
#include "NotificationSizing.h"
#include "MessageSpacing.h"
#include <optional>

namespace bigtext {
namespace {
std::optional<double> Number(RE::GFxValue& value, const char* name)
{
    RE::GFxValue result;
    if (!value.GetMember(name, &result) || !result.IsNumber() || !std::isfinite(result.GetNumber())) return {};
    return result.GetNumber();
}
bool Display(RE::GFxValue& value, const char* name, RE::GFxValue& result)
{
    return value.GetMember(name, &result) && result.IsDisplayObject();
}
void Mark(RE::GFxValue& value, std::vector<RE::GFxValue>& visited)
{
    if (std::find(visited.begin(), visited.end(), value) == visited.end()) visited.push_back(value);
}
bool IsNotification(RE::GFxValue& value)
{
    return value.HasMember("ShowNotification") && value.HasMember("AnimatedLetter_mc") &&
        value.HasMember("ObjectiveLineInstance");
}
double LineWidth(RE::GFxValue& notification, const char* name)
{
    RE::GFxValue animation, text;
    if (!Display(notification, name, animation) || !animation.GetMember("QuestName", &text) ||
        !text.IsString() || !*text.GetString()) return 0;
    const auto start = Number(animation, "Start"), end = Number(animation, "EndPosition");
    return start && end ? AnnouncementWidth(*start, *end) : 0;
}
void ScaleNotification(RE::GFxValue& notification, RE::GFxMovie* movie, double factor,
    std::vector<RE::GFxValue>& visited)
{
    // Claim only known persistent aliases. Do not VisitMembers on this group:
    // native ActionScript duplicates and destroys letters/objectives each frame.
    Mark(notification, visited);
    for (const char* name : {"AnimatedLetter_mc", "ShoutAnimatedLetter", "ObjectiveLineInstance", "ObjText",
             "LevelMeterBaseInstance", "LevelUpTextInstance"}) {
        RE::GFxValue child;
        if (Display(notification, name, child)) Mark(child, visited);
    }
    RE::GFxValue state;
    if (!notification.GetMember("__bigTextNotification", &state) || !state.IsObject()) {
        const auto sx = Number(notification, "_xscale"), sy = Number(notification, "_yscale");
        // A hidden reveal frame must not become the permanent baseline.
        if (!sx || !sy || std::abs(*sx) < .01 || std::abs(*sy) < .01) return;
        movie->CreateObject(&state);
        if (!state.SetMember("scaleX", RE::GFxValue(*sx)) || !state.SetMember("scaleY", RE::GFxValue(*sy)) ||
            !notification.SetMember("__bigTextNotification", state)) return;
    }
    const auto sx = Number(state, "scaleX"), sy = Number(state, "scaleY");
    if (!sx || !sy) return;
    const double width = (std::max)(LineWidth(notification, "AnimatedLetter_mc"),
        LineWidth(notification, "ShoutAnimatedLetter"));
    RE::GFxValue stage, parent, origin, unit;
    double available = movie->GetVariable(&stage, "Stage.width") && stage.IsNumber() &&
        std::isfinite(stage.GetNumber()) && stage.GetNumber() > 0 ? stage.GetNumber() * .9 : 1152;
    double parentScale = 1;
    const auto x = Number(notification, "_x"), y = Number(notification, "_y");
    if (x && y && Display(notification, "_parent", parent)) {
        movie->CreateObject(&origin); movie->CreateObject(&unit);
        origin.SetMember("x", RE::GFxValue(*x)); origin.SetMember("y", RE::GFxValue(*y));
        unit.SetMember("x", RE::GFxValue(*x + 1)); unit.SetMember("y", RE::GFxValue(*y));
        if (parent.Invoke("localToGlobal", nullptr, &origin, 1) && parent.Invoke("localToGlobal", nullptr, &unit, 1)) {
            const auto ox = Number(origin, "x"), ux = Number(unit, "x");
            if (ox && ux) {
                parentScale = std::abs(*ux - *ox);
                const double stageWidth = available / .9;
                // Keep the announcement's authored centre fixed, including HUD
                // safe-zone offsets, while reserving five percent at both edges.
                available = 2 * (std::max)(0.0, (std::min)(*ox - stageWidth * .05,
                    stageWidth * .95 - *ox));
            }
        }
    }
    const double fitted = FitAnnouncementScale(factor, width, std::abs(*sx) / 100 * parentScale, available);
    RE::GFxValue::DisplayInfo info;
    info.SetScale(*sx * fitted, *sy * fitted);
    // Never reposition or resize individual letters. Their native registration
    // point is the line centre and HUDMenu owns the group's safe-zone position.
    notification.SetDisplayInfo(info);
}
}

bool PrepareNotification(RE::GFxValue& node, RE::GFxMovie* movie, double factor,
    std::vector<RE::GFxValue>& visited)
{
    // HUD message list: scale its line pitch with the text (no member walk).
    if (node.HasMember("ShownMessageArray") && node.HasMember("MessageArray")) {
        RE::GFxValue messages;
        if (movie->GetVariable(&messages, "_global.Messages")) ScaleMessageSpacing(messages, factor);
    }
    if (IsNotification(node)) {
        ScaleNotification(node, movie, factor, visited);
        return true;
    }
    RE::GFxValue notification;
    if (Display(node, "QuestUpdateBaseInstance", notification) && IsNotification(notification))
        ScaleNotification(notification, movie, factor, visited);
    // These native animation objects can also be exposed through aliases. The
    // owner scales them as a unit; generic font mutation would crop each glyph
    // and alter ShowLetter's measurements even when reached via a second path.
    if ((node.HasMember("ShowQuestUpdate") && node.HasMember("ShowLetter")) ||
        (node.HasMember("DuplicateObjective") && node.HasMember("UpdateObjectives"))) {
        Mark(node, visited);
        return true;
    }
    return false;
}
}
