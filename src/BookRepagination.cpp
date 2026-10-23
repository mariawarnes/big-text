#include "BookRepagination.h"
#include "BookPages.h"
#include "FontResize.h"
#include <SKSE/SKSE.h>
#include <algorithm>
#include <optional>

namespace bigtext {
namespace {
double Number(RE::GFxValue& object, const char* key, double fallback)
{
    RE::GFxValue value;
    return object.GetMember(key, &value) && value.IsNumber() ? value.GetNumber() : fallback;
}

// Character offset (in the reference field's current layout) of the first line
// at or below `top`: the same lookup BookMenu.as uses to cut a page's text.
std::optional<double> OffsetAtPageTop(RE::GFxValue& reference, double top)
{
    RE::GFxValue line, offset;
    const RE::GFxValue point[]{RE::GFxValue(0.0), RE::GFxValue(top)};
    if (!reference.Invoke("getLineIndexAtPoint", &line, point, 2) || !line.IsNumber() || line.GetNumber() < 0) return {};
    const RE::GFxValue index[]{line};
    if (!reference.Invoke("getLineOffset", &offset, index, 1) || !offset.IsNumber()) return {};
    return offset.GetNumber();
}

// After repagination, show the page that contains the remembered text position.
void ResumeReading(RE::GFxValue& node, RE::GFxValue& reference, RE::GFxValue& pageInfo, double target)
{
    RE::GFxValue note;
    const bool isNote = node.GetMember("bNote", &note) && note.IsBool() && note.GetBool();
    std::uint32_t page = 0;
    for (std::uint32_t i = 0; i < pageInfo.GetArraySize() && i < 4096; ++i) {
        RE::GFxValue entry;
        if (!pageInfo.GetElement(i, &entry)) break;
        const auto offset = OffsetAtPageTop(reference, Number(entry, "pageTop", 0));
        if (!offset || *offset > target) break;
        page = i;
    }
    if (!isNote) page &= ~1u; // two-page spreads keep an even left page
    // The engine tracks which cached page is the current spread by its offset
    // from iPageSetIndex, so keep that offset as it was before the resize.
    const auto delta = static_cast<std::uint32_t>((std::max)(0.0, Number(node, "__bigTextResumeDelta", 0)));
    const std::uint32_t setIndex = page >= delta ? page - delta : 0;
    node.SetMember("iLeftPageNumber", RE::GFxValue(static_cast<double>(page)));
    node.SetMember("iPageSetIndex", RE::GFxValue(static_cast<double>(setIndex)));
    node.Invoke("UpdatePages");
    SKSE::log::info("Book position restored: page={}, setIndex={}, of={}", page, setIndex, pageInfo.GetArraySize());
}

// Re-run the game's own opening sequence with the enlarged text. Calling
// CalculatePagination directly after setTextFormat measured stale line
// geometry (a book of 18 pages came back as 2). SetBookText assigns the text
// afresh and schedules pagination exactly as when the book opened, so the game
// still decides where pages break.
bool Restart(RE::GFxValue& node, RE::GFxMovie* movie, RE::GFxValue& reference)
{
    RE::GFxValue pages, html, note;
    if (!node.GetMember("BookPages", &pages) || !pages.IsArray() ||
        !reference.GetMember("htmlText", &html) || !html.IsString()) return false;
    const std::string text = html.GetString();
    const bool isNote = node.GetMember("bNote", &note) && note.IsBool() && note.GetBool();

    for (std::uint32_t i = 0; i < pages.GetArraySize() && i < 4096; ++i) {
        RE::GFxValue page;
        if (pages.GetElement(i, &page) && page.IsDisplayObject()) page.Invoke("removeMovieClip");
    }
    RE::GFxValue freshPages, freshInfo;
    movie->CreateArray(&freshPages);
    movie->CreateArray(&freshInfo);
    // SetBookText pushes the first page entry itself, so PageInfoA must be empty.
    if (!node.SetMember("BookPages", freshPages) || !node.SetMember("PageInfoA", freshInfo)) return false;
    node.SetMember("iPageSetIndex", RE::GFxValue(0));
    const RE::GFxValue args[]{RE::GFxValue(text.c_str()), RE::GFxValue(isNote)};
    return node.Invoke("SetBookText", nullptr, args, 2);
}
}

bool PrepareBook(RE::GFxValue& node, RE::GFxMovie* movie, double factor)
{
    if (!IsBookMenu(node)) return false;
    RE::GFxValue reference, length, fonts, paged, pageInfo;
    node.GetMember("ReferenceTextField", &reference);
    // Until the engine calls SetBookText, PageInfoA is empty and the reference
    // only holds the authoring placeholder. Leave it alone.
    if (!node.GetMember("PageInfoA", &pageInfo) || !pageInfo.IsArray() || pageInfo.GetArraySize() == 0) return true;
    if (!reference.GetMember("length", &length) || !length.IsNumber() || length.GetNumber() <= 0) return true;

    RE::GFxValue pending;
    if (node.GetMember("__bigTextResume", &pending) && pending.IsNumber() && pending.GetNumber() >= 0) {
        if (Number(node, "iPaginationIndex", -1) >= 0) return true; // still paginating
        const double target = pending.GetNumber();
        node.SetMember("__bigTextResume", RE::GFxValue(-1));
        ResumeReading(node, reference, pageInfo, target);
        return true;
    }

    const bool known = node.GetMember("__bigTextPagedFactor", &paged) && paged.IsNumber();
    if ((known ? paged.GetNumber() : 1.0) == factor) {
        if (!known) node.SetMember("__bigTextPagedFactor", RE::GFxValue(factor));
        return true;
    }
    // Wait for the game's own pagination to finish before restarting it, so
    // two pagination timers never run at once.
    if (Number(node, "iPaginationIndex", -1) >= 0) return true;

    // Remember where the reader is, in text rather than in pages. Measure now,
    // before the text is resized and the layout changes.
    double resume = -1;
    const double oldLeft = (std::max)(0.0, Number(node, "iLeftPageNumber", 0));
    const double oldSet = (std::max)(0.0, Number(node, "iPageSetIndex", 0));
    const auto left = static_cast<std::uint32_t>(oldLeft);
    RE::GFxValue entry;
    if (left > 0 && pageInfo.GetElement(left, &entry))
        if (const auto offset = OffsetAtPageTop(reference, Number(entry, "pageTop", 0))) resume = *offset;

    if (!reference.GetMember("__bigTextFontState", &fonts) || !fonts.IsObject()) {
        movie->CreateObject(&fonts);
        if (!reference.SetMember("__bigTextFontState", fonts)) return true;
    }
    // Glyph sizes only: the reference keeps its autosize and page width, so
    // wrapping and page height remain the book's own. If the sizes cannot be
    // applied (text too large to track) the book stays at its native pagination.
    if (!ResizeTextFonts(reference, fonts, movie, factor, false)) {
        SKSE::log::warn("Book text could not be resized for repagination; keeping native pages");
        node.SetMember("__bigTextPagedFactor", RE::GFxValue(factor));
        return true;
    }
    const bool restarted = Restart(node, movie, reference);
    if (restarted) {
        // SetBookText resets the reader to page one, and the game paginates
        // about 30 ms later. Until our exact restore, keep the old page numbers
        // so the engine's idea of the current spread is not disturbed.
        node.SetMember("iLeftPageNumber", RE::GFxValue(oldLeft));
        node.SetMember("iPageSetIndex", RE::GFxValue(oldSet));
        node.SetMember("__bigTextResumeDelta", RE::GFxValue((std::max)(0.0, oldLeft - oldSet)));
        if (resume > 0) node.SetMember("__bigTextResume", RE::GFxValue(resume));
    }
    SKSE::log::info("Book repagination restarted: factor={}, ok={}", factor, restarted);
    node.SetMember("__bigTextPagedFactor", RE::GFxValue(factor));
    return true;
}
}
