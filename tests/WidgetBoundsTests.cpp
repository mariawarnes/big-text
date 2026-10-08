#include "WidgetBounds.h"
#include "Scale.h"
#include <iostream>
#include <limits>
#include <map>
#include <string>

namespace {
struct Value {
    bool object = true;
    double number = 0;
    std::map<std::string, Value> members;
    readable::WidgetBounds bounds{-75, -150, 325, 0};
    double x = 17, scale = 100;
    int measurements = 0;
    bool measuredOriginal = true;

    Value() = default;
    explicit Value(double value) : object(false), number(value) {}
    bool IsNumber() const { return !object; }
    bool IsObject() const { return object; }
    double GetNumber() const { return number; }
    bool GetMember(const char* key, Value* result) const {
        auto found = members.find(key);
        if (found == members.end()) return false;
        *result = found->second;
        return true;
    }
    bool SetMember(const char* key, const Value& value) { members[key] = value; return true; }
    bool Invoke(const char*, Value* result, Value*, unsigned) {
        ++measurements;
        measuredOriginal &= x == 17 && scale == 100;
        result->members = {{"xMin", Value(bounds.left)}, {"xMax", Value(bounds.right)},
            {"yMin", Value(bounds.top)}, {"yMax", Value(bounds.bottom)}};
        return true;
    }
};
}

int main()
{
    int failures = 0;
    auto check = [&](bool condition, const char* description) {
        if (!condition) { std::cerr << description << '\n'; ++failures; }
    };
    Value clip, state;
    clip.SetMember("_currentframe", Value(1.0));
    auto restore = [&] { clip.x = 17; clip.scale = 100; };
    for (int tick = 0; tick < 10000; ++tick) {
        const double factor = tick < 4000 ? 1.7 : tick < 7000 ? 1.0 : 2.0;
        auto bounds = readable::RememberWidgetBounds(clip, state, restore);
        check(bounds.has_value(), "populated item card provides bounds");
        if (!bounds) break;
        const double centre = (bounds->left + bounds->right) / 2;
        clip.x = readable::AnchoredPosition(17, 17 + centre, factor);
        clip.scale = 100 * factor;
        check(std::abs(clip.x + centre * factor - 142) < .0001,
            "item centre remains fixed across timer ticks, size changes, and reset");
        // Layout can expose transient bounds while a field or parent animates;
        // these must never replace the previously captured authored anchor.
        clip.bounds.left += 1;
        clip.bounds.right += 1;
    }
    check(clip.measurements == 1, "same timeline frame is measured only once");
    check(clip.measuredOriginal, "bounds are measured with the original transform");

    clip.SetMember("_currentframe", Value(2.0));
    clip.bounds = {-100, -240, 450, 0};
    auto apparel = readable::RememberWidgetBounds(clip, state, restore);
    check(apparel && apparel->right == 450 && apparel->top == -240,
        "a new item-card timeline frame captures its own geometry");
    check(clip.measurements == 2 && clip.measuredOriginal,
        "switching item type restores the authored transform before measurement");

    clip.SetMember("_currentframe", Value(3.0));
    clip.bounds = {0, 0, 0, 0};
    check(!readable::RememberWidgetBounds(clip, state, restore), "empty initialization frame is not cached");
    clip.bounds = {-75, -150, 325, 0};
    check(readable::RememberWidgetBounds(clip, state, restore).has_value(),
        "an initially empty frame is retried when content is ready");
    clip.SetMember("_currentframe", Value(4.0));
    clip.bounds.right = std::numeric_limits<double>::infinity();
    check(!readable::RememberWidgetBounds(clip, state, restore), "non-finite bounds are rejected");
    return failures ? 1 : 0;
}
