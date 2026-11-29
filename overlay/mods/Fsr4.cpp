#include "mods/Fsr4.h"

#include <imgui.h>

#include <algorithm>
#include <iterator>

#include "core/Log.h"
#include "core/SettingsFile.h"
#include "game/Unreal.h"

namespace overlay {

constexpr float QualityRatios[] = { 1.0f, 1.5f, 1.7f, 2.0f };
// The game skips FSR 2 at exactly full resolution, so native AA renders a hair below it; later steps only if needed.
constexpr float NativeRatios[] = { 1.005f, 1.02f, 1.05f };

static std::vector<DropDownMenu::Option> QualityOptions()
{
    return { { "Native AA", "Full resolution. Best image, highest cost." },
             { "Quality", "Renders at 67% and upscales." },
             { "Balanced", "Renders at 59% and upscales." },
             { "Performance", "Renders at 50% and upscales." } };
}

static void SetVariable(const wchar_t* name, int value)
{
    unreal::ExecuteConsoleCommand(std::wstring(name) + L" " + std::to_wstring(value));
}

Fsr4::Fsr4(GameThread& gameThread, Gameplay& gameplay, std::shared_ptr<FsrUpscaler> upscaler)
    : m_gameThread(gameThread), m_gameplay(gameplay), m_upscaler(std::move(upscaler)),
      m_qualityMenu("##Fsr4Quality", QualityOptions(), 0, DropDownWidth)
{
    gameplay.Frame.Connect([this](double) { CheckRunning(); });
}

void Fsr4::ApplyRatio()
{
    const int quality = m_qualityMenu.Selected();
    m_upscaler->SetRatio(quality == 0 ? NativeRatios[m_nativeStep] : QualityRatios[quality]);
}

void Fsr4::CheckRunning()
{
    const bool settled = std::chrono::steady_clock::now() - m_applied > std::chrono::seconds(2);
    if (!m_enabled || !m_upscaler->GameSupported() || m_saved.empty() || !settled || !m_gameplay.PlayersValidCached()
        || m_qualityMenu.Selected() != 0 || m_upscaler->CalledWithin(std::chrono::seconds(1))
        || m_nativeStep + 1 >= std::size(NativeRatios))
        return;
    ++m_nativeStep;
    LOG_F(INFO, "FSR: the game isn't calling FSR 2; trying ratio %.4f", NativeRatios[m_nativeStep]);
    m_applied = std::chrono::steady_clock::now();
    ApplyRatio();
    Apply(true);
}

void Fsr4::Load(const YAML::Node& section)
{
    m_enabled = Get(section, "Enabled", false) && m_upscaler->GameSupported();
    m_qualityMenu.SetSelected(Get(section, "Quality", 0));
    m_sharpness = std::clamp(Get(section, "Sharpness", 0.0f), 0.0f, 1.0f);
    m_upscaler->SetSharpness(m_sharpness);
    ApplyRatio();
    m_upscaler->SetEnabled(m_enabled);
}

void Fsr4::Save(YAML::Node section) const
{
    section["Enabled"] = m_enabled;
    section["Quality"] = m_qualityMenu.Selected();
    section["Sharpness"] = m_sharpness;
}

void Fsr4::SetEnabled(bool enabled)
{
    if (enabled == m_enabled)
        return;
    m_enabled = enabled;
    m_upscaler->SetEnabled(enabled);
    if (enabled) {
        Apply(true);
        return;
    }
    m_gameThread.Run([this] {
        for (const SavedVariable& v : m_saved)
            SetVariable(v.Name.c_str(), v.Value);
        m_saved.clear();
    });
}

void Fsr4::Apply(bool restart)
{
    if (!m_enabled)
        return;
    m_gameThread.Run([this, restart] {
        if (!restart && unreal::GetConsoleInt(L"r.FidelityFX.FSR2.Enabled") == 1 && !m_saved.empty())
            return;
        m_applied = std::chrono::steady_clock::now();
        if (m_saved.empty())
            for (const wchar_t* name : { L"r.FidelityFX.FSR2.Enabled", L"r.XeSS.Enabled", L"r.TemporalAA.Upsampling",
                                         L"r.TemporalAA.Upscaler", L"r.FidelityFX.FSR2.QualityMode", L"r.FidelityFX.FSR2.CreateReactiveMask" })
                m_saved.push_back({ name, unreal::GetConsoleInt(name) });
        SetVariable(L"r.XeSS.Enabled", 0);
        SetVariable(L"r.TemporalAA.Upsampling", 1);
        SetVariable(L"r.TemporalAA.Upscaler", 1);
        SetVariable(L"r.FidelityFX.FSR2.CreateReactiveMask", 0); // an extra GPU pass FSR 4 doesn't need
        // The plugin recalculates the render resolution when these change, so make sure that they do.
        SetVariable(L"r.FidelityFX.FSR2.Enabled", 0);
        SetVariable(L"r.FidelityFX.FSR2.QualityMode", 2);
        SetVariable(L"r.FidelityFX.FSR2.QualityMode", 1);
        SetVariable(L"r.FidelityFX.FSR2.Enabled", 1);
    });
}

void Fsr4::DrawSettings()
{
    ImGui::Text("FSR 4 Quality");
    if (m_qualityMenu.Draw()) {
        ApplyRatio();
        Apply(true);
    }
    ImGui::Text("FSR 4 Sharpness");
    ImGui::SetNextItemWidth(ImGui::GetFontSize() * DropDownWidth);
    if (ImGui::SliderFloat("##Fsr4Sharpness", &m_sharpness, 0.0f, 1.0f, "%.2f"))
        m_upscaler->SetSharpness(m_sharpness);
    ImGui::TextUnformatted(m_upscaler->Status().c_str());
}

} // namespace overlay
