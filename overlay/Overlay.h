#pragma once
// Creates everything, connects it together, and tears it down.

#include <windows.h>

#include <memory>
#include <vector>

#include "core/SettingsFile.h"
#include "game/GameAddresses.h"
#include "game/Gameplay.h"
#include "game/GameThread.h"
#include "game/NetDiagnostics.h"
#include "game/RenderWatch.h"
#include "mods/GlassFix.h"
#include "menu/Menu.h"
#include "mods/MenuFont.h"
#include "mods/Mod.h"
#include "mods/Updater.h"
#include "mods/Watermark.h"
#include "render/D3D12Hook.h"
#include "render/FsrUpscaler.h"
#include "render/GpuProfiler.h"
#include "render/WindowHook.h"

namespace overlay {

class Overlay {
public:
    explicit Overlay(HMODULE module);
    ~Overlay();

private:
    void OnD3D12Initialized(D3D12Hook& d3d12);
    void CreateMods();
    void OnD3D12Uninitialized();
    void RenderFrame();
    void SaveAllSettings();
    void OnWindowDestroyed(HWND window);
    void DrawDiagnostics();

    GameAddresses m_addresses;
    std::shared_ptr<SettingsFile> m_settings;
    std::shared_ptr<GameThread> m_gameThread;
    std::shared_ptr<Gameplay> m_gameplay;
    std::shared_ptr<FsrUpscaler> m_fsrUpscaler;
    std::shared_ptr<NetDiagnostics> m_netDiagnostics; // not created; see Overlay.cpp
    std::shared_ptr<RenderWatch> m_renderWatch;       // only with render-diag
    std::shared_ptr<GlassFix> m_glassFix;
    std::shared_ptr<GpuProfiler> m_gpuProfiler;
    std::shared_ptr<D3D12Hook> m_d3d12;
    std::shared_ptr<WindowHook> m_windowHook;
    std::shared_ptr<Menu> m_menu;
    std::vector<std::shared_ptr<Mod>> m_mods;
    std::shared_ptr<MenuFont> m_menuFont;
    std::shared_ptr<Watermark> m_watermark;
    std::shared_ptr<Updater> m_updater;
    int m_waitConnection = 0;
    bool m_imguiReady = false;
};

} // namespace overlay
