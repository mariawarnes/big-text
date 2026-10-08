#include "ButtonAlignment.h"
#include "FontResize.h"
#include <RE/Skyrim.h>

namespace readable {
void AlignButtonArt(RE::GFxValue& button, RE::GFxMovie* movie, double factor)
{
    if (!movie || !button.IsDisplayObject() || !button.HasMember("RefreshArt") || !button.HasMember("SetPlatform")) return;
    RE::GFxValue field, art, parent, state, fonts;
    // ButtonArt is the actual named display child. ButtonArt_mc is merely an
    // ActionScript alias and can temporarily refer to the previous platform's
    // removed clip. Never enumerate the button's transient native members.
    if (!button.GetMember("ButtonArt", &art) || !art.IsDisplayObject() ||
        !art.GetMember("_parent", &parent) || parent != button ||
        !button.GetMember("textField", &field) || !field.IsDisplayObject()) return;
    if (!art.GetMember("__readableArtAlignment", &state) || !state.IsObject()) {
        movie->CreateObject(&state);
        if (!art.SetMember("__readableArtAlignment", state)) return;
    }
    // Journal quest pages expose aliases to footer buttons. If one was visited
    // before its owning row, return its text to native size before scaling the
    // complete row. There is never both font scaling and group scaling here.
    if (field.GetMember("__readableSkyrimFontState", &fonts) && fonts.IsObject())
        ResizeTextFonts(field, fonts, movie, 1);
    AlignButtonArtGeometry(button, field, art, state, factor);
}
}
