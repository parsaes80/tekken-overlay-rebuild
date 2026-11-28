// DllMain (0x180032800) and the init thread (0x180032730).

#include <windows.h>

#include <memory>
#include <string>

#include "Common/Log.h"
#include "Common/Paths.h"
#include "Tekken8Overlay.h"

namespace {

std::shared_ptr<Tekken8Overlay::Tekken8Overlay> g_overlay;

DWORD WINAPI InitThread(LPVOID module)
{
    // One overlay per game process, even if both the proxy DLL and the injector load one.
    const std::wstring name = L"Local\\Tekken8Overlay." + std::to_wstring(GetCurrentProcessId());
    if (CreateMutexW(nullptr, FALSE, name.c_str()) && GetLastError() == ERROR_ALREADY_EXISTS)
        FreeLibraryAndExitThread(static_cast<HMODULE>(module), 0);
    try {
        g_overlay = std::make_shared<Tekken8Overlay::Tekken8Overlay>(static_cast<HMODULE>(module));
    } catch (const std::exception& e) {
        LOG_F(ERROR, "Overlay initialization failed: %s", e.what());
    }
    return 0;
}

} // namespace

// Exported by name like the original (its only export); this also stops mingw auto-exporting everything.
extern "C" __declspec(dllexport) BOOL WINAPI DllMain(HINSTANCE module, DWORD reason, LPVOID reserved)
{
    DisableThreadLibraryCalls(module);
    if (reason == DLL_PROCESS_ATTACH) {
        TekkenOverlayCommon::Paths::Initialize(module);
        CloseHandle(CreateThread(nullptr, 0, InitThread, module, 0, nullptr));
    } else if (reason == DLL_PROCESS_DETACH && !reserved) {
        // Only on FreeLibrary (injector eject). At process exit (reserved != null) other threads are already
        // gone; unhooking and releasing D3D12 then could wait on them forever and keep the game alive.
        g_overlay.reset();
    }
    return TRUE;
}
