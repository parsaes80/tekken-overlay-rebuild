// Checks the XINPUT1_3.dll proxy: it loads TekkenOverlay\Tekken8Overlay.dll and forwards XInput by ordinal.
//   xinput_proxy_test.exe <XINPUT1_3.dll proxy> <marker DLL>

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

} // namespace

int main(int argc, char** argv)
{
    if (argc < 3) {
        std::puts("usage: xinput_proxy_test <proxy dll> <marker dll>");
        return 2;
    }
    wchar_t temp[MAX_PATH];
    GetTempPathW(MAX_PATH, temp);
    const std::wstring game = std::wstring(temp) + L"xinput_proxy_test." + std::to_wstring(GetCurrentProcessId());
    const std::wstring overlay = game + L"\\TekkenOverlay";
    CreateDirectoryW(game.c_str(), nullptr);
    CreateDirectoryW(overlay.c_str(), nullptr);
    const std::wstring proxyPath = game + L"\\XINPUT1_3.dll";
    Check(CopyFileW(Widen(argv[1]).c_str(), proxyPath.c_str(), FALSE)
              && CopyFileW(Widen(argv[2]).c_str(), (overlay + L"\\Tekken8Overlay.dll").c_str(), FALSE),
          "set up a fake game folder");

    HMODULE proxy = LoadLibraryW(proxyPath.c_str());
    Check(proxy != nullptr, "proxy loads");
    if (!proxy)
        return 1;

    bool loaded = false;
    for (int i = 0; i < 100 && !loaded; ++i, Sleep(20))
        loaded = GetFileAttributesW((overlay + L"\\loaded.txt").c_str()) != INVALID_FILE_ATTRIBUTES;
    Check(loaded, "proxy loads TekkenOverlay\\Tekken8Overlay.dll");

    wchar_t system[MAX_PATH];
    GetSystemDirectoryW(system, MAX_PATH);
    HMODULE real = LoadLibraryW((std::wstring(system) + L"\\xinput1_3.dll").c_str());
    Check(real != nullptr && real != proxy, "system xinput1_3.dll is a separate module");

    using GetState = DWORD(WINAPI*)(DWORD, void*);
    using GetCapabilities = DWORD(WINAPI*)(DWORD, DWORD, void*);
    using SetState = DWORD(WINAPI*)(DWORD, void*);
    BYTE proxyBuffer[64] {}, realBuffer[64] {};
    for (DWORD user = 0; user < 4; ++user) {
        const DWORD viaProxy = reinterpret_cast<GetState>(GetProcAddress(proxy, Ordinal(2)))(user, proxyBuffer);
        const DWORD direct = reinterpret_cast<GetState>(GetProcAddress(real, Ordinal(2)))(user, realBuffer);
        Check(viaProxy == direct, "ordinal 2 (XInputGetState) matches the system DLL");
    }
    WORD vibration[2] {};
    Check(reinterpret_cast<SetState>(GetProcAddress(proxy, Ordinal(3)))(0, vibration)
              == reinterpret_cast<SetState>(GetProcAddress(real, Ordinal(3)))(0, vibration),
          "ordinal 3 (XInputSetState) matches the system DLL");
    Check(reinterpret_cast<GetCapabilities>(GetProcAddress(proxy, Ordinal(4)))(0, 0, proxyBuffer)
              == reinterpret_cast<GetCapabilities>(GetProcAddress(real, Ordinal(4)))(0, 0, realBuffer),
          "ordinal 4 (XInputGetCapabilities) matches the system DLL");
    Check(GetProcAddress(proxy, "XInputGetState") == GetProcAddress(proxy, Ordinal(2)), "name and ordinal agree");
    Check(GetProcAddress(proxy, Ordinal(100)) != nullptr, "hidden ordinal 100 (XInputGetStateEx) is exported");

    FreeLibrary(real);
    if (HMODULE marker = GetModuleHandleW((overlay + L"\\Tekken8Overlay.dll").c_str()))
        FreeLibrary(marker);
    FreeLibrary(proxy);
    for (const wchar_t* file : { L"\\TekkenOverlay\\loaded.txt", L"\\TekkenOverlay\\Tekken8Overlay.dll", L"\\XINPUT1_3.dll" })
        DeleteFileW((game + file).c_str());
    Check(RemoveDirectoryW(overlay.c_str()) && RemoveDirectoryW(game.c_str()), "temporary game folder removed");

    std::puts(g_failures ? "SOME TESTS FAILED" : "ALL TESTS PASSED");
    return g_failures ? 1 : 0;
}
