#include "FontResize.h"
#include "FontRuns.h"
#include "TextLayout.h"

namespace bigtext {
namespace {
std::optional<double> ReadSize(RE::GFxValue& field, std::uint32_t begin, std::uint32_t end)
{
    RE::GFxValue format, size;
    const RE::GFxValue args[]{RE::GFxValue(begin), RE::GFxValue(end)};
    if (!field.Invoke("getTextFormat", &format, args, 2) || !format.IsObject() ||
        !format.GetMember("size", &size) || !size.IsNumber()) return {};
    return size.GetNumber();
}
std::vector<FontRun> LoadRuns(RE::GFxValue& state)
{
    RE::GFxValue array, item, begin, end, base, last;
    std::vector<FontRun> runs;
    if (!state.GetMember("runs", &array) || !array.IsArray()) return runs;
    for (std::uint32_t i = 0; i < array.GetArraySize() && i < 4096; ++i) {
        if (array.GetElement(i, &item) && item.GetMember("begin", &begin) && begin.IsNumber() &&
            item.GetMember("end", &end) && end.IsNumber() && item.GetMember("base", &base) && base.IsNumber() &&
            item.GetMember("last", &last) && last.IsNumber())
            runs.push_back({static_cast<std::uint32_t>(begin.GetNumber()), static_cast<std::uint32_t>(end.GetNumber()), base.GetNumber(), last.GetNumber()});
    }
    return runs;
}
bool SaveRuns(RE::GFxValue& state, RE::GFxMovie* movie, const std::vector<FontRun>& runs)
{
    RE::GFxValue array;
    movie->CreateArray(&array);
    for (const auto& run : runs) {
        RE::GFxValue item;
        movie->CreateObject(&item);
        item.SetMember("begin", RE::GFxValue(run.begin));
        item.SetMember("end", RE::GFxValue(run.end));
        item.SetMember("base", RE::GFxValue(run.base));
        item.SetMember("last", RE::GFxValue(run.last));
        if (!array.PushBack(item)) return false;
    }
    return state.SetMember("runs", array);
}
}

bool ResizeTextFonts(RE::GFxValue& field, RE::GFxValue& state, RE::GFxMovie* movie, double factor, bool resizeBounds)
{
    RE::GFxValue length, html, lastHtml, lastFactor, plain, lastPlain;
    if (!field.GetMember("length", &length) || !length.IsNumber() || length.GetNumber() <= 0 || length.GetNumber() > 100000 ||
        !field.GetMember("htmlText", &html) || !html.IsString() ||
        !field.GetMember("text", &plain) || !plain.IsString()) return false;
    if (state.GetMember("lastHtml", &lastHtml) && lastHtml.IsString() &&
        std::string_view(html.GetString()) == lastHtml.GetString() &&
        state.GetMember("factor", &lastFactor) && lastFactor.IsNumber() && lastFactor.GetNumber() == factor)
        return true;

    const auto previous = LoadRuns(state);
    const bool sameText = state.GetMember("lastPlain", &lastPlain) && lastPlain.IsString() &&
        std::string_view(lastPlain.GetString()) == plain.GetString();
    auto prepared = PrepareFontRuns(static_cast<std::uint32_t>(length.GetNumber()), sameText, previous,
        [&](auto begin, auto end) { return ReadSize(field, begin, end); });
    if (!prepared) return false;
    auto& runs = *prepared;
    // Persist originals BEFORE any mutation, including writes whose readback fails.
    if (!SaveRuns(state, movie, runs) || !state.SetMember("lastPlain", plain)) return false;
    if (resizeBounds) ResizeBoundedText(field, state, factor);
    bool result = ApplyFontRuns(runs, factor, [&](auto begin, auto end, double size) -> std::optional<double> {
        RE::GFxValue format, ignored;
        movie->CreateObject(&format, "TextFormat");
        // Only size is set; colors, fonts, emphasis, links and paragraph styles
        // stay on their existing character ranges. Never rewrite htmlText.
        if (!format.SetMember("size", RE::GFxValue(size))) return {};
        const RE::GFxValue args[]{RE::GFxValue(begin), RE::GFxValue(end), format};
        if (!field.Invoke("setTextFormat", &ignored, args, 3)) return {};
        return ReadSize(field, begin, end);
    });
    if (!SaveRuns(state, movie, runs)) return false;
    if (result && field.GetMember("htmlText", &html)) {
        state.SetMember("lastHtml", html);
        state.SetMember("factor", RE::GFxValue(factor));
    }
    return result;
}
}

