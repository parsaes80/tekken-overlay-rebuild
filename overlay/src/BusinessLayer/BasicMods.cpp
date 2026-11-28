// FPSUnlocker, NetworkLag, FOVChanger, AddConsoleMod, DefaultFontChanger, Credits.

#include <imgui.h>
#include <imgui_impl_dx12.h>

#include <algorithm>
#include <chrono>
#include <cfloat>
#include <cmath>
#include <filesystem>
#include <random>

#include "BusinessLayer/Mods.h"
#include "BusinessLayer/SettingsManager.h"
#include "Common/Diagnostics.h"
#include "Common/Log.h"
#include "Common/Paths.h"
#include "DataAccess/Hook.h"
#include "DataAccess/Memory.h"
#include "View/Widgets.h"

namespace Tekken8Overlay::BusinessLayer {

using TekkenOverlayCommon::BusinessLayer::Get;
using TekkenOverlayCommon::DataAccess::Hook;
using TekkenOverlayCommon::DataAccess::IsReadable;
using TekkenOverlayCommon::View::DisabledScope;
using TekkenOverlayCommon::View::HelpMarker;
namespace Offsets = T8SDK::Offsets;

// ---------------------------------------------------------------------------------------------
// FPSUnlocker

FPSUnlocker::FPSUnlocker(TekkenGateway& tekken, float** fpsVariable) : m_fpsVariable(fpsVariable)
{
    tekken.Frame.Connect([this](double) { Apply(); });
}

void FPSUnlocker::Load(const YAML::Node& section)
{
    m_enabled = Get(section, "IsEnabled", true);
    m_fps = m_fpsInput = Get(section, "FPS", 300);
    m_precise = Get(section, "UsePreciseFrameLimiter", true); // rebuild-only key
}

void FPSUnlocker::Save(YAML::Node section) const
{
    section["IsEnabled"] = m_enabled;
    section["FPS"] = m_fps;
    section["UsePreciseFrameLimiter"] = m_precise.load();
}

// The game keeps resetting its limit, so it is re-written every frame. No cvar is used.
// With the precise limiter (rebuild-only, default) Unreal's own cap is only raised out of the way
// (PreciseEngineCap) and FramePacer limits to m_fps right before Present. Unreal's limiter sleeps on
// the game thread with millisecond granularity, which gives uneven frame times.
constexpr float PreciseEngineCap = 1000.0f;

FPSUnlocker::~FPSUnlocker()
{
    Restore();
}

void FPSUnlocker::Apply()
{
    namespace Diag = TekkenOverlayCommon::Diagnostics;
    Diag::ScopedCost cost(Diag::Cost::FpsApply);
    const bool diagnostics = Diag::IsEnabled();
    if (diagnostics) {
        Diag::Fps().FpsApplies++;
        Diag::Fps().Enabled = m_enabled;
        Diag::Fps().TargetFps = m_fps;
    }
    const bool precise = m_precise.load(std::memory_order_relaxed);
    m_pacer.SetTargetFps(m_enabled && precise ? static_cast<double>(m_fps) : 0.0);
    if (!m_enabled) {
        if (m_native.Applied)
            Restore();
        return;
    }
    const float fps = precise ? PreciseEngineCap : static_cast<float>(m_fps);
    void* engine = T8SDK::GetEngine();
    if (engine && IsReadable(engine, Offsets::EngineFrameRate + 4)) {
        auto& flags = T8SDK::Field<uint8_t>(engine, Offsets::EngineFrameRateFlags);
        auto& frameRate = T8SDK::Field<float>(engine, Offsets::EngineFrameRate);
        if (diagnostics) {
            Diag::Fps().EngineFlags = flags;
            Diag::Fps().EngineFloat = frameRate;
            Diag::Fps().EngineWritten++;
        }
        if (!m_native.Applied || (flags & 0x40)) // a set bit can only be the game's
            m_native.FixedFrameRateFlag = (flags & 0x40) != 0;
        if (!m_native.Applied || frameRate != m_native.Written)
            m_native.EngineFrameRate = frameRate;
        flags &= ~0x40;
        frameRate = fps;
    }
    if (m_fpsVariable && IsReadable(m_fpsVariable, 8) && IsReadable(*m_fpsVariable, 8)) {
        if (diagnostics) {
            Diag::Fps().MaxFpsGameThread = (*m_fpsVariable)[0];
            Diag::Fps().MaxFpsRenderThread = (*m_fpsVariable)[1];
            Diag::Fps().FpsWritten++;
        }
        if (!m_native.Applied || **m_fpsVariable != m_native.Written)
            m_native.MaxFps = **m_fpsVariable;
        **m_fpsVariable = fps;
    }
    m_native.Written = fps;
    m_native.Applied = true;
}

void FPSUnlocker::Restore()
{
    if (!m_native.Applied)
        return;
    m_native.Applied = false;
    void* engine = T8SDK::GetEngine();
    if (engine && IsReadable(engine, Offsets::EngineFrameRate + 4)) {
        if (m_native.FixedFrameRateFlag)
            T8SDK::Field<uint8_t>(engine, Offsets::EngineFrameRateFlags) |= 0x40;
        if (T8SDK::Field<float>(engine, Offsets::EngineFrameRate) == m_native.Written)
            T8SDK::Field<float>(engine, Offsets::EngineFrameRate) = m_native.EngineFrameRate;
    }
    if (m_fpsVariable && IsReadable(m_fpsVariable, 8) && IsReadable(*m_fpsVariable, 8) && **m_fpsVariable == m_native.Written)
        **m_fpsVariable = m_native.MaxFps;
    LOG_F(INFO, "FPS unlocker off: restored the game's frame-rate cap (t.MaxFPS %.1f)", m_native.MaxFps);
}

// FPSUnlockerView (0x18007a890)
void FPSUnlocker::DrawSettings()
{
    DisabledScope unavailable(!m_fpsVariable);
    ImGui::Checkbox("Enable custom FPS", &m_enabled);
    DisabledScope disabled(!m_enabled);
    ImGui::PushItemWidth(ImGui::GetFontSize() * 6.0f);
    ImGui::InputInt("##maxFPSInputInt", &m_fpsInput, 0, 0);
    ImGui::PopItemWidth();
    ImGui::SameLine();
    if (ImGui::Button("Set FPS"))
        m_fps = std::max(m_fpsInput, 1);
    bool precise = m_precise;
    if (ImGui::Checkbox("Precise frame limiter (RTSS-style)", &precise))
        m_precise = precise;
    HelpMarker("Limits the frame rate right before each frame is shown, on a fixed schedule, like RTSS. Gives "
               "even frame times. Untick to let the game's own limiter do it (the original overlay's behaviour).");
}

// ---------------------------------------------------------------------------------------------
// NetworkLag

namespace {
struct InputLag; // Tekken8::Entities::InputLag
using InputLagHook = Hook<int(InputLag*, int), 0>;
} // namespace

NetworkLag::NetworkLag(void* inputLagGetter)
{
    if (!inputLagGetter)
        return;
    // The original replaces the getter outright while enabled (MH_EnableHook/MH_DisableHook).
    m_hook = std::make_shared<InputLagHook>(inputLagGetter,
                                            [this](InputLagHook::Function original, InputLag* self, int arg) {
                                                return m_enabled ? m_inputLag : original(self, arg);
                                            });
}

void NetworkLag::Load(const YAML::Node& section)
{
    m_enabled = Get(section, "Enabled", false);
    m_inputLag = Get(section, "InputLag", 0);
}

void NetworkLag::Save(YAML::Node section) const
{
    section["Enabled"] = m_enabled;
    section["InputLag"] = m_inputLag;
}

// NetworkLagView (0x1800582a0); the long description is the "Network Lag" panel's tooltip.
void NetworkLag::DrawSettings()
{
    DisabledScope unavailable(!m_hook);
    ImGui::Checkbox("Enabled", &m_enabled);
    DisabledScope disabled(!m_enabled);
    ImGui::Text("Input Lag: ");
    ImGui::SameLine(0.0f, 0.0f);
    ImGui::PushItemWidth(ImGui::GetFontSize() * 4.0f);
    if (ImGui::InputInt("##InputLag", &m_inputLag, 0, 0))
        m_inputLag = std::max(m_inputLag, 0);
    ImGui::PopItemWidth();
}

// ---------------------------------------------------------------------------------------------
// FOVChanger

namespace {
using ProjectionHook = Hook<void(void* viewInfo, uint8_t aspectRatioAxisConstraint, void*, void*), 5>;
constexpr uintptr_t ViewInfoFOV = 0x30;
constexpr uintptr_t ViewInfoAspectRatio = 0x48;
constexpr uintptr_t ViewInfoConstrainFlags = 0x4C; // bit 0 = bConstrainAspectRatio
} // namespace

FOVChanger::FOVChanger(UnrealEngineGateway& engine, void* calculateProjectionMatrixGivenView) : m_engine(engine)
{
    if (!calculateProjectionMatrixGivenView)
        return;
    m_hook = std::make_shared<ProjectionHook>(
        calculateProjectionMatrixGivenView,
        [this](ProjectionHook::Function original, void* view, uint8_t constraint, void* a, void* b) {
            if (m_enabled) { // 0x180021d20
                if (m_wantedFOV != -1.0f) {
                    T8SDK::Field<float>(view, ViewInfoFOV) = m_wantedFOV;
                    uint8_t& flags = T8SDK::Field<uint8_t>(view, ViewInfoConstrainFlags);
                    flags = (flags & ~1) | (m_unlockAspectRatio ? 0 : 1);
                }
                if (m_cameraAspectRatio != -1.0f)
                    T8SDK::Field<float>(view, ViewInfoAspectRatio) = m_cameraAspectRatio;
            }
            original(view, constraint, a, b);
        });
}

void FOVChanger::Load(const YAML::Node& section)
{
    m_enabled = Get(section, "IsEnabled", false);
    m_preserveYFOV = Get(section, "PreserveYFOV", false);
    m_unlockAspectRatio = Get(section, "UnlockAspectRatio", false);
    m_cameraAspectRatio = Get(section, "CameraAspectRatio", -1.0f);
    m_wantedFOV = Get(section, "WantedFOV", -1.0f);
    if (m_unlockAspectRatio)
        ApplyAspectRatioConstraint();
    if (m_preserveYFOV)
        ApplyPreserveYFOV();
}

void FOVChanger::Save(YAML::Node section) const
{
    section["IsEnabled"] = m_enabled;
    section["PreserveYFOV"] = m_preserveYFOV;
    section["UnlockAspectRatio"] = m_unlockAspectRatio;
    section["CameraAspectRatio"] = m_cameraAspectRatio;
    section["WantedFOV"] = m_wantedFOV;
}

// "Black bars fix": UCameraComponent::SetConstraintAspectRatio(!unlock) on every camera.
void FOVChanger::ApplyAspectRatioConstraint()
{
    m_engine.ExecuteOnGameThread([constrain = !m_unlockAspectRatio] {
        for (void* camera : T8SDK::GetAllObjectsOfClass(T8SDK::FindClass("CameraComponent")))
            T8SDK::SetConstraintAspectRatio(camera, constrain);
    });
}

// ULocalPlayer::AspectRatioAxisConstraint: 0 = MaintainYFOV, 1 = MaintainXFOV.
void FOVChanger::ApplyPreserveYFOV()
{
    m_engine.ExecuteOnGameThread([value = static_cast<uint8_t>(!m_preserveYFOV)] {
        for (void* player : T8SDK::GetAllObjectsOfClass(T8SDK::FindClass("LocalPlayer")))
            T8SDK::Field<uint8_t>(player, Offsets::LocalPlayerAspectRatioAxisConstraint) = value;
    });
}

// FOVChangerView (0x180021d60)
void FOVChanger::DrawSettings()
{
    DisabledScope unavailable(!m_hook);
    ImGui::Checkbox("Enabled", &m_enabled);
    ImGui::PushItemWidth(ImGui::GetFontSize() * 4.0f);
    {
        DisabledScope disabled(!m_enabled);
        if (ImGui::Checkbox("Black bars fix", &m_unlockAspectRatio))
            ApplyAspectRatioConstraint();
        HelpMarker("Don't constraint aspect ratio to 16:9 and 21:9. Useful if you play on a monitor that isn't using "
                   "one of those aspect ratios.");
        if (ImGui::Checkbox("Preserve Y FOV", &m_preserveYFOV))
            ApplyPreserveYFOV();
        HelpMarker("Preserves vertical FOV. When you set FOV on one aspect ratio and then change to a different "
                   "aspect ratio, the game will preserve vertical FOV and change the horizontal FOV, instead of zooming "
                   "in and out on different aspect ratio monitors");
        ImGui::InputFloat("FOV", &m_wantedFOV, 0.0f, 0.0f, "%.3f");
        ImGui::InputFloat("Camera Aspect Ratio", &m_cameraAspectRatio, 0.0f, 0.0f, "%.3f");
        HelpMarker("Set aspect ratio for the camera\nSet to -1 to not apply it.");
    }
    ImGui::PopItemWidth();
}

// ---------------------------------------------------------------------------------------------
// AddConsoleMod

AddConsoleMod::AddConsoleMod(UnrealEngineGateway& engine) : m_engine(engine) {}

void AddConsoleMod::Load(const YAML::Node& section)
{
    SetEnabled(Get(section, "Enabled", false));
}

void AddConsoleMod::Save(YAML::Node section) const
{
    section["Enabled"] = m_enabled;
}

// CreateConsole 0x1800567d0 / DestroyConsole 0x1800565f0
void AddConsoleMod::SetEnabled(bool enabled)
{
    m_enabled = enabled;
    m_engine.ExecuteOnGameThread([enabled] {
        void* viewport = T8SDK::GetGameViewport();
        if (!viewport)
            return;
        void*& console = T8SDK::Field<void*>(viewport, Offsets::ViewportConsole);
        if (!enabled) {
            console = nullptr;
            return;
        }
        if (!console)
            console = T8SDK::SpawnObject(T8SDK::FindClass("Console"), viewport);
    });
}

// AddConsoleModSettingsView (0x1800778c0)
void AddConsoleMod::DrawSettings()
{
    bool enabled = m_enabled;
    if (ImGui::Checkbox("Enable", &enabled))
        SetEnabled(enabled);
}

// ---------------------------------------------------------------------------------------------
// DefaultFontChanger

void DefaultFontChanger::Load(const YAML::Node& section)
{
    m_enabled = Get(section, "Enabled", false);
    m_fontSize = m_fontSizeInput = Get(section, "FontSize", 20);
    m_pending = true;
}

void DefaultFontChanger::Save(YAML::Node section) const
{
    section["Enabled"] = m_enabled;
    section["FontSize"] = m_fontSize;
}

// DefaultFontChangerView (0x18006d8c0)
void DefaultFontChanger::DrawSettings()
{
    if (ImGui::Checkbox("Enabled", &m_enabled))
        m_pending = true;
    DisabledScope disabled(!m_enabled);
    ImGui::Text("Tekken Overlay UI Font Size");
    HelpMarker("Allows to change font size of Tekken Overlay UI");
    ImGui::PushItemWidth(ImGui::GetFontSize() * 6.0f);
    ImGui::InputInt("##DefaultFontSizeInputInt", &m_fontSizeInput, 1, 100);
    ImGui::PopItemWidth();
    ImGui::SameLine();
    ImGui::PushID(this);
    if (ImGui::Button("Apply")) {
        m_fontSize = std::clamp(m_fontSizeInput, 8, 72);
        m_fontSizeInput = m_fontSize;
        m_pending = true;
    }
    ImGui::PopID();
}

bool DefaultFontChanger::ApplyPendingChange()
{
    if (!m_pending)
        return false;
    m_pending = false;

    ImGuiIO& io = ImGui::GetIO();
    io.FontDefault = nullptr;
    if (m_enabled) {
        // assets\fonts\ui.ttf if supplied, else Windows' own Segoe UI (what ui.ttf is), else ImGui's default.
        char windows[MAX_PATH] = {};
        GetWindowsDirectoryA(windows, MAX_PATH);
        const std::string candidates[] = {
            TekkenOverlayCommon::Paths::Narrow(TekkenOverlayCommon::Paths::Assets()) + "\\fonts\\ui.ttf",
            std::string(windows) + "\\Fonts\\segoeui.ttf",
        };
        for (const std::string& path : candidates) {
            std::error_code error;
            if (!std::filesystem::exists(path, error))
                continue;
            if (ImFont* font = io.Fonts->AddFontFromFileTTF(path.c_str(), static_cast<float>(m_fontSize))) {
                io.FontDefault = font;
                break;
            }
        }
        if (!io.FontDefault)
            LOG_F(WARNING, "No UI font found (assets\\fonts\\ui.ttf or Segoe UI); keeping ImGui's default font");
    }
    io.Fonts->Build();
    ImGui_ImplDX12_InvalidateDeviceObjects(); // font texture is recreated on the next NewFrame
    return true;
}

// ---------------------------------------------------------------------------------------------
// Credits (0x180077940): names shuffled with mt19937; the OLED fix keeps cycling the colour.

Credits::Credits(const DisplaySettings& display) : m_display(display), m_names { "ParkourGrip", "CottonSock", "KulaGGin" }
{
    std::mt19937 random(std::random_device {}());
    std::shuffle(m_names.begin(), m_names.end(), random);
    // 0x180077bb0: "Tekken Overlay 7.5.11-8.3.00.00-2 [name, name, name]"
    m_text = "Tekken Overlay 7.5.11-8.3.00.00-2 [";
    for (size_t i = 0; i < m_names.size(); ++i)
        m_text += (i ? ", " : "") + m_names[i];
    m_text += "]";
}

// CreditsView (0x180078c70 / OLED variant 0x180078e70): centred at the bottom of the screen on
// the foreground draw list, 16 px. Normally black shadow + white text offset by (-1, -1); with the
// OLED fix, no shadow and a colour whose R/G/B (signed bytes / 255) step +1/+2/+3 every 100 frames.
void Credits::DrawWatermark()
{
    ImFont* font = ImGui::GetFont() ? ImGui::GetFont() : ImGui::GetIO().Fonts->Fonts[0];
    const ImVec2 display = ImGui::GetMainViewport()->Size;
    const ImVec2 size = font->CalcTextSizeA(16.0f, FLT_MAX, FLT_MAX, m_text.c_str());
    const ImVec2 position(display.x * 0.5f - size.x * 0.5f, display.y - size.y);
    ImDrawList* drawList = ImGui::GetForegroundDrawList();
    const ImVec2 textPosition(position.x - 1.0f, position.y - 1.0f);

    if (!m_display.OLEDFix()) {
        ImGui::PushID("WatermarkShadow");
        drawList->AddText(font, 16.0f, position, IM_COL32(0, 0, 0, 255), m_text.c_str());
        ImGui::PopID();
        ImGui::PushID("WatermarkText");
        drawList->AddText(font, 16.0f, textPosition, IM_COL32_WHITE, m_text.c_str());
        ImGui::PopID();
        return;
    }

    const ImVec4 color(m_oledColor[0] / 255.0f, m_oledColor[1] / 255.0f, m_oledColor[2] / 255.0f, 1.0f);
    ImGui::PushID("WatermarkText");
    drawList->AddText(font, 16.0f, textPosition, ImGui::ColorConvertFloat4ToU32(color), m_text.c_str());
    ImGui::PopID();
    if (m_oledFrame % 100 == 0) {
        m_oledColor[0] = static_cast<int8_t>(m_oledColor[0] + 1);
        m_oledColor[1] = static_cast<int8_t>(m_oledColor[1] + 2);
        m_oledColor[2] = static_cast<int8_t>(m_oledColor[2] + 3);
    }
    ++m_oledFrame;
}

void Credits::DrawSettings()
{
}

} // namespace Tekken8Overlay::BusinessLayer
