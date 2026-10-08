#include "Scale.h"
#include "Subtitles.h"
#include "Runtime.h"
#include "SkyUI.h"
#include "TextLayout.h"
#include "FontRuns.h"
#include "BookPages.h"
#include "QuestScroll.h"
#include <variant>
#include <iostream>
#include <limits>
#include <map>

struct FakeValue {
    int id = 0;
    std::map<std::string, FakeValue> members;
    std::vector<FakeValue> elements;
    bool array = false;
    bool IsArray() const { return array; }
    std::uint32_t GetArraySize() const { return static_cast<std::uint32_t>(elements.size()); }
    bool GetElement(std::uint32_t i, FakeValue* out) const {
        if (i >= elements.size()) return false;
        *out = elements[i]; return true;
    }
    bool IsDisplayObject() const { return id != 0; }
    bool operator==(const FakeValue& other) const { return id == other.id; }
    bool GetMember(const char* key, FakeValue* out) const {
        auto found = members.find(key);
        if (found == members.end()) return false;
        *out = found->second;
        return true;
    }
};

struct TextValue {
    bool quantizeHeight = false;
    std::variant<std::monostate, double, std::string, bool> value;
    std::map<std::string, TextValue> members;
    TextValue() = default;
    explicit TextValue(bool b) : value(b) {}
    bool IsBool() const { return std::holds_alternative<bool>(value); }
    bool GetBool() const { return std::get<bool>(value); }
    explicit TextValue(double n) : value(n) {}
    explicit TextValue(const char* s) : value(std::string(s)) {}
    bool IsNumber() const { return std::holds_alternative<double>(value); }
    bool IsString() const { return std::holds_alternative<std::string>(value); }
    double GetNumber() const { return std::get<double>(value); }
    const char* GetString() const { return std::get<std::string>(value).c_str(); }
    bool GetMember(const char* key, TextValue* out) const {
        auto it = members.find(key);
        if (it == members.end()) return false;
        *out = it->second;
        return true;
    }
    bool SetMember(const char* key, const TextValue& v) {
        members[key] = quantizeHeight && std::string_view(key) == "_height" && v.IsNumber() ?
            TextValue(std::floor(v.GetNumber() * 20) / 20) : v;
        return true;
    }
};

int main()
{
    int failures = 0;
    auto check = [&](bool ok, const char* name) { if (!ok) { std::cerr << name << '\n'; ++failures; } };
    using namespace readable;
    TextValue mapLabel, mapState;
    mapLabel.members = {{"autoSize", TextValue("none")}, {"textAutoSize", TextValue("shrink")},
        {"__readableExpandable", TextValue(true)}, {"_height", TextValue(24.0)}, {"wordWrap", TextValue(false)}};
    ResizeBoundedText(mapLabel, mapState, 1.5);
    check(std::string_view(mapLabel.members["autoSize"].GetString()) == "left", "map names expand beyond original field width");
    check(std::string_view(mapLabel.members["textAutoSize"].GetString()) == "none", "map names do not shrink back into old width");
    ResizeBoundedText(mapLabel, mapState, 1.0);
    check(std::string_view(mapLabel.members["autoSize"].GetString()) == "none", "reset restores map label sizing policy");
    check(QuestWheelDelta(8) == 1 && QuestWheelDelta(9) == -1, "native wheel events map to up/down directions");
    check(QuestWheelDelta(0) == 0 && QuestWheelDelta(7) == 0, "mouse clicks must not scroll quest details");
    FakeValue objectives;
    objectives.array = true;
    objectives.elements = {FakeValue{1}, FakeValue{2}};
    FakeValue vanillaList{1, {{"EntriesA", objectives}}}, publicList{2, {{"entryList", objectives}}}, foundEntries;
    check(QuestEntries(vanillaList, foundEntries) && foundEntries.GetArraySize() == 2, "vanilla objective backing array supplies full scroll extent");
    check(QuestEntries(publicList, foundEntries) && foundEntries.GetArraySize() == 2, "public objective accessor supplies full scroll extent");
    check(AnchoredPosition(400, 500, 2) + 100 * 2 == 500, "date right edge remains inside footer when enlarged");
    check(AnchoredPosition(450, 500, 2.5) + 50 * 2.5 == 500, "confirmation row grows upward from its bottom edge");
    check(FitWidgetScale(2.5, 400, 150, 600, 400) == 1.5, "confirmation choices remain within horizontal bounds");
    check(FitWidgetScale(2.5, 200, 200, 600, 300) == 1.5, "confirmation choices remain above panel bottom");
    check(FitWidgetScale(1.25, 200, 100, 600, 400) == 1.25, "confirmation enlarges when space permits");
    check(FitWidgetScale(1, 400, 150, 600, 400) == 1, "F8 restores confirmation scale");
    check(ScrollOffset(200, 800, 400) == 200, "whole quest pane can scroll through overflowing content");
    check(ScrollOffset(900, 800, 400) == 400, "quest scroll cannot move beyond last objective");
    check(ScrollOffset(-20, 800, 400) == 0, "quest scroll cannot move above title");
    check(ScrollOffset(200, 300, 400) == 0, "short quest resets scroll after selection changes");
    check(ScrollThumbHeight(800, 400) == 200, "scroll thumb represents the whole viewport");
    check(ScrollThumbHeight(300, 400) == 400, "no overflow fills the scroll track");
    check(RevealRow(0, 620, 660, 70, 470) == 190, "keyboard selection reveals an offscreen objective");
    check(RevealRow(190, 90, 120, 70, 470) == 20, "upward navigation restores upper content");
    check(AnchoredPosition(120,100,1.5) - AnchoredPosition(110,100,1.5) == 15,
        "widget text, key symbols and dividers retain proportional spacing");
    check(AnchoredPosition(80,100,1.0) == 80, "widget toggle restores original positions");
    check(AnchoredPosition(100,100,2.5) == 100, "widget anchor stays fixed");
    for (double factor : {1.0, 1.25, 1.5, 2.5}) {
        // Nonzero/negative local bounds model an item card with an offset origin.
        const double origin = 800, left = -200, right = 240;
        const double centre = origin + (left + right) / 2;
        const double shifted = AnchoredPosition(origin, centre, factor);
        check(std::abs(shifted + (left + right) / 2 * factor - centre) < .001,
            "item card centre stays aligned with preview across text sizes");
    }
    FakeValue pageCache;
    pageCache.array = true;
    pageCache.elements = {FakeValue{101}, FakeValue{102}, FakeValue{103}, FakeValue{104}};
    FakeValue book{100, {{"BookPages", pageCache}, {"ReferenceTextField", FakeValue{99}}}};
    std::map<int,double> pageScales;
    check(VisitBookPages(book, [&](const FakeValue& page) { pageScales[page.id] = 1.25; }), "book cache recognized");
    VisitBookPages(book, [&](const FakeValue& page) { pageScales[page.id] = 1.5; });
    check(pageScales.size() == 4 && pageScales[101] == 1.5 && pageScales[104] == 1.5,
        "changing size reaches every cached page, including the previous spread");
    check(!pageScales.contains(99), "pagination reference must remain untouched");
    book.members["BookPages"].elements = {FakeValue{105}, FakeValue{106}};
    VisitBookPages(book, [&](const FakeValue& page) { pageScales[page.id] = 1.5; });
    check(pageScales[105] == 1.5, "newly generated page uses current scale");
    VisitBookPages(book, [&](const FakeValue& page) { pageScales[page.id] = 1.0; });
    check(pageScales[105] == 1.0 && pageScales[106] == 1.0, "reset reaches all cached pages");
    bool controlsEnabled = false;
    double selectedScale = 2.0;
    AdjustScale(controlsEnabled, selectedScale, .1, true);
    check(controlsEnabled && std::abs(selectedScale - 1.1) < .0001, "increase after F8 starts at visible 100 percent");
    controlsEnabled = false;
    selectedScale = 2.0;
    AdjustScale(controlsEnabled, selectedScale, .1, false);
    check(!controlsEnabled && selectedScale == 1.0, "decrease after F8 stays at original size without re-enabling menu multipliers");
    AdjustScale(controlsEnabled, selectedScale, .1, true);
    check(controlsEnabled && std::abs(selectedScale - 1.1) < .0001, "increase after reset and decrease reaches 110 percent");
    AdjustScale(controlsEnabled, selectedScale, .1, true);
    check(std::abs(selectedScale - 1.2) < .0001, "consecutive increases use current selection");
    AdjustScale(controlsEnabled, selectedScale, .1, false);
    check(std::abs(selectedScale - 1.1) < .0001, "decrease uses current selection");
    TextValue textField, textState;
    textField.members = {{"autoSize", TextValue("center")},
        {"verticalAutoSize", TextValue("top")}, {"textAutoSize", TextValue("none")},
        {"_height", TextValue(24.0)}, {"wordWrap", TextValue(false)}, {"_x", TextValue(300.0)}, {"_width", TextValue(500.0)}, {"_xscale", TextValue(80.0)},
        {"htmlText", TextValue("<b>Quest title</b> description")}};
    const auto before = textField.members;
    for (int i = 0; i < 1000; ++i) ResizeBoundedText(textField, textState, 1.5);
    check(std::string_view(textField.members["textAutoSize"].GetString()) == "shrink", "bounded text requests fitting");
    check(std::string_view(textField.members["verticalAutoSize"].GetString()) == "none", "height controlled explicitly");
    for (const char* key : {"_x", "_width", "_xscale", "htmlText"})
        check(textField.members[key].value == before.at(key).value, "alignment, geometry and rich text preserved");
    check(textField.members["_height"].GetNumber() > 24.0, "larger glyphs receive vertical space instead of shrinking back");
    ResizeBoundedText(textField, textState, 1.0);
    for (const auto& [key, value] : before)
        check(textField.members[key].value == value.value, "toggle restores all original field properties");
    ResizeBoundedText(textField, textState, 2.0);
    textField.members["autoSize"] = TextValue("right");
    ResizeBoundedText(textField, textState, 1.5);
    check(textField.members["_height"].GetNumber() > 24.0, "larger glyphs receive vertical space instead of shrinking back");
    ResizeBoundedText(textField, textState, 1.0);
    check(std::string_view(textField.members["autoSize"].GetString()) == "right", "external layout policy restored");
    // Reproduce the live game: no fontScaleFactor member exists at all.
    check(!textField.members.contains("fontScaleFactor"), "layout has no dependency on the unavailable extension");
    std::vector<double> glyphs{20,20,20,30,30,30};
    const auto authored = glyphs;
    auto readSize = [&](std::uint32_t begin, std::uint32_t end) -> std::optional<double> {
        for (auto i = begin; i < end; ++i) if (glyphs[i] != glyphs[begin]) return {};
        return glyphs[begin];
    };
    auto writeSize = [&](std::uint32_t begin, std::uint32_t end, double size) -> std::optional<double> {
        for (auto i = begin; i < end; ++i) glyphs[i] = size;
        return size;
    };
    std::vector<FontRun> previous;
    for (int tick = 0; tick < 1000; ++tick) {
        std::vector<FontRun> runs;
        unsigned budget = 100;
        check(ReadFontRuns(0, 6, readSize, runs, budget), "mixed-size text readable without fontScaleFactor");
        RecoverFontBaselines(runs, previous);
        check(ApplyFontRuns(runs, 1.5, writeSize), "direct size changes applied");
        previous = runs;
    }
    check(glyphs == std::vector<double>({30,30,30,45,45,45}), "mixed sizes enlarge and never compound");
    check(ApplyFontRuns(previous, 1.0, writeSize) && glyphs == authored, "F8 restores every original font run");
    std::vector<FontRun> inherited{{0, 100, 30, 30}};
    RecoverFontBaselines(inherited, {{0, 20, 20, 30}});
    check(inherited[0].base == 20, "longer replacement text does not inherit compounded size");
    unsigned exhausted = 0;
    std::vector<FontRun> bounded;
    check(!ReadFontRuns(0, 6, readSize, bounded, exhausted), "work budget fails before applying partial runs");
    check(!ApplyFontRuns(previous, 1.5, [](auto, auto, auto) -> std::optional<double> { return {}; }), "failed writes cannot report success");
    // Live regression: 18 * 1.25 = 22.5, but the engine returned 22.
    // 0.2.4 marked that write failed and next multiplied 22 instead of 18.
    glyphs = {18,18,22,22,33,33};
    const auto roundedOriginal = glyphs;
    previous.clear();
    auto engineWrite = [&](auto begin, auto end, double requested) -> std::optional<double> {
        const double actual = std::clamp(std::floor(requested), 1.0, 127.0);
        for (auto i = begin; i < end; ++i) glyphs[i] = actual;
        return actual;
    };
    for (int tick = 0; tick < 1000; ++tick) {
        auto planned = PrepareFontRuns(6, tick != 0, previous, readSize);
        check(planned.has_value(), "redraw plan retains original sizes");
        ApplyFontRuns(*planned, 1.25, engineWrite);
        previous = *planned;
    }
    check(glyphs == std::vector<double>({23,23,28,28,41,41}), "fractional products remain stable over 1000 redraws");
    for (const double factor : {1.35, 2.5, 1.0, 1.25, 1.0}) {
        auto planned = PrepareFontRuns(6, true, previous, readSize);
        ApplyFontRuns(*planned, factor, engineWrite);
        previous = *planned;
    }
    check(glyphs == roundedOriginal, "hotkeys and toggles restore the original baseline");
    glyphs = {80,80,90,90,100,100};
    const auto largeOriginal = glyphs;
    auto capped = PrepareFontRuns(6, false, {}, readSize);
    ApplyFontRuns(*capped, 2.5, engineWrite);
    check(glyphs == std::vector<double>(6,127), "font sizes explicitly capped");
    capped = PrepareFontRuns(6, true, *capped, readSize);
    ApplyFontRuns(*capped, 1.0, engineWrite);
    check(glyphs == largeOriginal, "merged clamped runs retain separate original sizes");
    auto partial = PrepareFontRuns(6, true, *capped, readSize);
    ApplyFontRuns(*partial, 1.25, [&](auto begin, auto end, auto size) -> std::optional<double> {
        engineWrite(begin, end, size);
        return {}; // Mutation succeeded but the engine readback failed.
    });
    partial = PrepareFontRuns(6, true, *partial, readSize);
    ApplyFontRuns(*partial, 1.0, engineWrite);
    check(glyphs == largeOriginal, "failed readback cannot promote enlarged sizes to originals");
    check(ExpandedTextHeight(24, 1.5, false) == 36, "single-line height grows with font");
    TextValue roundedField, roundedState;
    roundedField.quantizeHeight = true;
    roundedField.members["_height"] = TextValue(24.05);
    for (int tick = 0; tick < 1000; ++tick) ResizeBoundedText(roundedField, roundedState, 1.35);
    check(roundedField.members["_height"].GetNumber() == 32.45, "twip-rounded box heights do not compound");
    check(ExpandedTextHeight(100, 1.5, true) == 225, "wrapped paragraphs receive extra line capacity");
    check(SupportedRuntime({1,7,104,0}), "user's 1.7.104 runtime accepted");
    check(SupportedRuntime({1,7,99,0}), "1.7.99 runtime accepted");
    check(SupportedRuntime({1,6,1170,0}), "1.6.x preserved");
    check(SupportedRuntime({1,5,97,0}), "SE runtime preserved");
    check(!SupportedRuntime({1,7,105,0}), "unknown future layout rejected");
    check(!SupportedRuntime({1,4,15,0}), "VR rejected");
    check(SkyUIVisibleRows(560, 28) == 20, "original SkyUI row count");
    check(SkyUIVisibleRows(560, 42) == 13, "larger SkyUI rows reduce visible count");
    check(SkyUIVisibleRows(560, 70) == 8, "250 percent SkyUI rows remain bounded");
    check(SkyUIVisibleRows(560, 0) == 0, "invalid row height does not divide by zero");
    check(SkyUIVisibleRows(20, 70) == 1, "small list still permits selection");
    check(ParseNumber("nan", 1.25, 1, 2.5) == 1.25, "NaN must not reach transforms");
    check(ParseNumber("inf", 1.25, 1, 2.5) == 1.25, "infinity rejected");
    check(ParseNumber("1.4oops", 1.25, 1, 2.5) == 1.25, "malformed settings rejected");
    check(ParseNumber("", 1.25, 1, 2.5) == 1.25, "empty settings default");
    check(ParseNumber("9", 1.25, 1, 2.5) == 2.5, "scale bounded");
    check(ParseNumber("1.5  ", 1.25, 1, 2.5) == 1.5, "whitespace allowed");
    check(EffectiveScale(false, 2, 2) == 1, "emergency disable restores baseline");
    check(EffectiveScale(true, 2, 2) == 2.5, "combined profiles bounded");
    check(EffectiveScale(true, 1.25, 0) == 1, "subtitle exclusion restores original");
    check(EffectiveScale(true, 1.25, 1.2) == 1.5, "subtitle scale independent of disabled HUD");
    FakeValue field{3}, holder{2, {{"textField", field}}};
    FakeValue hud{1, {{"SubtitleText", field}, {"SubtitleTextHolder", holder}}};
    std::vector<int> found;
    ForEachSubtitle(hud, [&](const FakeValue& value) { found.push_back(value.id); });
    check(found == std::vector<int>{3}, "HUD subtitle aliases must resize once");
    hud.members.erase("SubtitleText");
    found.clear();
    ForEachSubtitle(hud, [&](const FakeValue& value) { found.push_back(value.id); });
    check(found == std::vector<int>{3}, "HUD holder works before its alias is initialized");
    FakeValue dialogue{4, {{"SubtitleText", FakeValue{5}}}};
    found.clear();
    ForEachSubtitle(dialogue, [&](const FakeValue& value) { found.push_back(value.id); });
    check(found == std::vector<int>{5}, "conversation subtitles discovered directly");
    FakeValue other{6, {{"textField", field}}};
    found.clear();
    ForEachSubtitle(other, [&](const FakeValue& value) { found.push_back(value.id); });
    check(found.empty(), "ordinary text fields are not classified as subtitles");
    double base = 80, current = 80, last = 80;
    for (int i = 0; i < 1000; ++i) { base = Baseline(current, base, last); current = base * 1.5; last = current; }
    check(current == 120 && base == 80, "repeated updates do not compound");
    check(Baseline(90, base, last) == 90, "external transform becomes new baseline");
    check(Baseline(current, base, last) * EffectiveScale(false, 2, 2) == 80, "restore authored scale");
    return failures ? 1 : 0;
}



