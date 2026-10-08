#include "MapTraversal.h"
#include <map>
#include <memory>
#include <vector>
#include <iostream>

struct Node;
struct Value {
    std::shared_ptr<Node> node;
    double number = -1;
    unsigned length = 0;
    bool array = false;
    Value() = default;
    explicit Value(double n) : number(n) {}
    bool IsDisplayObject() const { return node != nullptr; }
    bool IsNumber() const { return number >= 0; }
    double GetNumber() const { return number; }
    bool IsArray() const { return array; }
    unsigned GetArraySize() const { return length; }
    bool GetMember(const char*, Value*) const;
    bool Invoke(const char*, Value*, const Value* = nullptr, unsigned = 0) const;
    // No VisitMembers API: broad enumeration must not be required by this pass.
};
struct Node {
    int id = 0;
    std::map<std::string, Value> members;
    std::map<unsigned, Value> depths;
};
bool Value::GetMember(const char* key, Value* out) const {
    const auto it = node->members.find(key);
    if (it == node->members.end()) return false;
    *out = it->second; return true;
}
bool Value::Invoke(const char* method, Value* out, const Value* args, unsigned) const {
    if (std::string(method) == "getNextHighestDepth") {
        *out = Value(node->depths.empty() ? 0 : node->depths.rbegin()->first + 1); return true;
    }
    if (std::string(method) != "getInstanceAtDepth" || !args) return false;
    const auto it = node->depths.find(static_cast<unsigned>(args->number));
    if (it == node->depths.end()) return false;
    *out = it->second; return true;
}
struct Movie {
    std::map<std::string, Value> paths;
    bool GetVariable(Value* out, const char* path) {
        const auto it = paths.find(path);
        if (it == paths.end()) return false;
        *out = it->second; return true;
    }
};
Value Display(int id) { Value v; v.node = std::make_shared<Node>(); v.node->id = id; return v; }
int main() {
    Movie movie;
    auto container = Display(1), marker = Display(2), clip = Display(3);
    clip.node->members["MarkerNameField"] = Display(4);
    marker.node->members["TextClip"] = clip;
    container.node->depths[7] = marker; // Swapped to top depth; lower entries removed.
    container.node->members["removedMarker"] = Display(99); // Stale alias must never be visited.
    movie.paths["_root.MarkerClips"] = container;
    movie.paths["_root.Bottom"] = Display(5);
    movie.paths["_root.MarkerDescriptionHolder.Description.Title"] = Display(6);
    movie.paths["_root.LocalMapFader.MapClip.LocationTextClip.LocationText"] = Display(8);
    std::vector<int> fields;
    int footers = 0;
    auto run = [&] {
        readable::VisitMapText<Value>(movie, [&](Value& v) { fields.push_back(v.node->id); },
            [&](Value& v) { if (v.node->id == 5) ++footers; });
    };
    run();
    if (fields != std::vector<int>{6, 4, 8} || footers != 1) return 1;
    // Removing/replacing the marker must not retain the previous field.
    container.node->depths.clear(); fields.clear(); run();
    if (fields != std::vector<int>{6, 8}) return 2;
    clip.node->members["MarkerNameField"] = Display(9);
    container.node->depths[0] = marker; fields.clear(); run();
    if (fields != std::vector<int>{6, 9, 8}) return 3;
    std::cout << "Live map traversal, removed aliases, sparse depths and replacement passed\n";
}
