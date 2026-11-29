#include "mods/FpsUnlocker.h"

#include <imgui.h>

#include <algorithm>

#include "core/Diagnostics.h"
#include "core/Log.h"
#include "core/Memory.h"
#include "core/SettingsFile.h"
#include "game/Unreal.h"
#include "menu/Widgets.h"

namespace overlay {

namespace Offsets = unreal::Offsets;

FpsUnlocker::FpsUnlocker(Gameplay& gameplay, float** fpsVariable) : m_fpsVariable(fpsVariable)
{
    gameplay.Frame.Connect([this](double) { Apply(); });
}

void FpsUnlocker::Load(const YAML::Node& section)
{
    m_enabled = Get(section, "IsEnabled", true);
    m_fps = m_fpsInput = Get(section, "FPS", 300);
    m_precise = Get(section, "UsePreciseFrameLimiter", true); // rebuild-only key
}

void FpsUnlocker::Save(YAML::Node section) const
{
    section["IsEnabled"] = m_enabled;
    section["FPS"] = m_fps;
    section["UsePreciseFrameLimiter"] = m_precise.load();
}

// With the precise limiter, Unreal's own cap is only moved out of the way.
constexpr float PreciseEngineCap = 1000.0f;

FpsUnlocker::~FpsUnlocker()
{
    Restore();
}

void FpsUnlocker::Apply()
{
    namespace Diag = Diagnostics;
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
    void* engine = unreal::GetEngine();
    if (engine && IsReadable(engine, Offsets::EngineFrameRate + 4)) {
        auto& flags = unreal::Field<uint8_t>(engine, Offsets::EngineFrameRateFlags);
        auto& frameRate = unreal::Field<float>(engine, Offsets::EngineFrameRate);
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

void FpsUnlocker::Restore()
{
    if (!m_native.Applied)
        return;
    m_native.Applied = false;
    void* engine = unreal::GetEngine();
    if (engine && IsReadable(engine, Offsets::EngineFrameRate + 4)) {
        if (m_native.FixedFrameRateFlag)
            unreal::Field<uint8_t>(engine, Offsets::EngineFrameRateFlags) |= 0x40;
        if (unreal::Field<float>(engine, Offsets::EngineFrameRate) == m_native.Written)
            unreal::Field<float>(engine, Offsets::EngineFrameRate) = m_native.EngineFrameRate;
    }
    if (m_fpsVariable && IsReadable(m_fpsVariable, 8) && IsReadable(*m_fpsVariable, 8) && **m_fpsVariable == m_native.Written)
        **m_fpsVariable = m_native.MaxFps;
    LOG_F(INFO, "FPS unlocker off: restored the game's frame-rate cap (t.MaxFPS %.1f)", m_native.MaxFps);
}

// FPSUnlockerView (0x18007a890)
void FpsUnlocker::DrawSettings()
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

} // namespace overlay
