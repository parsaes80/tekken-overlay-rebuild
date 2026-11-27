// XINPUT1_3.dll proxy: forwards XInput to the system DLL and loads TekkenOverlay\\Tekken8Overlay.dll next to it.

#include <windows.h>

#include <string>

namespace {

constexpr DWORD ErrorDeviceNotConnected = 1167;

HMODULE g_self;
HMODULE g_real;
INIT_ONCE g_loadOnce = INIT_ONCE_STATIC_INIT;

BOOL CALLBACK LoadReal(PINIT_ONCE, PVOID, PVOID*)
{
    wchar_t system[MAX_PATH];
    if (GetSystemDirectoryW(system, MAX_PATH))
        g_real = LoadLibraryW((std::wstring(system) + L"\\xinput1_3.dll").c_str());
    return TRUE;
}

template <typename Fn>
Fn Real(const char* nameOrOrdinal)
{
    InitOnceExecuteOnce(&g_loadOnce, LoadReal, nullptr, nullptr);
    return g_real ? reinterpret_cast<Fn>(GetProcAddress(g_real, nameOrOrdinal)) : nullptr;
}

const char* Ordinal(WORD ordinal) { return reinterpret_cast<const char*>(static_cast<ULONG_PTR>(ordinal)); }

std::wstring OwnDirectory()
{
    wchar_t path[MAX_PATH];
    const DWORD length = GetModuleFileNameW(g_self, path, MAX_PATH);
    std::wstring result(path, length);
    return result.substr(0, result.find_last_of(L"\\/"));
}

DWORD WINAPI LoadOverlay(LPVOID)
{
    const std::wstring overlay = OwnDirectory() + L"\\TekkenOverlay\\Tekken8Overlay.dll";
    if (GetFileAttributesW(overlay.c_str()) == INVALID_FILE_ATTRIBUTES)
        MessageBoxW(nullptr, (L"Tekken8Overlay.dll not found:\n" + overlay).c_str(), L"Tekken Overlay", MB_ICONWARNING);
    else if (!LoadLibraryW(overlay.c_str()))
        MessageBoxW(nullptr, (L"Could not load " + overlay).c_str(), L"Tekken Overlay", MB_ICONWARNING);
    return 0;
}

} // namespace

#define FORWARD(name, ordinal, fallback, ...)                                                    \
    static auto fn = Real<decltype(&name)>(ordinal);                                             \
    return fn ? fn(__VA_ARGS__) : fallback

extern "C" {

DWORD WINAPI XInputGetState(DWORD user, void* state) { FORWARD(XInputGetState, "XInputGetState", ErrorDeviceNotConnected, user, state); }
DWORD WINAPI XInputSetState(DWORD user, void* vibration) { FORWARD(XInputSetState, "XInputSetState", ErrorDeviceNotConnected, user, vibration); }
DWORD WINAPI XInputGetCapabilities(DWORD user, DWORD flags, void* caps) { FORWARD(XInputGetCapabilities, "XInputGetCapabilities", ErrorDeviceNotConnected, user, flags, caps); }
void WINAPI XInputEnable(BOOL enable)
{
    static auto fn = Real<decltype(&XInputEnable)>("XInputEnable");
    if (fn)
        fn(enable);
}
DWORD WINAPI XInputGetDSoundAudioDeviceGuids(DWORD user, GUID* render, GUID* capture) { FORWARD(XInputGetDSoundAudioDeviceGuids, "XInputGetDSoundAudioDeviceGuids", ErrorDeviceNotConnected, user, render, capture); }
DWORD WINAPI XInputGetBatteryInformation(DWORD user, BYTE type, void* info) { FORWARD(XInputGetBatteryInformation, "XInputGetBatteryInformation", ErrorDeviceNotConnected, user, type, info); }
DWORD WINAPI XInputGetKeystroke(DWORD user, DWORD reserved, void* keystroke) { FORWARD(XInputGetKeystroke, "XInputGetKeystroke", ErrorDeviceNotConnected, user, reserved, keystroke); }
DWORD WINAPI XInputGetStateEx(DWORD user, void* state) { FORWARD(XInputGetStateEx, Ordinal(100), ErrorDeviceNotConnected, user, state); }
DWORD WINAPI XInputWaitForGuideButton(DWORD user, DWORD flags, void* overlapped) { FORWARD(XInputWaitForGuideButton, Ordinal(101), ErrorDeviceNotConnected, user, flags, overlapped); }
DWORD WINAPI XInputCancelGuideButtonWait(DWORD user) { FORWARD(XInputCancelGuideButtonWait, Ordinal(102), ErrorDeviceNotConnected, user); }
DWORD WINAPI XInputPowerOffController(DWORD user) { FORWARD(XInputPowerOffController, Ordinal(103), ErrorDeviceNotConnected, user); }

BOOL WINAPI DllMain(HINSTANCE module, DWORD reason, LPVOID)
{
    if (reason == DLL_PROCESS_ATTACH) {
        g_self = module;
        DisableThreadLibraryCalls(module);
        // A thread, because LoadLibrary inside DllMain runs under the loader lock.
        CloseHandle(CreateThread(nullptr, 0, LoadOverlay, nullptr, 0, nullptr));
    }
    return TRUE;
}

} // extern "C"
