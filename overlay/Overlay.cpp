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

    m_gameplay->Frame.Connect([this](double) { m_gameThread->RunTasksIfPaused(); });
    //m_netDiagnostics = std::make_shared<NetDiagnostics>(*m_gameplay); // logs online matchmaking in detail

    m_fsrUpscaler = std::make_shared<FsrUpscaler>(); // before the game creates its FSR 2 contexts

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
    m_gpuProfiler.reset();
    m_netDiagnostics.reset();
    m_renderWatch.reset();
    m_mods.clear();
    m_updater.reset();
    m_fsrUpscaler.reset();
    m_gameplay.reset();
    m_gameThread.reset();
}

static void InitializeImGuiRenderer(D3D12Hook& d3d12)
{
    ImGui_ImplDX12_Init(d3d12.Device(), d3d12.BufferCount(), d3d12.Format(), d3d12.SrvHeap(),
                        d3d12.SrvHeap()->GetCPUDescriptorHandleForHeapStart(),
                        d3d12.SrvHeap()->GetGPUDescriptorHandleForHeapStart());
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
    InitializeImGuiRenderer(d3d12);
    // Its pipeline is made for one format.
    d3d12.FormatChanged.Connect([&d3d12] {
        ImGui_ImplDX12_Shutdown();
        InitializeImGuiRenderer(d3d12);
    });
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
    auto upscaling = std::make_shared<Upscaling>(*m_gameThread, *m_gameplay, m_fsrUpscaler);
    auto graphics = std::make_shared<GraphicsSettings>(*m_gameThread, *m_gameplay, *upscaling);
    auto fps = std::make_shared<FpsUnlocker>(*m_gameplay, reinterpret_cast<float**>(m_addresses.FPSVariable.Value));
    auto flags = std::make_shared<ShowFlags>(
        *m_gameThread, reinterpret_cast<void*>(m_addresses.ApplyViewMode.Value),
        m_addresses.ViewModeIndexOffset.Resolved ? m_addresses.ViewModeIndexOffset.Value : 0,
        m_addresses.EngineShowFlagsOffset.Resolved ? m_addresses.EngineShowFlagsOffset.Value : 0);
    auto performance = std::make_shared<PerformanceTweaks>(*m_gameThread, *m_gameplay, *flags,
                                                           reinterpret_cast<void*>(m_addresses.StaticLoadObject.Value));
    auto fov = std::make_shared<FovChanger>(*m_gameThread,
                                            reinterpret_cast<void*>(m_addresses.CalculateProjectionMatrixGivenView.Value));
    auto glassFix = std::make_shared<GlassFix>(*m_gameplay);
    auto networkLag = std::make_shared<NetworkLag>(reinterpret_cast<void*>(m_addresses.InputLagGetter.Value));
    auto console = std::make_shared<Console>(*m_gameThread);
    auto interpolation = std::make_shared<Interpolation>(
        *m_gameThread, *m_gameplay, reinterpret_cast<void*>(m_addresses.DoUpdateCamera.Value),
        reinterpret_cast<void*>(m_addresses.SetActorLocationAndRotation.Value),
        reinterpret_cast<void*>(m_addresses.PerformAnimationProcessing.Value));
    m_watermark = std::make_shared<Watermark>(*graphics);
    const std::wstring& overlayDirectory = Paths::OverlayDirectory();
    m_updater = std::make_shared<Updater>(overlayDirectory.substr(0, overlayDirectory.find_last_of(L"\\/")));

    if (Diagnostics::RenderLogging())
        m_renderWatch = std::make_shared<RenderWatch>(*m_gameThread); // before the mods change anything
    m_mods = { m_menuFont, fps, performance, flags, fov, networkLag, console, interpolation, upscaling, graphics, glassFix,
               m_watermark, m_updater };
    for (auto& mod : m_mods)
        mod->Load(m_settings->Section(mod->SettingsKey()));
    m_updater->Start();

    // The original has exactly two pages (CreateMods lambda_5 / lambda_6).
    Pages pages { fps.get(), interpolation.get(), fov.get(), m_menuFont.get(), graphics.get(),
                        performance.get(), glassFix.get(), flags.get(), networkLag.get(), console.get(), m_updater.get() };
    if (Diagnostics::IsEnabled()) {
        m_gpuProfiler = std::make_shared<GpuProfiler>();
        m_d3d12->BeforePresent.Connect([this] { m_gpuProfiler->OnPresent(m_d3d12->Device(), m_d3d12->Queue()); });
        pages.drawDiagnostics = [this] { DrawDiagnostics(); };
    }
    m_menu->AddSection("Display Settings", [pages] { DrawDisplaySettingsPage(pages); });
    m_menu->AddSection("Misc", [pages] { DrawMiscPage(pages); });
    m_menu->Save.Connect([this] { SaveAllSettings(); });

    m_windowHook = std::make_shared<WindowHook>(
        m_d3d12->Window(), [this] { return m_menu->IsVisible(); });
    m_windowHook->Message.Connect([this](HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
        if (GetAsyncKeyState(VK_F1) & 1) // 0x18003e730: menu toggle
            m_menu->Toggle();
        if (msg == WM_DESTROY)
            OnWindowDestroyed(hwnd);
        ImGui_ImplWin32_WndProcHandler(hwnd, msg, wParam, lParam);
    });
    m_windowHook->Install();

    m_d3d12->Render.Connect([this] { RenderFrame(); });
    m_d3d12->BeforePresent.Connect([fps] { fps->PaceFrame(); }); // rebuild-only frame limiter
    LOG_F(INFO, "Overlay initialized. Press F1 to open the menu.");
}

void Overlay::DrawDiagnostics()
{
    if (ImGui::Button("Profile GPU")) {
        m_gameThread->ExecuteConsoleCommand(L"r.ParallelCmdListInheritBreadcrumbs 1"); // names work recorded on worker threads
        m_gpuProfiler->Start(m_fsrUpscaler->Status());
    }
    ImGui::TextUnformatted(m_gpuProfiler->Status().c_str());
}

// Steam's library sometimes never returns when the game shuts down; end the process if the window is gone and it is stuck.
void Overlay::OnWindowDestroyed(HWND window)
{
    LOG_F(INFO, "Game window destroyed");
    struct Watch {
        HWND Window;
        std::shared_ptr<D3D12Hook> D3D12;
    };
    const auto wait = [](void* parameter) -> DWORD {
        const std::unique_ptr<Watch> watch(static_cast<Watch*>(parameter));
        Sleep(10000);
        if (!IsWindow(watch->Window) && GetTickCount64() - watch->D3D12->LastPresent() > 8000) {
            LOG_F(WARNING, "The game is stuck while closing; ending the process");
            loguru::flush();
            TerminateProcess(GetCurrentProcess(), 0);
        }
        return 0;
    };
    CloseHandle(CreateThread(nullptr, 0, wait, new Watch { window, m_d3d12 }, 0, nullptr));
}

// 0x18003e7e0
void Overlay::RenderFrame()
{
    if (!m_imguiReady || !m_menu)
        return;
    if (m_menuFont->IsChangePending()) {
        m_d3d12->WaitForGpu(); // frames in flight use the old font texture
        m_menuFont->ApplyPendingChange();
    }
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
    m_updater->DrawNotice(m_menu->IsVisible());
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
