// Checks the dwmapi.dll proxy: it loads TekkenOverlay\Tekken8Overlay.dll and forwards dwmapi calls.
//   dwmapi_proxy_test.exe <dwmapi.dll proxy> <marker DLL>

#include <windows.h>

#include <cstdio>
#include <string>

namespace {

int g_failures = 0;

void Check(bool ok, const char* what)
{
    std::printf("%s %s\n", ok ? "PASS" : "FAIL", what);
    g_failures += !ok;
}

std::wstring Widen(const char* text)
{
    wchar_t buffer[MAX_PATH];
    MultiByteToWideChar(CP_UTF8, 0, text, -1, buffer, MAX_PATH);
    return buffer;
}

const char* Ordinal(WORD ordinal) { return reinterpret_cast<const char*>(static_cast<ULONG_PTR>(ordinal)); }

struct TimingInfo { // DWM_TIMING_INFO is 0x120 bytes; only cbSize is read here
    UINT32 cbSize;
    BYTE rest[0x120 - sizeof(UINT32)];
};

} // namespace

int main(int argc, char** argv)
{
    if (argc < 3) {
        std::puts("usage: dwmapi_proxy_test <proxy dll> <marker dll>");
        return 2;
    }
    wchar_t temp[MAX_PATH];
    GetTempPathW(MAX_PATH, temp);
    const std::wstring game = std::wstring(temp) + L"dwmapi_proxy_test." + std::to_wstring(GetCurrentProcessId());
    const std::wstring overlay = game + L"\\TekkenOverlay";
    CreateDirectoryW(game.c_str(), nullptr);
    CreateDirectoryW(overlay.c_str(), nullptr);
    const std::wstring proxyPath = game + L"\\dwmapi.dll";
    Check(CopyFileW(Widen(argv[1]).c_str(), proxyPath.c_str(), FALSE)
              && CopyFileW(Widen(argv[2]).c_str(), (overlay + L"\\Tekken8Overlay.dll").c_str(), FALSE),
          "set up a fake game folder");

    HMODULE proxy = LoadLibraryW(proxyPath.c_str()); // first, as the game's import is
    Check(proxy != nullptr, "proxy loads");
    if (!proxy)
        return 1;
    bool loaded = false;
    for (int i = 0; i < 100 && !loaded; ++i, Sleep(20))
        loaded = GetFileAttributesW((overlay + L"\\loaded.txt").c_str()) != INVALID_FILE_ATTRIBUTES;
    Check(loaded, "proxy loads TekkenOverlay\\Tekken8Overlay.dll");

    wchar_t system[MAX_PATH];
    GetSystemDirectoryW(system, MAX_PATH);
    HMODULE real = LoadLibraryW((std::wstring(system) + L"\\dwmapi.dll").c_str());
    Check(real != nullptr && real != proxy, "system dwmapi.dll is a separate module");

    // The four functions Tekken 8 imports, called through the proxy and directly.
    using IsComposition = HRESULT(WINAPI*)(BOOL*);
    using Flush = HRESULT(WINAPI*)();
    using Timing = HRESULT(WINAPI*)(HWND, TimingInfo*);
    using SetAttribute = HRESULT(WINAPI*)(HWND, DWORD, const void*, DWORD);
    BOOL viaProxy = 2, direct = 3;
    const HRESULT a = reinterpret_cast<IsComposition>(GetProcAddress(proxy, "DwmIsCompositionEnabled"))(&viaProxy);
    const HRESULT b = reinterpret_cast<IsComposition>(GetProcAddress(real, "DwmIsCompositionEnabled"))(&direct);
    Check(a == b && viaProxy == direct, "DwmIsCompositionEnabled matches the system DLL (result and value)");
    Check(reinterpret_cast<Flush>(GetProcAddress(proxy, "DwmFlush"))()
              == reinterpret_cast<Flush>(GetProcAddress(real, "DwmFlush"))(),
          "DwmFlush matches the system DLL");
    TimingInfo t1 { sizeof(TimingInfo), {} }, t2 { sizeof(TimingInfo), {} };
    Check(reinterpret_cast<Timing>(GetProcAddress(proxy, "DwmGetCompositionTimingInfo"))(nullptr, &t1)
              == reinterpret_cast<Timing>(GetProcAddress(real, "DwmGetCompositionTimingInfo"))(nullptr, &t2),
          "DwmGetCompositionTimingInfo matches the system DLL");
    BOOL dark = TRUE;
    Check(reinterpret_cast<SetAttribute>(GetProcAddress(proxy, "DwmSetWindowAttribute"))(nullptr, 20, &dark, sizeof dark)
              == reinterpret_cast<SetAttribute>(GetProcAddress(real, "DwmSetWindowAttribute"))(nullptr, 20, &dark, sizeof dark),
          "DwmSetWindowAttribute matches the system DLL");

    Check(GetProcAddress(proxy, "DwmFlush") == GetProcAddress(proxy, Ordinal(165)), "name and ordinal agree (DwmFlush @165)");
    Check(GetProcAddress(proxy, Ordinal(103)) != nullptr, "ordinal-only export 103 exists");
    int missing = 0;
    const char* names[] = { "DwmDefWindowProc", "DwmEnableBlurBehindWindow", "DwmExtendFrameIntoClientArea",
                            "DwmGetColorizationColor", "DwmGetWindowAttribute", "DwmRegisterThumbnail",
                            "DwmUnregisterThumbnail", "DwmUpdateThumbnailProperties", "DwmInvalidateIconicBitmaps",
                            "DwmSetIconicThumbnail", "DwmQueryThumbnailSourceSize", "DwmEnableMMCSS" };
    for (const char* name : names)
        missing += GetProcAddress(real, name) && !GetProcAddress(proxy, name);
    Check(missing == 0, "every common dwmapi function the system DLL has is exported by the proxy");

    FreeLibrary(real);
    if (HMODULE marker = GetModuleHandleW((overlay + L"\\Tekken8Overlay.dll").c_str()))
        FreeLibrary(marker);
    FreeLibrary(proxy);
    for (const wchar_t* file : { L"\\TekkenOverlay\\loaded.txt", L"\\TekkenOverlay\\Tekken8Overlay.dll", L"\\dwmapi.dll" })
        DeleteFileW((game + file).c_str());
    Check(RemoveDirectoryW(overlay.c_str()) && RemoveDirectoryW(game.c_str()), "temporary game folder removed");

    std::puts(g_failures ? "SOME TESTS FAILED" : "ALL TESTS PASSED");
    return g_failures ? 1 : 0;
}
