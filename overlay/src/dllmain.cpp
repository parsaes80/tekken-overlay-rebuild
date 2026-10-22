// DllMain (0x180032800) and the init thread (0x180032730).

#include <windows.h>

#include <memory>

#include "Common/Log.h"
#include "Common/Paths.h"
#include "Tekken8Overlay.h"

namespace {

std::shared_ptr<Tekken8Overlay::Tekken8Overlay> g_overlay;

DWORD WINAPI InitThread(LPVOID module)
{
    try {
        g_overlay = std::make_shared<Tekken8Overlay::Tekken8Overlay>(static_cast<HMODULE>(module));
    } catch (const std::exception& e) {
        LOG_F(ERROR, "Overlay initialization failed: %s", e.what());
    }
    return 0;
}

} // namespace

// Exported by name like the original (its only export); this also stops mingw auto-exporting everything.
extern "C" __declspec(dllexport) BOOL WINAPI DllMain(HINSTANCE module, DWORD reason, LPVOID)
{
    DisableThreadLibraryCalls(module);
    if (reason == DLL_PROCESS_ATTACH) {
        TekkenOverlayCommon::Paths::Initialize(module);
        CloseHandle(CreateThread(nullptr, 0, InitThread, module, 0, nullptr));
    } else if (reason == DLL_PROCESS_DETACH) {
        g_overlay.reset();
    }
    return TRUE;
}
