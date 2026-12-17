#pragma once
// Narrow GFx test double for exercising the production centred-list adapter.
// In particular, TextField deliberately lacks MovieClip-only methods.
#include <cstdint>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace RE {
struct TestNode;
class GFxValue {
public:
    enum class Kind { Undefined, Null, Number, Bool, String, Object, Clip, Text, Array };
    struct DisplayInfo {
        std::optional<double> x, y, sx, sy;
        void SetPosition(double a, double b) { x = a; y = b; }
        void SetScale(double a, double b) { sx = a; sy = b; }
    };
    Kind kind = Kind::Undefined;
    double number = 0;
    bool boolean = false;
    std::string string;
    std::shared_ptr<TestNode> node;
    GFxValue() = default;
    explicit GFxValue(double n) : kind(Kind::Number), number(n) {}
    explicit GFxValue(int n) : GFxValue(double(n)) {}
    explicit GFxValue(bool b) : kind(Kind::Bool), boolean(b) {}
    explicit GFxValue(const char* s) : kind(Kind::String), string(s) {}
    static GFxValue Make(Kind);
    bool IsNumber() const { return kind == Kind::Number; }
    bool IsBool() const { return kind == Kind::Bool; }
    bool IsString() const { return kind == Kind::String; }
    bool IsObject() const { return node != nullptr; }
    bool IsArray() const { return kind == Kind::Array; }
    bool IsDisplayObject() const { return kind == Kind::Clip || kind == Kind::Text; }
    double GetNumber() const { return number; }
    bool GetBool() const { return boolean; }
    const char* GetString() const { return string.c_str(); }
    void SetNull() { kind = Kind::Null; node.reset(); }
    bool GetMember(const char*, GFxValue*) const;
    bool SetMember(const char*, const GFxValue&);
    bool HasMember(const char*) const;
    bool Invoke(const char*, GFxValue* = nullptr, const GFxValue* = nullptr, unsigned = 0);
    bool SetDisplayInfo(const DisplayInfo&);
    bool CreateEmptyMovieClip(GFxValue*, const char*, std::int32_t);
    std::uint32_t GetArraySize() const { return 0; }
    bool operator==(const GFxValue& other) const { return node && node == other.node; }
};
struct TestNode {
    std::map<std::string, GFxValue> members;
    bool failDrawing = false;
    int unsupportedTextMethods = 0;
    int transformWrites = 0;
};
inline GFxValue GFxValue::Make(Kind k) {
    GFxValue v; v.kind = k; v.node = std::make_shared<TestNode>();
    if (v.IsDisplayObject()) {
        for (const char* key : {"_x", "_y", "_width", "_height"}) v.SetMember(key, GFxValue(0));
        v.SetMember("_xscale", GFxValue(100)); v.SetMember("_yscale", GFxValue(100));
    }
    return v;
}
inline bool GFxValue::GetMember(const char* key, GFxValue* out) const {
    if (!node) return false;
    const auto it = node->members.find(key);
    if (it == node->members.end()) return false;
    *out = it->second; return true;
}
inline bool GFxValue::SetMember(const char* key, const GFxValue& v) {
    if (!node) return false; node->members[key] = v; return true;
}
inline bool GFxValue::HasMember(const char* key) const {
    if (kind == Kind::Text && std::string(key) == "getTextFormat") return true;
    GFxValue v; return GetMember(key, &v);
}
inline double TestNumber(const GFxValue& value, const char* key, double fallback = 0) {
    GFxValue v; return value.GetMember(key, &v) && v.IsNumber() ? v.GetNumber() : fallback;
}
inline void TestToGlobal(GFxValue value, double& x, double& y) {
    for (unsigned depth = 0; depth < 16 && value.IsDisplayObject(); ++depth) {
        x = TestNumber(value, "_x") + x * TestNumber(value, "_xscale", 100) / 100;
        y = TestNumber(value, "_y") + y * TestNumber(value, "_yscale", 100) / 100;
        GFxValue parent; if (!value.GetMember("_parent", &parent)) break; value = parent;
    }
}
inline bool GFxValue::Invoke(const char* name, GFxValue* out, const GFxValue* args, unsigned count) {
    const std::string method(name);
    if (method == "isConfirming" && HasMember("confirming")) return GetMember("confirming", out);
    if (method == "removeElement" && count == 1) { SetMember("constrained", GFxValue(false)); return true; }
    if (method == "addElement" && count == 2) { SetMember("constrained", GFxValue(true)); return true; }
    if (kind == Kind::Text) {
        if (method != "getTextFormat") { ++node->unsupportedTextMethods; return false; }
        *out = Make(Kind::Object);
        GFxValue align; if (!GetMember("align", &align)) align = GFxValue("left");
        out->SetMember("align", align); return true;
    }
    if (kind != Kind::Clip) return false;
    if ((method == "localToGlobal" || method == "globalToLocal") && count == 1) {
        GFxValue point = args[0]; double x = TestNumber(point, "x"), y = TestNumber(point, "y");
        if (method == "localToGlobal") TestToGlobal(*this, x, y);
        else {
            double ox = 0, oy = 0, ex = 1, ey = 1;
            TestToGlobal(*this, ox, oy); TestToGlobal(*this, ex, ey);
            x = (x - ox) / (ex - ox); y = (y - oy) / (ey - oy);
        }
        point.SetMember("x", GFxValue(x)); point.SetMember("y", GFxValue(y)); return true;
    }
    if (method == "getBounds") {
        *out = Make(Kind::Object);
        const bool ownSpace = count == 1 && args[0] == *this;
        const double x = ownSpace ? 0 : TestNumber(*this, "_x"), y = ownSpace ? 0 : TestNumber(*this, "_y");
        out->SetMember("xMin", GFxValue(x)); out->SetMember("yMin", GFxValue(y));
        out->SetMember("xMax", GFxValue(x + TestNumber(*this, "_width")));
        out->SetMember("yMax", GFxValue(y + TestNumber(*this, "_height"))); return true;
    }
    if (method == "getNextHighestDepth") { *out = GFxValue(1000); return true; }
    if (method == "setMask" && count == 1) { SetMember("testMask", args[0]); return true; }
    if (method == "clear" || method == "beginFill" || method == "moveTo" || method == "lineTo" || method == "endFill") {
        GFxValue parent;
        return !node->failDrawing && !(GetMember("_parent", &parent) && parent.node->failDrawing);
    }
    return false;
}
inline bool GFxValue::SetDisplayInfo(const DisplayInfo& info) {
    if (!IsDisplayObject()) return false;
    if (info.x) SetMember("_x", GFxValue(*info.x)); if (info.y) SetMember("_y", GFxValue(*info.y));
    if (info.sx) SetMember("_xscale", GFxValue(*info.sx)); if (info.sy) SetMember("_yscale", GFxValue(*info.sy));
    ++node->transformWrites; return true;
}
inline bool GFxValue::CreateEmptyMovieClip(GFxValue* out, const char* name, std::int32_t) {
    *out = Make(Kind::Clip); out->SetMember("_parent", *this); return SetMember(name, *out);
}
class GFxMovie {
public:
    void CreateObject(GFxValue* out) { *out = GFxValue::Make(GFxValue::Kind::Object); }
    bool GetVariable(GFxValue*, const char*) const { return false; }
};
}
