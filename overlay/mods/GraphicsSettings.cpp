#include "mods/GraphicsSettings.h"

#include <imgui.h>

#include <algorithm>
#include <cfloat>
#include <cstdio>
#include <sstream>

#include "core/Log.h"
#include "core/Memory.h"
#include "core/SettingsFile.h"

namespace overlay {

using unreal::Field;
using unreal::ObjectsOf;

// Byte offsets recovered from the GraphicsSettings lambdas (features report section 7).
constexpr uintptr_t PostProcessVolumeEnabled = 0x9CC;   // bit 0 (bEnabled)
constexpr uintptr_t PPVOverrideReflectionMethod = 0x2F9; // bit 0x04
constexpr uintptr_t PPVOverrideGIMethod = 0x2FD;         // bit 0x10
constexpr uintptr_t CharacterLightComponents[] = { 0x2A0, 0x2A8, 0x2B0 };
constexpr uintptr_t CharacterLightColors = 0x358; // TArray<FLinearColor>

// Options and descriptions from DisplaySettingsView's constructor (0x180069d80).
std::vector<DropDownMenu::Option> QualityOptions()
{
    return { { "Low", "" }, { "Medium", "" }, { "High", "" }, { "Epic", "" }, { "Cinematic", "" } };
}

std::vector<DropDownMenu::Option> GlobalIlluminationOptions()
{
    return {
        { "None", "Default. Global Illumination can be baked into Lightmaps but no technique will be used for Dynamic "
                  "Global Illumination." },
        { "Lumen", "Use Lumen Global Illumination for all lights, emissive materials casting light and SkyLight "
                   "Occlusion.\nLumen is a Dynamic lighting system that's supposed to provide more realistic "
                   "lighting.\nYou can read what it does and how it works online." },
        { "SSGI", "Standalone Screen Space Global Illumination. Low cost, but limited by screen space information." },
    };
}

std::vector<DropDownMenu::Option> ReflectionOptions()
{
    return {
        { "None", "Reflections can come from placed Reflection Captures, Planar Reflections and Skylight but no global "
                  "reflection method will be used." },
        { "Lumen", "Use Lumen Reflections, which supports Screen / Software / Hardware Ray Tracing together and "
                   "integrates with Lumen Global Illumination for rough reflections and Global Illumination seen in "
                   "reflections.Dynamic reflection system that's supposed to provide better reflections.\nYou can read "
                   "what it does and how it works online." },
        { "SSR", "Default. Standalone Screen Space Reflections. Low cost, but limited by screen space information.\n" },
    };
}

std::vector<DropDownMenu::Option> AntiAliasingOptions()
{
    return { { "Game default", "Leaves the game's own choice alone." },
             { "Off", "Disable Anti-aliasing." },
             { "FXAA", "Fast Approximate Anti-Aliasing." },
             { "TAA", "Temporal Anti-Aliasing." },
             { "MSAA", "Multisample Anti-Aliasing. Only available on the desktop forward renderer." },
             { "TSR", "Temporal Super-Resolution." },
             { "FSR 4", "AMD FSR 4 in place of the game's FSR 2. Needs amd_fidelityfx_upscaler_dx12.dll from AMD's FSR SDK in "
                        "the TekkenOverlay folder; GPUs without FSR 4 get the newest FSR they support." } };
}

// Entries of the Anti Aliasing Method menu; 1..5 are r.AntiAliasingMethod 0..4.
constexpr int GameDefaultAA = 0, FirstMethodAA = 1, Fsr4AA = 6;

GraphicsSettings::GraphicsSettings(GameThread& gameThread, Gameplay& gameplay, Fsr4& fsr4)
    : m_giQualityMenu("##GlobalIlluminationQuality", QualityOptions(), 0, DropDownWidth),
      m_reflectionQualityMenu("##ReflectionQuality", QualityOptions(), 0, DropDownWidth),
      m_giMethodMenu("##GlobalIlluminationMethod", GlobalIlluminationOptions(), 2, DropDownWidth),
      m_reflectionMethodMenu("##ReflectionMethod", ReflectionOptions(), 2, DropDownWidth),
      m_aaMethodMenu("##AntiAliasingMethod", AntiAliasingOptions(), GameDefaultAA, DropDownWidth), m_gameThread(gameThread),
      m_fsr4(fsr4), m_hudHider(gameplay)
{
    // Most of these reset when a map loads, so everything is re-applied at fight start.
    gameplay.FightStart.Connect([this] { ApplyAll(); });
}

void GraphicsSettings::Load(const YAML::Node& section)
{
    m_globalIlluminationQuality = Get(section, "WantedGlobalIlluminationQuality", 0);
    m_reflectionQuality = Get(section, "WantedReflectionQuality", 0);
    m_globalIlluminationMethod = Get(section, "WantedGlobalIlluminationMethod", 2);
    m_reflectionMethod = Get(section, "WantedReflectionMethod", 2);
    m_aaMethod = Get(section, "WantedAAMethod", 2);
    m_gameDefaultAA = Get(section, "UseGameAA", !(section && section["WantedAAMethod"])); // older files chose a method
    if (YAML::Node color = section ? section["WantedLightColor"] : YAML::Node())
        m_lightColor = { Get(color, "R", 1.0f), Get(color, "G", 1.0f), Get(color, "B", 1.0f), Get(color, "A", 1.0f) };
    m_consoleConfig = Get(section, "LastAppliedConfig", std::string());
    m_disablePostProcessingVolumes = Get(section, "ShouldDisablePostProcessingVolumes", false);
    m_disableBakedInLighting = Get(section, "ShouldDisableBakedInLighting", false);
    m_disableUpscaling = Get(section, "ShouldDisableUpscaling", false);
    m_disableCharacterLights = Get(section, "ShouldDisableCharacterLights", false);
    m_applyCustomCharacterLightingColor = Get(section, "ShouldApplyCustomCharacterLightingColor", false);
    m_disableOtherLights = Get(section, "ShouldDisableOtherLights", false);
    m_oledFix = Get(section, "OLEDFix", true);
    m_hideHud = Get(section, "ShouldDisableHUD", false); // not in the original's settings
    m_hudHider.SetHidden(m_hideHud);
    m_consoleConfigInput = m_consoleConfig;
    m_giQualityMenu.SetSelected(m_globalIlluminationQuality);
    m_reflectionQualityMenu.SetSelected(m_reflectionQuality);
    m_giMethodMenu.SetSelected(m_globalIlluminationMethod);
    m_reflectionMethodMenu.SetSelected(m_reflectionMethod);
    SelectAntiAliasing();
}

void GraphicsSettings::Save(YAML::Node section) const
{
    section["WantedGlobalIlluminationQuality"] = m_globalIlluminationQuality;
    section["WantedReflectionQuality"] = m_reflectionQuality;
    section["WantedGlobalIlluminationMethod"] = m_globalIlluminationMethod;
    section["WantedReflectionMethod"] = m_reflectionMethod;
    section["WantedAAMethod"] = m_aaMethod;
    section["UseGameAA"] = m_gameDefaultAA;
    section["WantedLightColor"]["R"] = m_lightColor.R;
    section["WantedLightColor"]["G"] = m_lightColor.G;
    section["WantedLightColor"]["B"] = m_lightColor.B;
    section["WantedLightColor"]["A"] = m_lightColor.A;
    section["LastAppliedConfig"] = m_consoleConfig;
    section["ShouldDisablePostProcessingVolumes"] = m_disablePostProcessingVolumes;
    section["ShouldDisableBakedInLighting"] = m_disableBakedInLighting;
    section["ShouldDisableUpscaling"] = m_disableUpscaling;
    section["ShouldDisableCharacterLights"] = m_disableCharacterLights;
    section["ShouldApplyCustomCharacterLightingColor"] = m_applyCustomCharacterLightingColor;
    section["ShouldDisableOtherLights"] = m_disableOtherLights;
    section["OLEDFix"] = m_oledFix;
    section["ShouldDisableHUD"] = m_hideHud;
}

void GraphicsSettings::SelectAntiAliasing()
{
    m_aaMethodMenu.SetSelected(m_fsr4.Enabled() ? Fsr4AA : m_gameDefaultAA ? GameDefaultAA : FirstMethodAA + m_aaMethod);
}

void GraphicsSettings::ApplyAntiAliasing()
{
    if (!m_gameDefaultAA)
        m_gameThread.ExecuteConsoleCommand(L"r.AntiAliasingMethod =" + std::to_wstring(m_aaMethod));
    m_fsr4.Apply();
}

void GraphicsSettings::ApplyAll()
{
    m_gameThread.ExecuteConsoleCommand(L"sg.GlobalIlluminationQuality =" + std::to_wstring(m_globalIlluminationQuality));
    m_gameThread.ExecuteConsoleCommand(L"sg.ReflectionQuality =" + std::to_wstring(m_reflectionQuality));
    ApplyAntiAliasing();

    // Volumes may override the method; clear their override bits first (lambda_4 / lambda_5).
    const int giMethod = m_globalIlluminationMethod, reflectionMethod = m_reflectionMethod;
    m_gameThread.Run([giMethod, reflectionMethod] {
        for (void* volume : ObjectsOf("PostProcessVolume")) {
            Field<uint8_t>(volume, PPVOverrideGIMethod) &= ~0x10;
            Field<uint8_t>(volume, PPVOverrideReflectionMethod) &= ~0x04;
        }
        unreal::ExecuteConsoleCommand(L"r.DynamicGlobalIlluminationMethod =" + std::to_wstring(giMethod));
        unreal::ExecuteConsoleCommand(L"r.ReflectionMethod =" + std::to_wstring(reflectionMethod));
    });

    m_gameThread.ExecuteConsoleCommand(m_disableUpscaling ? L"r.Upscale.Quality =0" : L"r.Upscale.Quality =1");
    SetPostProcessingVolumesEnabled(!m_disablePostProcessingVolumes);
    SetCharacterLightsHidden(m_disableCharacterLights);
    if (m_applyCustomCharacterLightingColor)
        ApplyCharacterLightColor();
    if (m_disableOtherLights)
        SetOtherLightsVisible(false);
    ApplyConsoleConfig();
}

// "Custom Config": one console command per line (FUN_18001b320).
void GraphicsSettings::ApplyConsoleConfig()
{
    std::istringstream lines(m_consoleConfig);
    std::string line;
    while (std::getline(lines, line)) {
        if (!line.empty() && line.back() == '\r')
            line.pop_back();
        if (!line.empty())
            m_gameThread.ExecuteConsoleCommand(std::wstring(line.begin(), line.end()));
    }
}

void GraphicsSettings::SetPostProcessingVolumesEnabled(bool enabled)
{
    m_gameThread.Run([enabled] {
        for (void* volume : ObjectsOf("PostProcessVolume")) {
            uint8_t& flags = Field<uint8_t>(volume, PostProcessVolumeEnabled);
            flags = enabled ? (flags | 1) : (flags & ~1);
        }
    });
}

void GraphicsSettings::SetCharacterLightsHidden(bool hidden)
{
    m_gameThread.Run([hidden] {
        int controllers = 0, lights = 0;
        for (void* controller : ObjectsOf("BP_CharacterLightController_C")) {
            ++controllers;
            for (uintptr_t offset : CharacterLightComponents)
                if (void* light = Field<void*>(controller, offset)) {
                    unreal::SetHiddenInGame(light, hidden, true);
                    ++lights;
                }
        }
        LOG_F(INFO, "Character lights %s: %d controllers, %d lights", hidden ? "hidden" : "shown", controllers, lights);
    });
}

void GraphicsSettings::ApplyCharacterLightColor()
{
    m_gameThread.Run([color = m_lightColor] {
        for (void* controller : ObjectsOf("BP_CharacterLightController_C")) {
            auto& colors = Field<unreal::TArray<unreal::FLinearColor>>(controller, CharacterLightColors);
            if (colors.Data && IsReadable(colors.Data, colors.Num * sizeof(unreal::FLinearColor)))
                std::fill(colors.Data, colors.Data + colors.Num, color);
        }
    });
}

// lambda_9 / lambda_10: every LightComponent except the character-controller lights.
void GraphicsSettings::SetOtherLightsVisible(bool visible)
{
    m_gameThread.Run([this, visible] {
        if (visible) {
            for (void* light : m_hiddenLights)
                unreal::SetVisibility(light, true, false);
            m_hiddenLights.clear();
            return;
        }
        std::vector<void*> characterLights;
        for (void* controller : ObjectsOf("BP_CharacterLightController_C"))
            for (uintptr_t offset : CharacterLightComponents)
                characterLights.push_back(Field<void*>(controller, offset));
        for (void* light : ObjectsOf("LightComponent")) {
            if (std::find(characterLights.begin(), characterLights.end(), light) != characterLights.end())
                continue;
            unreal::SetVisibility(light, false, false);
            m_hiddenLights.push_back(light);
        }
    });
}

// 0x18006c8f0
void GraphicsSettings::DrawSettings()
{
    ImGui::Checkbox("Credits OLED Fix", &m_oledFix);
    HelpMarker("Starts to shift credits colors, so that credits don't get burned in on plasma, OLED and other types "
               "of displays where it's a problem.");

    ImGui::Text("Global Illumination Quality");
    if (m_giQualityMenu.Draw()) {
        m_globalIlluminationQuality = m_giQualityMenu.Selected();
        m_gameThread.ExecuteConsoleCommand(L"sg.GlobalIlluminationQuality =" + std::to_wstring(m_globalIlluminationQuality));
    }
    HelpMarker("Quality setting for the global illumination that the game doesn't let you alter normally.");

    ImGui::Text("Reflection Quality");
    if (m_reflectionQualityMenu.Draw()) {
        m_reflectionQuality = m_reflectionQualityMenu.Selected();
        m_gameThread.ExecuteConsoleCommand(L"sg.ReflectionQuality =" + std::to_wstring(m_reflectionQuality));
    }
    HelpMarker("Quality setting for the reflection that the game doesn't let you alter normally.");

    ImGui::Text("Global Illumination Method");
    if (m_giMethodMenu.Draw()) {
        m_globalIlluminationMethod = m_giMethodMenu.Selected();
        ApplyAll();
    }
    HelpMarker("Choose Global Illumination method.You need to have Global Illumination Quality set to High or Epic in "
               "order for this setting to work.");

    ImGui::Text("Reflection Method");
    if (m_reflectionMethodMenu.Draw()) {
        m_reflectionMethod = m_reflectionMethodMenu.Selected();
        ApplyAll();
    }
    HelpMarker("Choose Reflection method.You need to have Reflection Quality set to High or Epic in order for this "
               "setting to work.");

    ImGui::Text("Anti Aliasing Method");
    if (m_aaMethodMenu.Draw()) {
        const int choice = m_aaMethodMenu.Selected();
        m_gameDefaultAA = choice == GameDefaultAA;
        if (choice == Fsr4AA)
            m_aaMethod = 2; // the game only runs an upscaler with TAA or TSR
        else if (choice != GameDefaultAA)
            m_aaMethod = choice - FirstMethodAA;
        m_fsr4.SetEnabled(choice == Fsr4AA);
        ApplyAntiAliasing();
    }
    if (m_fsr4.Enabled())
        m_fsr4.DrawSettings();

    if (ImGui::Checkbox("Disable Upscaling", &m_disableUpscaling))
        m_gameThread.ExecuteConsoleCommand(m_disableUpscaling ? L"r.Upscale.Quality =0" : L"r.Upscale.Quality =1");
    HelpMarker("Disables upscaling to the set resolution and allows images to be rendered in a lower than the set "
               "resolution.");
    ImGui::Checkbox("Disable Baked-in Lighting", &m_disableBakedInLighting);
    HelpMarker("Disables baked-in light maps. Supposed to be used when Lumen is enabled. Gets activated when new map "
               "is loaded.");
    if (ImGui::Checkbox("Disable Character Lights", &m_disableCharacterLights))
        SetCharacterLightsHidden(m_disableCharacterLights);
    HelpMarker("Disables lights that only affect characters.");
    if (ImGui::Checkbox("Disable Other Lights", &m_disableOtherLights))
        SetOtherLightsVisible(!m_disableOtherLights);
    HelpMarker("Disables all other lights(doesn't disable character lights).");
    if (ImGui::Checkbox("Hide All HUD Elements", &m_hideHud))
        m_hudHider.SetHidden(m_hideHud);
    HelpMarker("Hides the game's HUD: health bars, timer, round counter, names, gauges, ROUND/FIGHT/KO banners, "
               "button prompts, and practice and replay overlays, during fights (from a second after a fight "
               "starts). Menus and loading screens are left alone.");
    if (ImGui::Checkbox("Custom Character Lighting Color", &m_applyCustomCharacterLightingColor)
        && m_applyCustomCharacterLightingColor)
        ApplyCharacterLightColor();
    HelpMarker("Choose the color for lighting that only affects characters");

    {
        DisabledScope disabled(!m_applyCustomCharacterLightingColor);
        ImGui::Text("Character Lighting Color:");
        ImGui::SetNextItemWidth(ImGui::GetFontSize() * 16.0f);
        if (ImGui::ColorEdit4("##CharacterLightingColor", &m_lightColor.R, 0) && m_applyCustomCharacterLightingColor)
            ApplyCharacterLightColor();
    }
}

// 0x18006c8f0
void GraphicsSettings::DrawCustomConfig()
{
    BeginGroupPanel("Custom Config", "A list of console commands you'd like to be applied at match start.");
    ImGui::Text("ConsoleCommands");
    // Fill the space above the buttons, but never below 128 px.
    const ImGuiStyle& style = ImGui::GetStyle();
    const float reserved = style.FramePadding.y * 2.0f + ImGui::CalcTextSize("Save").y
                           + (ImGui::GetFrameHeight() - ImGui::GetFrameHeight() * 0.5f) - style.ItemSpacing.y;
    const float height = ImGui::GetContentRegionAvail().y - reserved < 128.0f ? 128.0f : -reserved;
    char buffer[8192];
    snprintf(buffer, sizeof(buffer), "%s", m_consoleConfigInput.c_str());
    if (ImGui::InputTextMultiline("##ConsoleCommands", buffer, sizeof(buffer), ImVec2(-FLT_MIN, height)))
        m_consoleConfigInput = buffer;
    if (ImGui::Button("Apply")) {
        m_consoleConfig = m_consoleConfigInput;
        ApplyConsoleConfig();
    }
    EndGroupPanel();
}

} // namespace overlay
