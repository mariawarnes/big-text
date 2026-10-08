#include "SkyUIAdapter.h"
#include "SkyUI.h"
#include "Scale.h"
#include <optional>

namespace readable {
namespace {
std::optional<double> Number(const RE::GFxValue& object, const char* key)
{
    RE::GFxValue value;
    if (!object.GetMember(key, &value) || !value.IsNumber() || !std::isfinite(value.GetNumber())) return {};
    return value.GetNumber();
}

bool ScaleNumber(RE::GFxValue& object, const char* key, double factor, bool reset = false)
{
    auto current = Number(object, key);
    if (!current || *current < 0) return false;
    const auto baseKey = std::string("__readableSkyBase_") + key;
    const auto lastKey = std::string("__readableSkyLast_") + key;
    auto base = Number(object, baseKey.c_str()), last = Number(object, lastKey.c_str());
    const double baseline = !reset && base && last ? Baseline(*current, *base, *last) : *current;
    const double target = std::string_view(key) == "size" ? std::clamp(std::round(baseline * factor), 1.0, 127.0) : baseline * factor;
    if (!object.SetMember(baseKey.c_str(), RE::GFxValue(baseline))) return false;
    if (std::abs(*current - target) < .001) {
        object.SetMember(lastKey.c_str(), RE::GFxValue(*current));
        return false;
    }
    if (!object.SetMember(key, RE::GFxValue(target))) return false;
    const auto actual = Number(object, key);
    if (!actual) return false;
    object.SetMember(lastKey.c_str(), RE::GFxValue(*actual));
    return std::abs(*actual - *current) >= .001;
}

bool ScaleFormat(RE::GFxValue& column, RE::GFxMovie* movie, double factor)
{
    RE::GFxValue format, owned;
    if (!column.GetMember("textFormat", &format) || !format.IsObject()) return false;
    if (!column.GetMember("__readableSkyFormat", &owned) || !(format == owned)) {
        if (factor == 1.0) return false;
        // SkyUI shares default TextFormat objects between columns. Clone before
        // changing size so future layouts never inherit already-scaled defaults.
        movie->CreateObject(&owned, "TextFormat");
        if (!owned.IsObject()) return false;
        constexpr std::array properties{"font", "size", "color", "bold", "italic", "underline", "url", "target", "align", "leftMargin", "rightMargin", "indent", "leading", "tabStops", "bullet", "kerning", "letterSpacing"};
        for (auto key : properties) {
            RE::GFxValue value;
            if (format.GetMember(key, &value)) owned.SetMember(key, value);
        }
        if (!column.SetMember("__readableSkyFormat", owned) || !column.SetMember("textFormat", owned)) return false;
    }
    return ScaleNumber(owned, "size", factor);
}
}

bool ResizeSkyUIList(RE::GFxValue& list, RE::GFxMovie* movie, double factor)
{
    RE::GFxValue layout, columns;
    if (!list.GetMember("layout", &layout) || !layout.IsObject() ||
        !layout.GetMember("columnLayoutData", &columns) || !columns.IsArray() ||
        !list.HasMember("requestInvalidate") || !list.HasMember("getClipByIndex")) return false;
    const auto height = Number(list, "listHeight");
    const auto row = Number(layout, "_entryHeight");
    const auto generation = Number(layout, "_layoutUpdateCount");
    if (!height || !row || !generation || *row <= 0 || columns.GetArraySize() > 64) return false;
    RE::GFxValue detected;
    if (!list.GetMember("__readableSkyDetected", &detected)) {
        list.SetMember("__readableSkyDetected", RE::GFxValue(true));
        SKSE::log::info("SkyUI tabular list adapter active");
    }

    const auto previousGeneration = Number(layout, "__readableSkyGeneration");
    const bool regenerated = !previousGeneration || *previousGeneration != *generation;
    bool changed = ScaleNumber(layout, "_entryHeight", factor, regenerated);
    for (std::uint32_t i = 0; i < columns.GetArraySize(); ++i) {
        RE::GFxValue column;
        if (!columns.GetElement(i, &column) || !column.IsObject()) continue;
        const auto type = Number(column, "type");
        if (!type || (*type != 2 && *type != 3)) continue; // text and item-name columns
        changed = ScaleFormat(column, movie, factor) || changed;
        changed = ScaleNumber(column, "height", factor) || changed;
        changed = ScaleNumber(column, "y", factor) || changed;
    }
    const double nextGeneration = *generation + (changed ? 1 : 0);
    layout.SetMember("__readableSkyGeneration", RE::GFxValue(nextGeneration));
    if (changed) {
        const double rowHeight = *Number(layout, "_entryHeight");
        layout.SetMember("_layoutUpdateCount", RE::GFxValue(nextGeneration));
        list.SetMember("entryHeight", RE::GFxValue(rowHeight));
        list.SetMember("_maxListIndex", RE::GFxValue(SkyUIVisibleRows(*height, rowHeight)));
        // SkyUI rebuilds hit areas, selection indicators and scroll bounds using
        // its own code. Defer through its existing scheduler, respecting suspension.
        list.Invoke("requestInvalidate");
    }
    return true;
}
}
