#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <Windows.h>
#include <cstdint>
#include <cstring>
#include <iostream>

int wmain(int argc, wchar_t** argv)
{
    if (argc != 2) return 2;
    // Inspect the exported data without running DllMain or any plugin/game code.
    auto module = LoadLibraryExW(argv[1], nullptr, DONT_RESOLVE_DLL_REFERENCES);
    if (!module) { std::cerr << "Cannot map DLL: " << GetLastError() << '\n'; return 2; }
    auto* data = reinterpret_cast<const unsigned char*>(GetProcAddress(module, "SKSEPlugin_Version"));
    if (!data) { FreeLibrary(module); std::cerr << "Missing metadata export\n"; return 1; }
    auto read = [&](std::size_t offset) { std::uint32_t value; std::memcpy(&value, data + offset, sizeof(value)); return value; };
    const auto schema = read(0), version = read(4), extended = read(0x304), flags = read(0x308);
    int failures = 0;
    auto check = [&](bool ok, const char* text) { if (!ok) { std::cerr << text << '\n'; ++failures; } };
    check(schema == 1, "Unsupported SKSE metadata schema");
    check(version == 0x01000000, "Unexpected plugin version (expected 1.0.0)");
    check(std::strcmp(reinterpret_cast<const char*>(data + 8), "Big Text") == 0,
          "Unexpected plugin display name (expected Big Text)");
    check((flags & ~7u) == 0, "SKSE rejects unknown version-independence flags");
    check((flags & 1u) != 0, "Address Library declaration missing");
    check((extended & 2u) != 0, "Address Library format-5 support missing");
    // SKSE PluginManager.cpp: version-independent plugins on >=1.6.629 need
    // either StructsPost629 (bit 2) or the generic-layout exception (ex bit 0).
    check((flags & 4u) != 0 || (extended & 1u) != 0,
          "SKSE would disable this DLL: only compatible with versions earlier than 1.6.629");
    check(GetProcAddress(module, "SKSEPlugin_Load") != nullptr, "Missing load export");
    check(GetProcAddress(module, "SKSEPlugin_Query") != nullptr, "Missing query export");
    std::cout << "version=0x" << std::hex << version << " extended=0x" << extended << " flags=0x" << flags << '\n';
    FreeLibrary(module);
    return failures ? 1 : 0;
}














