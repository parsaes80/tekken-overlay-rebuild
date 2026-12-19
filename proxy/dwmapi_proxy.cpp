// dwmapi.dll proxy: forwards every export to the system dwmapi.dll, installs a staged update and loads
// TekkenOverlay\Tekken8Overlay.dll.

#include <windows.h>

#include <cstdarg>
#include <cstdio>
#include <string>

#include "update.h"

static HMODULE g_self;

static std::wstring OwnDirectory()
{
    wchar_t path[MAX_PATH];
    const DWORD length = GetModuleFileNameW(g_self, path, MAX_PATH);
    std::wstring result(path, length);
    return result.substr(0, result.find_last_of(L"\\/"));
}

//===== TekkenOverlay\dwmapi-proxy.log, only when TekkenOverlay\fps-diag exists or an update is staged =====
static HANDLE g_log = INVALID_HANDLE_VALUE;

void Log(const char* format, ...)
{
    if (g_log == INVALID_HANDLE_VALUE)
        return;
    char line[1024];
    va_list args;
    va_start(args, format);
    int length = std::vsnprintf(line, sizeof line - 2, format, args);
    va_end(args);
    length = length < static_cast<int>(sizeof line) - 2 ? length : static_cast<int>(sizeof line) - 2;
    line[length++] = '\r';
    line[length++] = '\n';
    DWORD written;
    WriteFile(g_log, line, length, &written, nullptr);
}

static DWORD WINAPI LoadOverlay(LPVOID)
{
    const std::wstring game = OwnDirectory();
    const std::wstring overlay = game + L"\\TekkenOverlay\\Tekken8Overlay.dll";
    const std::optional<std::string> updated = InstallStagedUpdate(game);
    HMODULE module = LoadLibraryW(overlay.c_str());
    if (!module && updated) {
        Log("update: %s did not load (error %lu); restoring the previous version", updated->c_str(), GetLastError());
        RestorePreviousVersion(game, *updated);
        module = LoadLibraryW(overlay.c_str());
    }
    if (module)
        Log("overlay loaded: %ls", overlay.c_str());
    else if (GetFileAttributesW(overlay.c_str()) == INVALID_FILE_ATTRIBUTES)
        MessageBoxW(nullptr, (L"Tekken8Overlay.dll not found:\n" + overlay).c_str(), L"Tekken Overlay", MB_ICONWARNING);
    else
        MessageBoxW(nullptr, (L"Could not load " + overlay).c_str(), L"Tekken Overlay", MB_ICONWARNING);
    return 0;
}

#define X(index, ordinal, name, symbol) +1
constexpr int ExportCount = 0
#include "dwmapi_exports.inc"
    ;
#undef X

extern "C" {

// Jump targets, one per export; the stubs below index into this table.
void* g_dwmapiTargets[ExportCount];

// Target for exports the system dwmapi.dll lacks: any arguments are ignored, E_NOTIMPL returned.
HRESULT WINAPI DwmapiNotImplemented() { return static_cast<HRESULT>(0x80004001); }

// Each export only jumps to its target, so registers and stack arguments pass through untouched.
#define X(index, ordinal, name, symbol) \
    __attribute__((naked)) void symbol() { __asm__ volatile("jmpq *g_dwmapiTargets+" #index "*8(%rip)"); }
#include "dwmapi_exports.inc"
#undef X

BOOL WINAPI DllMain(HINSTANCE module, DWORD reason, LPVOID)
{
    if (reason == DLL_PROCESS_DETACH && g_log != INVALID_HANDLE_VALUE)
        CloseHandle(g_log);
    if (reason != DLL_PROCESS_ATTACH)
        return TRUE;
    g_self = module;
    DisableThreadLibraryCalls(module);
    const std::wstring overlayDirectory = OwnDirectory() + L"\\TekkenOverlay\\";
    if (GetFileAttributesW((overlayDirectory + L"fps-diag").c_str()) != INVALID_FILE_ATTRIBUTES
        || IsUpdateStaged(OwnDirectory()))
        g_log = CreateFileW((overlayDirectory + L"dwmapi-proxy.log").c_str(), GENERIC_WRITE, FILE_SHARE_READ, nullptr,
                            CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);

    // Resolved here because a stub can be called as soon as this returns.
    wchar_t system[MAX_PATH] = {};
    GetSystemDirectoryW(system, MAX_PATH);
    const std::wstring realPath = std::wstring(system) + L"\\dwmapi.dll";
    const HMODULE real = LoadLibraryW(realPath.c_str());
    Log("proxy loaded; real %ls -> %p%s", realPath.c_str(), static_cast<void*>(real), real == module ? " (SAME AS PROXY)" : "");
    int missing = 0;
#define X(index, ordinal, name, symbol)                                                                              \
    {                                                                                                                \
        const char* lookup = name ? name : reinterpret_cast<const char*>(static_cast<ULONG_PTR>(ordinal));            \
        void* target = real && real != module ? reinterpret_cast<void*>(GetProcAddress(real, lookup)) : nullptr;     \
        g_dwmapiTargets[index] = target ? target : reinterpret_cast<void*>(&DwmapiNotImplemented);                  \
        missing += !target;                                                                                           \
    }
#include "dwmapi_exports.inc"
#undef X
    Log("%d of %d exports forwarded, %d not in the system dwmapi.dll", ExportCount - missing, ExportCount, missing);

    // A thread, because LoadLibrary inside DllMain runs under the loader lock.
    CloseHandle(CreateThread(nullptr, 0, LoadOverlay, nullptr, 0, nullptr));
    return TRUE;
}

} // extern "C"
