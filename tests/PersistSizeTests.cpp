#include "PersistSize.h"
#include <fstream>
#include <iostream>

int main()
{
    const auto path = std::filesystem::temp_directory_path() / (L"ReadableSkyrim-settings-" + std::to_wstring(GetCurrentProcessId()) + L".ini");
    { std::ofstream file(path); file << "[General]\nScale=1.25\nEnabled=1\nStep=0.15\n[Keys]\nLarger=65\n[Menus]\nSubtitles=1.4\n[TextSizes]\nBooks=175\nSkyUI=125\n"; }
    auto read = [&](const wchar_t* section, const wchar_t* key) {
        wchar_t buffer[128]{};
        GetPrivateProfileStringW(section, key, L"", buffer, 128, path.c_str());
        return std::wstring(buffer);
    };
    bool ok = readable::PersistSize(path, true, 1.85);
    ok = ok && std::stod(read(L"General", L"Scale")) == 1.85 && read(L"General", L"Enabled") == L"1";
    ok = ok && readable::PersistSize(path, false, 1.85) && read(L"General", L"Enabled") == L"0";
    ok = ok && std::stod(read(L"General", L"Scale")) == 1.85;
    ok = ok && read(L"General", L"Step") == L"0.15" && read(L"Keys", L"Larger") == L"65" && read(L"Menus", L"Subtitles") == L"1.4";
    ok = ok && readable::PersistSize(path, true, 1.1) && std::stod(read(L"General", L"Scale")) == 1.1;
    ok = ok && read(L"TextSizes", L"Books") == L"175" && read(L"TextSizes", L"SkyUI") == L"125";
    std::filesystem::remove(path);
    std::cout << (ok ? "Size/toggle round trip and unrelated settings preserved\n" : "Persistence failed\n");
    return ok ? 0 : 1;
}
