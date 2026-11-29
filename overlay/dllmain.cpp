// DllMain (0x180032800) and the init thread (0x180032730).

#include <windows.h>

#include <memory>
#include <string>

#include "core/Log.h"
#include "core/Paths.h"
#include "Overlay.h"

// A reference, so no static destructor tears the overlay down at process exit.
static std::shared_ptr<overlay::Overlay>& g_overlay = *new std::shared_ptr<overlay::Overlay>;

static DWORD WINAPI InitThread(LPVOID module)
{
    // One overlay per game process, even if both the proxy DLL and the injector load one.
    const std::wstring name = L"Local\\Tekken8Overlay." + std::to_wstring(GetCurrentProcessId());
    if (CreateMutexW(nullptr, FALSE, name.c_str()) && GetLastError() == ERROR_ALREADY_EXISTS)
        FreeLibraryAndExitThread(static_cast<HMODULE>(module), 0);
    try {
        g_overlay = std::make_shared<overlay::Overlay>(static_cast<HMODULE>(module));
    } catch (const std::exception& e) {
        LOG_F(ERROR, "Overlay initialization failed: %s", e.what());
    }
    return 0;
}

// Exported by name like the original (its only export); this also stops mingw auto-exporting everything.
extern "C" __declspec(dllexport) BOOL WINAPI DllMain(HINSTANCE module, DWORD reason, LPVOID reserved)
{
    DisableThreadLibraryCalls(module);
    if (reason == DLL_PROCESS_ATTACH) {
        overlay::Paths::Initialize(module);
        CloseHandle(CreateThread(nullptr, 0, InitThread, module, 0, nullptr));
    } else if (reason == DLL_PROCESS_DETACH && !reserved) {
        // Only on FreeLibrary: at process exit other threads are gone and teardown could hang the game.
        g_overlay.reset();
    }
    return TRUE;
}
