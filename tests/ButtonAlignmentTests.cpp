#include "ButtonAlignment.h"
#include <iostream>
#include <limits>
#include <map>
#include <memory>
#include <string>

namespace {
struct Value {
    struct Object;
    std::shared_ptr<Object> object;
    double number = 0;
    Value();
    explicit Value(double number) : number(number) {}
    bool IsNumber() const { return !object; }
    bool IsObject() const { return bool(object); }
    double GetNumber() const { return number; }
    bool GetMember(const char*, Value*) const;
    bool SetMember(const char*, const Value&);
    bool Invoke(const char*, Value*, const Value*, unsigned);
};
struct Value::Object { std::map<std::string, Value> members; double localTop = -3, localBottom = 21; };
Value::Value() : object(std::make_shared<Object>()) {}
bool Value::GetMember(const char* key, Value* result) const {
    if (!object) return false;
    auto it = object->members.find(key);
    if (it == object->members.end()) return false;
    *result = it->second; return true;
}
bool Value::SetMember(const char* key, const Value& value) {
    if (!object) return false;
    object->members[key] = value; return true;
}
double Read(Value& value, const char* key) { return readable::button_detail::Number(value, key).value_or(-999); }
bool Value::Invoke(const char* method, Value* result, const Value*, unsigned) {
    if (std::string(method) == "getLineMetrics") return GetMember("metrics", result);
    if (std::string(method) != "getBounds") return false;
    const double y = Read(*this, "_y");
    result->SetMember("yMin", Value(y + object->localTop));
    result->SetMember("yMax", Value(y + object->localBottom));
    return true;
}
}

int main()
{
    int failures = 0;
    auto check = [&](bool condition, const char* description) {
        if (!condition) { ++failures; std::cerr << description << '\n'; }
    };
    Value button, field, art, state, metrics;
    field.SetMember("_y", Value(-1.0)); field.SetMember("_yscale", Value(100.0));
    metrics.SetMember("ascent", Value(17.0)); metrics.SetMember("descent", Value(3.0));
    field.SetMember("metrics", metrics);
    art.SetMember("_y", Value(12.0));
    for (int tick = 0; tick < 10000; ++tick) {
        const double factor = tick < 5000 ? 1.2 : 2.5;
        check(readable::AlignButtonArtGeometry(button, field, art, state, factor), "live footer artwork can be aligned");
        check(std::abs(Read(art, "_y") - 2) < .0001, "icon centre matches label metrics without accumulating offsets");
    }
    check(readable::AlignButtonArtGeometry(button, field, art, state, 1), "F8 restores icon position");
    check(Read(art, "_y") == 12, "reset uses the original icon position");
    readable::AlignButtonArtGeometry(button, field, art, state, 1.5);
    check(Read(art, "_y") == 2, "enlarging after reset does not use an old scale offset");

    // Keyboard/gamepad artwork is recreated by the native UI. The new clip has
    // different local bounds and its own restore state; old references are not
    // needed to align the replacement.
    Value keyboardArt, keyboardState;
    keyboardArt.object->localTop = 0; keyboardArt.object->localBottom = 16;
    keyboardArt.SetMember("_y", Value(5.0));
    readable::AlignButtonArtGeometry(button, field, keyboardArt, keyboardState, 1.5);
    check(Read(keyboardArt, "_y") == 3, "replacement keyboard artwork aligns using its own bounds");
    readable::AlignButtonArtGeometry(button, field, keyboardArt, keyboardState, 1);
    check(Read(keyboardArt, "_y") == 5, "replacement glyph restores its own native position");

    metrics.SetMember("ascent", Value(21.0));
    readable::AlignButtonArtGeometry(button, field, keyboardArt, keyboardState, 1.5);
    check(Read(keyboardArt, "_y") == 5, "changed label metrics are measured again");
    metrics.SetMember("ascent", Value(std::numeric_limits<double>::infinity()));
    check(!readable::AlignButtonArtGeometry(button, field, keyboardArt, keyboardState, 1.5), "invalid metrics leave artwork untouched");
    check(Read(keyboardArt, "_y") == 5, "invalid metrics cannot write a non-finite position");

    // RefreshArt runs while a directly scaled button is still at 150%.
    // For an authored 28-unit button and a 24-unit glyph, it writes (42-24)/2
    // = 9 instead of the native (28-24)/2 = 2. Preserve the corrected baseline,
    // including authored scales other than 100%, for a later reset.
    metrics.SetMember("ascent", Value(17.0));
    Value scaledButton, widget, changedArt, changedState;
    widget.SetMember("_yscale", Value(80.0));
    scaledButton.SetMember("__readableWidget", widget);
    scaledButton.SetMember("_yscale", Value(120.0));
    changedArt.SetMember("_height", Value(24.0));
    changedArt.SetMember("_y", Value(9.0));
    check(readable::AlignButtonArtGeometry(scaledButton, field, changedArt, changedState, 1.5),
        "platform artwork created in a scaled button aligns successfully");
    check(Read(changedState, "nativeY") == 2, "platform change stores native Y after removing parent scale");
    readable::AlignButtonArtGeometry(scaledButton, field, changedArt, changedState, 1);
    check(Read(changedArt, "_y") == 2, "F8 restores native alignment after a scaled platform change");
    check(Read(changedState, "nativeY") == 2, "existing native baseline is not recovered a second time");

    Value immediateArt, immediateState;
    immediateArt.SetMember("_height", Value(24.0));
    immediateArt.SetMember("_y", Value(9.0));
    check(readable::AlignButtonArtGeometry(scaledButton, field, immediateArt, immediateState, 1),
        "reset can be the replacement artwork's first alignment tick");
    check(Read(immediateArt, "_y") == 2, "immediate reset repairs the still-scaled native RefreshArt offset");

    Value rowButton, rowWidget, rowArt, rowState;
    rowWidget.SetMember("_yscale", Value(100.0));
    rowButton.SetMember("__readableWidget", rowWidget);
    rowButton.SetMember("_yscale", Value(100.0));
    rowArt.SetMember("_y", Value(5.0));
    check(readable::AlignButtonArtGeometry(rowButton, field, rowArt, rowState, 1),
        "a journal button enlarged only by its enclosing row needs no native-height recovery");
    check(Read(rowArt, "_y") == 5, "row scaling does not alter the button's own authored baseline");
    return failures ? 1 : 0;
}
