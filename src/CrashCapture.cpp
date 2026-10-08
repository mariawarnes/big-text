#include "CrashCapture.h"
#include <Windows.h>
#include <DbgHelp.h>
#include <atomic>
#include <cwchar>

namespace readable {
namespace {
using WriteDump = decltype(&MiniDumpWriteDump);
WriteDump writeDump;
HANDLE requested, completed;
std::atomic_flag capturing = ATOMIC_FLAG_INIT;
EXCEPTION_POINTERS* exceptionPointers;
DWORD exceptionThread;
wchar_t dumpPaths[4][MAX_PATH]{};
unsigned count;

DWORD WINAPI DumpWorker(void*)
{
    while (WaitForSingleObject(requested, INFINITE) == WAIT_OBJECT_0) {
        const auto file = CreateFileW(dumpPaths[count++], GENERIC_WRITE, FILE_SHARE_READ,
            nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (file != INVALID_HANDLE_VALUE) {
            MINIDUMP_EXCEPTION_INFORMATION info{exceptionThread, exceptionPointers, FALSE};
            writeDump(GetCurrentProcess(), GetCurrentProcessId(), file, MiniDumpNormal, &info, nullptr, nullptr);
            CloseHandle(file);
        }
        SetEvent(completed);
        if (count == 4) return 0;
    }
    return 0;
}
LONG CALLBACK OnException(EXCEPTION_POINTERS* info)
{
    if (!info || !info->ExceptionRecord || info->ExceptionRecord->ExceptionCode != EXCEPTION_ACCESS_VIOLATION ||
        capturing.test_and_set()) return EXCEPTION_CONTINUE_SEARCH;
    if (count < 4) {
        exceptionPointers = info;
        exceptionThread = GetCurrentThreadId();
        SetEvent(requested);
        // Keep this thread/context alive until the separate dump writer finishes.
        WaitForSingleObject(completed, INFINITE);
    }
    capturing.clear();
    return EXCEPTION_CONTINUE_SEARCH;
}
}
bool InstallCrashCapture(const std::filesystem::path& directory)
{
    auto module = LoadLibraryExW(L"dbghelp.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
    if (!module) return false;
    writeDump = reinterpret_cast<WriteDump>(GetProcAddress(module, "MiniDumpWriteDump"));
    if (!writeDump) return false;
    for (unsigned i = 0; i < 4; ++i) {
        const auto name = directory / (L"ReadableSkyrim-access-" + std::to_wstring(GetCurrentProcessId()) + L"-" + std::to_wstring(i + 1) + L".dmp");
        if (name.native().size() >= MAX_PATH) return false;
        wcscpy_s(dumpPaths[i], name.c_str());
    }
    requested = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    completed = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    if (!requested || !completed) return false;
    const auto worker = CreateThread(nullptr, 0, DumpWorker, nullptr, 0, nullptr);
    if (!worker) return false;
    CloseHandle(worker);
    return AddVectoredExceptionHandler(1, OnException) != nullptr;
}
}
