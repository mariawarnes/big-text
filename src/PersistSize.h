#pragma once
#include <Windows.h>
#include <filesystem>
#include <string>

namespace readable {
inline bool PersistSize(const std::filesystem::path& path, bool enabled, double scale)
{
    const auto filename = path.wstring();
    const auto value = std::to_wstring(scale);
    // Update only these keys; menu multipliers and key bindings stay intact.
    const bool sizeWritten = WritePrivateProfileStringW(L"General", L"Scale", value.c_str(), filename.c_str()) != 0;
    const bool enabledWritten = WritePrivateProfileStringW(L"General", L"Enabled", enabled ? L"1" : L"0", filename.c_str()) != 0;
    return sizeWritten && enabledWritten;
}
}
