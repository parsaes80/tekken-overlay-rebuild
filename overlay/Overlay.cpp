#include "Overlay.h"

#include <imgui.h>
#include <imgui_impl_dx12.h>
#include <imgui_impl_win32.h>

#include <chrono>
#include <thread>

#include "core/Diagnostics.h"
#include "core/Log.h"
#include "core/Memory.h"
#include "core/Paths.h"
#include "game/Unreal.h"
#include "menu/Pages.h"

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND, UINT, WPARAM, LPARAM);

namespace overlay {

static DWORD WINAPI UnloadSelf(LPVOID module)
{
    FreeLibraryAndExitThread(static_cast<HMODULE>(module), 0);
}

// 0x180038170 (init thread)
Overlay::Overlay(HMODULE module)
{
    const std::string logPath = Paths::Narrow(Paths::OverlayDirectory() + L"\\tekken-overlay.log");
    loguru::add_file(logPath.c_str(), loguru::Append, loguru::Verbosity_MAX);

    m_addresses = ResolveGameAddresses();
    // Loaded at process start (proxy DLL), the game may still be unpacking: retry for up to 30 s.
    for (int retry = 0; retry < 30 && !m_addresses.CoreResolved(); ++retry) {
        std::this_thread::sleep_for(std::chrono::seconds(1));
        m_addresses = ResolveGameAddresses();
    }
    if (!m_addresses.CoreResolved()) {
        // The original's caption pointer lands on a NUL byte, so the caption is empty.
        MessageBoxA(nullptr, "Game changed, now the Overlay has to be updated.", "", 0);
        loguru::shutdown();
        CloseHandle(CreateThread(nullptr, 0, UnloadSelf, module, 0, nullptr));
        return;
    }

    auto& sdk = unreal::Globals();
    sdk.GEngine = reinterpret_cast<void**>(m_addresses.GEngine.Value);
    sdk.GObjects = reinterpret_cast<void*>(m_addresses.GObjects.Value);
    sdk.AppendString = reinterpret_cast<void*>(m_addresses.AppendString.Value);

    // 0x18003a070: wait until the engine and the FPS variable exist.
    auto fpsVariable = reinterpret_cast<float**>(m_addresses.FPSVariable.Value);
    while (!IsReadable(unreal::GetEngine(), 0x1010) || !IsReadable(*fpsVariable, sizeof(float)))
        std::this_thread::sleep_for(std::chrono::milliseconds(100));

    if (Diagnostics::IsEnabled())
        LOG_F(INFO, "[fps-diag] diagnostics on; t.MaxFPS storage %p, GEngine %p", *fpsVariable, unreal::GetEngine());
    m_gameThread = std::make_shared<GameThread>(reinterpret_cast<void*>(m_addresses.GameModeTick.Value));
    m_gameplay = std::make_shared<Gameplay>(reinterpret_cast<void*>(m_addresses.TekkenTick.Value),
                                            reinterpret_cast<void*>(m_addresses.FightStart.Value),
                                            reinterpret_cast<void*>(m_addresses.Players.Value));

    Diagnostics::LogHookBytes("Tekken8Tick (hooked)", reinterpret_cast<void*>(m_addresses.TekkenTick.Value));

    // 0x18003a3c0: start drawing once past the "Boot" level or when the stage-select movie player exists.
    m_waitConnection = m_gameThread->PostTick.Connect([this] {
        void* world = unreal::GetWorld();
        if (!world)
            return;
        if (unreal::GetName(world) == "Boot"
            && unreal::GetAllObjectsOfClass(unreal::FindClass("BP_StageSelect_MoviePlayer_C", false)).empty())
            return;
        m_gameThread->PostTick.Disconnect(m_waitConnection);

        m_d3d12 = std::make_shared<D3D12Hook>();
        m_d3d12->Uninitialized.Connect([this] { OnD3D12Uninitialized(); });
        m_d3d12->Install([this](D3D12Hook& d) { OnD3D12Initialized(d); });
    });
}

// 0x18003aad0
Overlay::~Overlay()
{
    if (m_d3d12)
        m_d3d12->Remove();
    m_windowHook.reset();
    m_mods.clear();
    m_gameplay.reset();
    m_gameThread.reset();
}

// 0x18003bac0 (render thread, first usable Present)
void Overlay::OnD3D12Initialized(D3D12Hook& d3d12)
{
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    io.IniFilename = nullptr; // the original leaves imgui.ini in the game's working directory
    // As the original (0x18003bb09): drawing ImGui's own cursor made the mouse freeze when frames stalled.
    io.MouseDrawCursor = false;
    ShowCursor(FALSE);
    io.Fonts->AddFontDefault();

    ImGui_ImplWin32_Init(d3d12.Window());
    ImGui_ImplDX12_Init(d3d12.Device(), d3d12.BufferCount(), d3d12.Format(), d3d12.SrvHeap(),
                        d3d12.SrvHeap()->GetCPUDescriptorHandleForHeapStart(),
                        d3d12.SrvHeap()->GetGPUDescriptorHandleForHeapStart());
    m_imguiReady = true;

    // CreateMods runs on the game thread (one-shot PostTick subscription).
    m_gameThread->Run([this] { CreateMods(); });
}

// 0x18003bd80
void Overlay::CreateMods()
{
    m_menu = std::make_shared<Menu>();
    m_settings = std::make_shared<SettingsFile>(Paths::Settings());

    m_menuFont = std::make_shared<MenuFont>();
    auto graphics = std::make_shared<GraphicsSettings>(*m_gameThread, *m_gameplay);
    auto fps = std::make_shared<FpsUnlocker>(*m_gameplay, reinterpret_cast<float**>(m_addresses.FPSVariable.Value));
    auto performance = std::make_shared<PerformanceTweaks>(*m_gameThread, *m_gameplay,
                                                           reinterpret_cast<void*>(m_addresses.StaticLoadObject.Value));
    auto flags = std::make_shared<ShowFlags>(
        *m_gameThread, reinterpret_cast<void*>(m_addresses.ApplyViewMode.Value),
        m_addresses.ViewModeIndexOffset.Resolved ? m_addresses.ViewModeIndexOffset.Value : 0,
        m_addresses.EngineShowFlagsOffset.Resolved ? m_addresses.EngineShowFlagsOffset.Value : 0);
    auto fov = std::make_shared<FovChanger>(*m_gameThread,
                                            reinterpret_cast<void*>(m_addresses.CalculateProjectionMatrixGivenView.Value));
    auto networkLag = std::make_shared<NetworkLag>(reinterpret_cast<void*>(m_addresses.InputLagGetter.Value));
    auto console = std::make_shared<Console>(*m_gameThread);
    auto interpolation = std::make_shared<Interpolation>(
        *m_gameThread, *m_gameplay, reinterpret_cast<void*>(m_addresses.DoUpdateCamera.Value),
        reinterpret_cast<void*>(m_addresses.SetActorLocationAndRotation.Value),
        reinterpret_cast<void*>(m_addresses.PerformAnimationProcessing.Value));
    m_watermark = std::make_shared<Watermark>(*graphics);

    m_mods = { m_menuFont, fps, performance, flags, fov, networkLag, console, interpolation, graphics, m_watermark };
    for (auto& mod : m_mods)
        mod->Load(m_settings->Section(mod->SettingsKey()));

    // The original has exactly two pages (CreateMods lambda_5 / lambda_6).
    Pages pages { fps.get(), interpolation.get(), fov.get(), m_menuFont.get(), graphics.get(),
                        performance.get(), flags.get(), networkLag.get(), console.get() };
    m_menu->AddSection("Display Settings", [pages] { DrawDisplaySettingsPage(pages); });
    m_menu->AddSection("Misc", [pages] { DrawMiscPage(pages); });
    m_menu->Save.Connect([this] { SaveAllSettings(); });

    m_windowHook = std::make_shared<WindowHook>(
        m_d3d12->Window(), [this] { return m_menu->IsVisible(); });
    m_windowHook->Message.Connect([this](HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
        if (GetAsyncKeyState(VK_F1) & 1) // 0x18003e730: menu toggle
            m_menu->Toggle();
        ImGui_ImplWin32_WndProcHandler(hwnd, msg, wParam, lParam);
    });
    m_windowHook->Install();

    m_d3d12->Render.Connect([this] { RenderFrame(); });
    m_d3d12->BeforePresent.Connect([fps] { fps->PaceFrame(); }); // rebuild-only frame limiter
    LOG_F(INFO, "Overlay initialized. Press F1 to open the menu.");
}

// 0x18003e7e0
void Overlay::RenderFrame()
{
    if (!m_imguiReady || !m_menu)
        return;
    m_menuFont->ApplyPendingChange();
    // With the menu closed ImGui must not answer WM_SETCURSOR, or it fights the game's hidden cursor.
    ImGuiIO& io = ImGui::GetIO();
    if (m_menu->IsVisible())
        io.ConfigFlags &= ~ImGuiConfigFlags_NoMouseCursorChange;
    else
        io.ConfigFlags |= ImGuiConfigFlags_NoMouseCursorChange;

    ImGui_ImplDX12_NewFrame();
    ImGui_ImplWin32_NewFrame();
    ImGui::NewFrame();
    //m_watermark->DrawWatermark(); // drawn whether or not the menu is open
    m_menu->Draw();
    ImGui::Render();
    m_d3d12->SubmitImGuiDrawData();
}

// 0x18003b770 (render thread, during teardown)
void Overlay::OnD3D12Uninitialized()
{
    if (m_windowHook)
        m_windowHook->Restore();
    if (m_imguiReady) {
        ImGui_ImplDX12_Shutdown();
        ImGui_ImplWin32_Shutdown();
        ImGui::DestroyContext();
        m_imguiReady = false;
    }
}

// 0x18003e080
void Overlay::SaveAllSettings()
{
    for (auto& mod : m_mods)
        mod->Save(m_settings->Section(mod->SettingsKey()));
    m_settings->Save();
    LOG_F(INFO, "Settings saved.");
}

} // namespace overlay
