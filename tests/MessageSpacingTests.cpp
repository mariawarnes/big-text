#include "MessageSpacing.h"
#include <iostream>

int main()
{
    int failures = 0;
    auto check = [&](bool ok, const char* message) { if (!ok) { ++failures; std::cerr << message << '\n'; } };
    using Value = RE::GFxValue;
    auto messages = Value::Make(Value::Kind::Object);
    messages.SetMember("Y_SPACING", Value(15));
    for (double factor : {1.4, 1.8, 2.5}) {
        check(bigtext::ScaleMessageSpacing(messages, factor), "message class is recognized");
        check(RE::TestNumber(messages, "Y_SPACING") == std::round(15 * factor), "line pitch grows with the text");
    }
    bigtext::ScaleMessageSpacing(messages, 1);
    check(RE::TestNumber(messages, "Y_SPACING") == 15, "100% restores the native line pitch");
    auto missing = Value::Make(Value::Kind::Object);
    check(!bigtext::ScaleMessageSpacing(missing, 2) && !missing.HasMember("Y_SPACING"), "other objects are left alone");
    return failures ? 1 : 0;
}
