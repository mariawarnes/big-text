#include "CrashCapture.h"
#include <Windows.h>
#include <DbgHelp.h>
#include <fstream>
#include <iostream>

bool TriggerHandledException()
{
    __try {
        const ULONG_PTR details[]{0, 0};
        RaiseException(EXCEPTION_ACCESS_VIOLATION, 0, 2, details);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return true;
    }
    return false;
}
int main()
{
    const auto directory = std::filesystem::absolute("crash-capture-test");
    std::filesystem::create_directories(directory);
    if (!readable::InstallCrashCapture(directory) || !TriggerHandledException()) return 1;
    const auto path = directory / (L"ReadableSkyrim-access-" + std::to_wstring(GetCurrentProcessId()) + L"-1.dmp");
    std::ifstream file(path, std::ios::binary);
    MINIDUMP_HEADER header{};
    if (!file.read(reinterpret_cast<char*>(&header), sizeof(header)) || header.Signature != MINIDUMP_SIGNATURE) return 2;
    for (ULONG i = 0; i < header.NumberOfStreams; ++i) {
        MINIDUMP_DIRECTORY stream{};
        file.seekg(header.StreamDirectoryRva + i * sizeof(stream));
        if (!file.read(reinterpret_cast<char*>(&stream), sizeof(stream))) return 3;
        if (stream.StreamType != ExceptionStream) continue;
        MINIDUMP_EXCEPTION_STREAM exception{};
        file.seekg(stream.Location.Rva);
        if (!file.read(reinterpret_cast<char*>(&exception), sizeof(exception))) return 4;
        if (exception.ExceptionRecord.ExceptionCode != EXCEPTION_ACCESS_VIOLATION ||
            exception.ThreadId != GetCurrentThreadId()) return 5;
        std::cout << "Original exception and thread captured; normal exception handler still ran.\n";
        return 0;
    }
    return 6;
}
