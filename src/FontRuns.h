#pragma once
#include "Scale.h"
#include <cstdint>
#include <optional>
#include <vector>

namespace readable {
struct FontRun {
    std::uint32_t begin, end;
    double base, last;
};

// TextFormat.size is null for mixed-size ranges. Split only those ranges;
// ordinary labels need one query. Abort before mutation if the budget is exceeded.
template <class ReadSize>
bool ReadFontRuns(std::uint32_t begin, std::uint32_t end, ReadSize& read,
    std::vector<FontRun>& runs, unsigned& budget)
{
    if (begin >= end || budget == 0) return false;
    --budget;
    const auto size = read(begin, end);
    if (size && std::isfinite(*size) && *size > 0) {
        if (!runs.empty() && runs.back().end == begin && runs.back().base == *size)
            runs.back().end = end;
        else runs.push_back({begin, end, *size, *size});
        return true;
    }
    if (end - begin <= 1) return false;
    const auto middle = begin + (end - begin) / 2;
    return ReadFontRuns(begin, middle, read, runs, budget) && ReadFontRuns(middle, end, read, runs, budget);
}

// An engine text replacement can retain our last font size. Recover the old
// baseline by range rather than multiplying the inherited size again.
inline void RecoverFontBaselines(std::vector<FontRun>& current, const std::vector<FontRun>& previous)
{
    for (auto& run : current) {
        bool matched = false;
        for (const auto& old : previous) {
            if (old.begin <= run.begin && old.end >= run.end) {
                run.base = Baseline(run.base, old.base, old.last);
                matched = true;
                break;
            }
        }
        if (!matched && previous.size() == 1)
            run.base = Baseline(run.base, previous[0].base, previous[0].last);
    }
}

template <class ReadSize>
std::optional<std::vector<FontRun>> PrepareFontRuns(std::uint32_t length, bool sameText,
    const std::vector<FontRun>& previous, ReadSize&& read)
{
    if (sameText && !previous.empty()) return previous;
    std::vector<FontRun> runs;
    unsigned budget = 4096;
    if (!ReadFontRuns(0, length, read, runs, budget)) return {};
    RecoverFontBaselines(runs, previous);
    return runs;
}

template <class WriteSize>
bool ApplyFontRuns(std::vector<FontRun>& runs, double factor, WriteSize&& write)
{
    bool success = true;
    for (auto& run : runs) {
        // Skyrim quantizes TextFormat sizes to integer points and caps at 127.
        // Track the engine's output, not an unrepresentable fractional request.
        const double target = std::clamp(std::round(run.base * factor), 1.0, 127.0);
        const std::optional<double> actual = write(run.begin, run.end, target);
        if (actual && std::isfinite(*actual) && *actual > 0) run.last = *actual;
        else success = false;
    }
    return success;
}
}
