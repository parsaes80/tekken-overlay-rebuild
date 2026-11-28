#include "Tekken8Overlay.h"

#include <imgui.h>
#include <imgui_impl_dx12.h>
#include <imgui_impl_win32.h>

#include <chrono>
#include <thread>

#include "Common/Diagnostics.h"
#include "Common/Log.h"
#include "Common/Paths.h"
#include "DataAccess/Memory.h"
#include "DataAccess/UnrealEngine.h"
#include "View/Pages.h"

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND, UINT, WPARAM, LPARAM);

namespace Tekken8Overlay {

using namespace TekkenOverlayCommon;
using TekkenOverlayCommon::DataAccess::D3D12RenderingEventDispatcher;

namespace {

DWORD WINAPI UnloadSelf(LPVOID module)
{
    FreeLibraryAndExitThread(static_cast<HMODULE>(module), 0);
}

} // namespace

// 0x180038170 (runs on the injector-created thread)
Tekken8Overlay::Tekken8Overlay(HMODULE module) : m_module(module)
{
    const std::string logPath = Paths::Narrow(Paths::OverlayDirectory() + L"\\tekken-overlay.log");
    loguru::add_file(logPath.c_str(), loguru::Append, loguru::Verbosity_MAX);

    m_addresses = DataAccess::ResolveGameAddresses();
    // Loaded at process start (proxy DLL), the game may still be unpacking: retry for up to 30 s.
    for (int retry = 0; retry < 30 && !m_addresses.CoreResolved(); ++retry) {
        std::this_thread::sleep_for(std::chrono::seconds(1));
        m_addresses = DataAccess::ResolveGameAddresses();
    }
    if (!m_addresses.CoreResolved()) {
        // The original's caption pointer lands on a NUL byte, so the caption is empty.
        MessageBoxA(nullptr, "Game changed, now the Overlay has to be updated.", "", 0);
        loguru::shutdown();
        CloseHandle(CreateThread(nullptr, 0, UnloadSelf, module, 0, nullptr));
        return;
    }

    auto& sdk = T8SDK::Globals();
    sdk.GEngine = reinterpret_cast<void**>(m_addresses.GEngine.Value);
    sdk.GObjects = reinterpret_cast<void*>(m_addresses.GObjects.Value);
    sdk.AppendString = reinterpret_cast<void*>(m_addresses.AppendString.Value);

    // 0x18003a070: wait until *GEngine is readable for 0x1010 bytes and the FPS variable's
    // float is readable (FUN_18003b5d0 / FUN_18003b6a0).
    auto fpsVariable = reinterpret_cast<float**>(m_addresses.FPSVariable.Value);
    while (!TekkenOverlayCommon::DataAccess::IsReadable(T8SDK::GetEngine(), 0x1010)
           || !TekkenOverlayCommon::DataAccess::IsReadable(*fpsVariable, sizeof(float)))
        std::this_thread::sleep_for(std::chrono::milliseconds(100));

    if (Diagnostics::IsEnabled())
        LOG_F(INFO, "[fps-diag] diagnostics on; t.MaxFPS storage %p, GEngine %p", *fpsVariable, T8SDK::GetEngine());
    m_engine = std::make_shared<DataAccess::UnrealEngineGateway>(reinterpret_cast<void*>(m_addresses.GameModeTick.Value));
    m_tekken = std::make_shared<DataAccess::TekkenGateway>(reinterpret_cast<void*>(m_addresses.TekkenTick.Value),
                                                           reinterpret_cast<void*>(m_addresses.FightStart.Value),
                                                           reinterpret_cast<void*>(m_addresses.Players.Value));

    Diagnostics::LogHookBytes("Tekken8Tick (hooked)", reinterpret_cast<void*>(m_addresses.TekkenTick.Value));

    // 0x18003a3c0: start rendering once past the "Boot" level, or as soon as the stage-select
    // movie player exists (game thread).
    m_waitConnection = m_engine->PostTick.Connect([this] {
        void* world = T8SDK::GetWorld();
        if (!world)
            return;
        if (T8SDK::GetName(world) == "Boot"
            && T8SDK::GetAllObjectsOfClass(T8SDK::FindClass("BP_StageSelect_MoviePlayer_C", false)).empty())
            return;
        m_engine->PostTick.Disconnect(m_waitConnection);

        m_dispatcher = std::make_shared<D3D12RenderingEventDispatcher>();
        m_dispatcher->Uninitialized.Connect([this] { OnD3D12Uninitialized(); });
        m_dispatcher->RequestD3D12Initialization([this](D3D12RenderingEventDispatcher& d) { OnD3D12Initialized(d); });
    });
}

// 0x18003aad0
Tekken8Overlay::~Tekken8Overlay()
{
    if (m_dispatcher)
        m_dispatcher->RequestD3D12Uninitialization();
    m_windowProcedure.reset();
    m_mods.clear();
    m_tekken.reset();
    m_engine.reset();
}

// 0x18003bac0 (render thread, first usable Present)
void Tekken8Overlay::OnD3D12Initialized(D3D12RenderingEventDispatcher& dispatcher)
{
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    io.IniFilename = nullptr; // the original leaves imgui.ini in the game's working directory
    // Exactly as the original (0x18003bb09..0x18003bb17): ImGui never draws its own cursor and the OS
    // cursor display counter is decremented once, here on the render thread. Nothing touches either
    // again; drawing ImGui's software cursor while the menu was open (an earlier rebuild deviation)
    // made the cursor freeze whenever frames stalled.
    io.MouseDrawCursor = false;
    ShowCursor(FALSE);
    io.Fonts->AddFontDefault();

    ImGui_ImplWin32_Init(dispatcher.Window());
    ImGui_ImplDX12_Init(dispatcher.Device(), dispatcher.BufferCount(), dispatcher.Format(), dispatcher.SrvHeap(),
                        dispatcher.SrvHeap()->GetCPUDescriptorHandleForHeapStart(),
                        dispatcher.SrvHeap()->GetGPUDescriptorHandleForHeapStart());
    m_imguiReady = true;

    // FinishInitializingOverlay runs on the game thread (one-shot PostTick subscription).
    m_engine->ExecuteOnGameThread([this] { FinishInitializingOverlay(); });
}

// 0x18003bd80
void Tekken8Overlay::FinishInitializingOverlay()
{
    using namespace BusinessLayer;
    m_mainWindow = std::make_shared<TekkenOverlayCommon::View::MainWindow>();
    m_settings = std::make_shared<TekkenOverlayCommon::BusinessLayer::SettingsManager>(Paths::Settings());

    m_fontChanger = std::make_shared<DefaultFontChanger>();
    auto display = std::make_shared<DisplaySettings>(*m_engine, *m_tekken);
    auto fps = std::make_shared<FPSUnlocker>(*m_tekken, reinterpret_cast<float**>(m_addresses.FPSVariable.Value));
    auto performance = std::make_shared<PerformanceStages>(*m_engine, *m_tekken,
                                                           reinterpret_cast<void*>(m_addresses.StaticLoadObject.Value));
    auto flags = std::make_shared<EngineFlags>(
        *m_engine, reinterpret_cast<void*>(m_addresses.ApplyViewMode.Value),
        m_addresses.ViewModeIndexOffset.Resolved ? m_addresses.ViewModeIndexOffset.Value : 0,
        m_addresses.EngineShowFlagsOffset.Resolved ? m_addresses.EngineShowFlagsOffset.Value : 0);
    auto fov = std::make_shared<FOVChanger>(*m_engine,
                                            reinterpret_cast<void*>(m_addresses.CalculateProjectionMatrixGivenView.Value));
    auto networkLag = std::make_shared<NetworkLag>(reinterpret_cast<void*>(m_addresses.InputLagGetter.Value));
    auto console = std::make_shared<AddConsoleMod>(*m_engine);
    auto interpolation = std::make_shared<Interpolation>(
        *m_engine, *m_tekken, reinterpret_cast<void*>(m_addresses.DoUpdateCamera.Value),
        reinterpret_cast<void*>(m_addresses.SetActorLocationAndRotation.Value),
        reinterpret_cast<void*>(m_addresses.PerformAnimationProcessing.Value));
    m_credits = std::make_shared<Credits>(*display);

    m_mods = { m_fontChanger, fps, performance, flags, fov, networkLag, console, interpolation, display, m_credits };
    for (auto& mod : m_mods)
        mod->Load(m_settings->Section(mod->SettingsKey()));

    // The original has exactly two pages (FinishInitializingOverlay lambda_5 / lambda_6).
    View::Pages pages { fps.get(), interpolation.get(), fov.get(), m_fontChanger.get(), display.get(),
                        performance.get(), flags.get(), networkLag.get(), console.get() };
    m_mainWindow->AddSection("Display Settings", [pages] { View::DrawDisplaySettingsPage(pages); });
    m_mainWindow->AddSection("Misc", [pages] { View::DrawMiscPage(pages); });
    m_mainWindow->Save.Connect([this] { SaveAllSettings(); });

    m_windowProcedure = std::make_shared<TekkenOverlayCommon::DataAccess::WindowProcedureHandler>(
        m_dispatcher->Window(), [this] { return m_mainWindow->IsVisible(); });
    m_windowProcedure->Message.Connect([this](HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
        if (GetAsyncKeyState(VK_F1) & 1) // 0x18003e730: menu toggle
            m_mainWindow->Toggle();
        ImGui_ImplWin32_WndProcHandler(hwnd, msg, wParam, lParam);
    });
    m_windowProcedure->Install();

    m_dispatcher->Render.Connect([this] { RenderFrame(); });
    m_dispatcher->BeforePresent.Connect([fps] { fps->PaceFrame(); }); // rebuild-only frame limiter
    LOG_F(INFO, "Overlay initialized. Press F1 to open the menu.");
}

// 0x18003e7e0
void Tekken8Overlay::RenderFrame()
{
    if (!m_imguiReady || !m_mainWindow)
        return;
    m_fontChanger->ApplyPendingChange();
    // With the menu closed ImGui must not answer WM_SETCURSOR, or it fights the game's hidden cursor.
    ImGuiIO& io = ImGui::GetIO();
    if (m_mainWindow->IsVisible())
        io.ConfigFlags &= ~ImGuiConfigFlags_NoMouseCursorChange;
    else
        io.ConfigFlags |= ImGuiConfigFlags_NoMouseCursorChange;

    ImGui_ImplDX12_NewFrame();
    ImGui_ImplWin32_NewFrame();
    ImGui::NewFrame();
    //m_credits->DrawWatermark(); // drawn whether or not the menu is open
    m_mainWindow->Draw();
    ImGui::Render();
    m_dispatcher->SubmitImGuiDrawData();
}

// 0x18003b770 (render thread, during teardown)
void Tekken8Overlay::OnD3D12Uninitialized()
{
    if (m_windowProcedure)
        m_windowProcedure->Restore();
    if (m_imguiReady) {
        ImGui_ImplDX12_Shutdown();
        ImGui_ImplWin32_Shutdown();
        ImGui::DestroyContext();
        m_imguiReady = false;
    }
}

// 0x18003e080
void Tekken8Overlay::SaveAllSettings()
{
    for (auto& mod : m_mods)
        mod->Save(m_settings->Section(mod->SettingsKey()));
    m_settings->Save();
    LOG_F(INFO, "Settings saved.");
}

} // namespace Tekken8Overlay
