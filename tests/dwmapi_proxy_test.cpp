// Checks the dwmapi.dll proxy: it loads TekkenOverlay\Tekken8Overlay.dll, forwards dwmapi calls and installs
// staged updates (proxy/update.cpp), undoing one whose overlay does not load.
//   dwmapi_proxy_test.exe <dwmapi.dll proxy> <marker DLL>

#include <windows.h>

#include <cstdio>
#include <functional>
#include <string>

static int g_failures = 0;

static void Check(bool ok, const char* what)
{
    std::printf("%s %s\n", ok ? "PASS" : "FAIL", what);
    g_failures += !ok;
}

static std::wstring Widen(const char* text)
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

static bool Exists(const std::wstring& path)
{
    return GetFileAttributesW(path.c_str()) != INVALID_FILE_ATTRIBUTES;
}

static void WriteBytes(const std::wstring& path, const std::string& data)
{
    for (size_t slash = path.find(L'\\', 3); slash != std::wstring::npos; slash = path.find(L'\\', slash + 1))
        CreateDirectoryW(path.substr(0, slash).c_str(), nullptr);
    const HANDLE file = CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, 0, nullptr);
    DWORD written;
    WriteFile(file, data.data(), static_cast<DWORD>(data.size()), &written, nullptr);
    CloseHandle(file);
}

static std::string ReadBytes(const std::wstring& path)
{
    std::string data;
    const HANDLE file = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, 0, nullptr);
    if (file == INVALID_HANDLE_VALUE)
        return data;
    char buffer[4096];
    DWORD read;
    while (ReadFile(file, buffer, sizeof buffer, &read, nullptr) && read)
        data.append(buffer, read);
    CloseHandle(file);
    return data;
}

static void RemoveTree(const std::wstring& path)
{
    WIN32_FIND_DATAW entry;
    const HANDLE find = FindFirstFileW((path + L"\\*").c_str(), &entry);
    if (find != INVALID_HANDLE_VALUE) {
        do {
            const std::wstring name = entry.cFileName;
            if (name == L"." || name == L"..")
                continue;
            if (entry.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
                RemoveTree(path + L"\\" + name);
            else
                DeleteFileW((path + L"\\" + name).c_str());
        } while (FindNextFileW(find, &entry));
        FindClose(find);
    }
    RemoveDirectoryW(path.c_str());
}

// A fake game folder with the proxy and the marker as the installed overlay; stage() adds the update.
static void RunUpdateScenario(const char* name, const std::string& proxy, const std::string& marker,
                              const std::function<void(const std::wstring&)>& stage,
                              const std::function<void(const std::wstring&)>& check)
{
    wchar_t temp[MAX_PATH];
    GetTempPathW(MAX_PATH, temp);
    const std::wstring game = std::wstring(temp) + L"dwmapi_update_test." + std::to_wstring(GetCurrentProcessId());
    RemoveTree(game);
    WriteBytes(game + L"\\dwmapi.dll", proxy);
    WriteBytes(game + L"\\TekkenOverlay\\Tekken8Overlay.dll", marker);
    stage(game);
    std::printf("-- %s\n", name);
    const HMODULE module = LoadLibraryW((game + L"\\dwmapi.dll").c_str());
    bool loaded = false;
    for (int i = 0; i < 150 && !loaded; ++i, Sleep(20))
        loaded = Exists(game + L"\\TekkenOverlay\\loaded.txt");
    Sleep(100); // the proxy's loader thread returns after the overlay's DllMain
    Check(module && loaded, "the overlay is loaded");
    check(game);
    if (HMODULE overlay = GetModuleHandleW((game + L"\\TekkenOverlay\\Tekken8Overlay.dll").c_str()))
        FreeLibrary(overlay);
    if (module)
        FreeLibrary(module);
    RemoveTree(game);
    Check(!Exists(game), "temporary game folder removed");
}

static void TestUpdates(const std::string& proxy, const std::string& marker)
{
    const std::wstring files = L"\\TekkenOverlay\\update\\files";
    RunUpdateScenario("install", proxy, marker, [&](const std::wstring& game) {
        WriteBytes(game + files + L"\\dwmapi.dll", marker); // tells the files apart by size
        WriteBytes(game + files + L"\\TekkenOverlay\\Tekken8Overlay.dll", marker);
        WriteBytes(game + files + L"\\TekkenOverlay\\extra\\new.txt", "new");
        WriteBytes(game + L"\\TekkenOverlay\\update\\ready", "9.9\n");
        WriteBytes(game + L"\\TekkenOverlay\\update-previous\\stale.txt", "from the update before");
    }, [&](const std::wstring& game) {
        const std::wstring previous = game + L"\\TekkenOverlay\\update-previous";
        Check(ReadBytes(game + L"\\dwmapi.dll") == marker && ReadBytes(previous + L"\\dwmapi.dll") == proxy,
              "the running proxy is renamed away and replaced");
        Check(ReadBytes(game + L"\\TekkenOverlay\\extra\\new.txt") == "new", "new files and folders are installed");
        Check(ReadBytes(previous + L"\\TekkenOverlay\\Tekken8Overlay.dll") == marker && !Exists(previous + L"\\stale.txt"),
              "replaced files are kept in update-previous, which only holds this update");
        Check(!Exists(game + L"\\TekkenOverlay\\update") && !Exists(game + L"\\TekkenOverlay\\update-failed.txt"),
              "the staging folder is removed");
        Check(ReadBytes(game + L"\\TekkenOverlay\\dwmapi-proxy.log").find("installing 9.9") != std::string::npos,
              "the install is logged");
    });
    RunUpdateScenario("overlay does not load", proxy, marker, [&](const std::wstring& game) {
        WriteBytes(game + files + L"\\dwmapi.dll", marker);
        WriteBytes(game + files + L"\\TekkenOverlay\\Tekken8Overlay.dll", "not a DLL");
        WriteBytes(game + L"\\TekkenOverlay\\update\\ready", "9.9\n");
    }, [&](const std::wstring& game) {
        Check(ReadBytes(game + L"\\TekkenOverlay\\Tekken8Overlay.dll") == marker && ReadBytes(game + L"\\dwmapi.dll") == proxy,
              "the previous overlay and proxy are restored");
        Check(ReadBytes(game + L"\\TekkenOverlay\\update-failed.txt") == "9.9", "the failed version is noted for the overlay");
        Check(!Exists(game + L"\\TekkenOverlay\\update") && !Exists(game + L"\\TekkenOverlay\\update-previous"),
              "nothing is left to retry");
    });
    RunUpdateScenario("interrupted install", proxy, marker, [&](const std::wstring& game) {
        // The overlay was moved to update-previous before the game stopped; its replacement was not moved in.
        MoveFileW((game + L"\\TekkenOverlay\\Tekken8Overlay.dll").c_str(), (game + L"\\backup.dll").c_str());
        WriteBytes(game + L"\\TekkenOverlay\\update-previous\\TekkenOverlay\\Tekken8Overlay.dll", ReadBytes(game + L"\\backup.dll"));
        DeleteFileW((game + L"\\backup.dll").c_str());
        WriteBytes(game + files + L"\\TekkenOverlay\\Tekken8Overlay.dll", marker);
        WriteBytes(game + files + L"\\TekkenOverlay\\b.txt", "b");
        WriteBytes(game + L"\\TekkenOverlay\\update\\applying", "9.9\n");
    }, [&](const std::wstring& game) {
        Check(ReadBytes(game + L"\\TekkenOverlay\\b.txt") == "b" && !Exists(game + L"\\TekkenOverlay\\update"),
              "the install is finished");
        Check(Exists(game + L"\\TekkenOverlay\\update-previous\\TekkenOverlay\\Tekken8Overlay.dll"),
              "the earlier backup is kept");
    });
    RunUpdateScenario("incomplete download", proxy, marker, [&](const std::wstring& game) {
        WriteBytes(game + files + L"\\TekkenOverlay\\b.txt", "b"); // no "ready"
    }, [&](const std::wstring& game) {
        Check(!Exists(game + L"\\TekkenOverlay\\b.txt") && Exists(game + files + L"\\TekkenOverlay\\b.txt"),
              "files are only installed once the download is complete");
    });
}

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

    TestUpdates(ReadBytes(Widen(argv[1])), ReadBytes(Widen(argv[2])));

    std::puts(g_failures ? "SOME TESTS FAILED" : "ALL TESTS PASSED");
    return g_failures ? 1 : 0;
}
