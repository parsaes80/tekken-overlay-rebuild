// DisplaySettings, PerformanceStages, EngineFlags.

#include <imgui.h>

#include <algorithm>
#include <cctype>
#include <cfloat>
#include <cstring>
#include <sstream>

#include "BusinessLayer/Mods.h"
#include "BusinessLayer/SettingsManager.h"
#include "Common/Diagnostics.h"
#include "Common/Log.h"
#include "DataAccess/Memory.h"
#include "View/Widgets.h"

namespace Tekken8Overlay::BusinessLayer {

using TekkenOverlayCommon::BusinessLayer::Get;
using TekkenOverlayCommon::DataAccess::IsReadable;
using TekkenOverlayCommon::View::DisabledScope;
using TekkenOverlayCommon::View::DropDownMenu;
using TekkenOverlayCommon::View::HelpMarker;
using T8SDK::Field;
namespace Diag = TekkenOverlayCommon::Diagnostics;

namespace {

// Byte offsets recovered from the DisplaySettings lambdas (features report section 7).
constexpr uintptr_t PostProcessVolumeEnabled = 0x9CC;   // bit 0 (bEnabled)
constexpr uintptr_t PPVOverrideReflectionMethod = 0x2F9; // bit 0x04
constexpr uintptr_t PPVOverrideGIMethod = 0x2FD;         // bit 0x10
constexpr uintptr_t CharacterLightComponents[] = { 0x2A0, 0x2A8, 0x2B0 };
constexpr uintptr_t CharacterLightColors = 0x358; // TArray<FLinearColor>
constexpr uintptr_t SkeletalMeshClothFlags = 0xAAA;  // |= 4

std::vector<void*> ObjectsOf(const char* className)
{
    return T8SDK::GetAllObjectsOfClass(T8SDK::FindClass(className));
}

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
    return { { "Off", "Disable Anti-aliasing." },
             { "FXAA", "Fast Approximate Anti-Aliasing." },
             { "TAA", "Temporal Anti-Aliasing." },
             { "MSAA", "Multisample Anti-Aliasing. Only available on the desktop forward renderer." },
             { "TSR", "Temporal Super-Resolution." } };
}

constexpr float DropDownWidth = 16.0f; // DAT_180171878 = FontSize * 16

} // namespace

// ---------------------------------------------------------------------------------------------
// DisplaySettings

DisplaySettings::DisplaySettings(UnrealEngineGateway& engine, TekkenGateway& tekken)
    : m_giQualityMenu("##GlobalIlluminationQuality", QualityOptions(), 0, DropDownWidth),
      m_reflectionQualityMenu("##ReflectionQuality", QualityOptions(), 0, DropDownWidth),
      m_giMethodMenu("##GlobalIlluminationMethod", GlobalIlluminationOptions(), 2, DropDownWidth),
      m_reflectionMethodMenu("##ReflectionMethod", ReflectionOptions(), 2, DropDownWidth),
      m_aaMethodMenu("##AntiAliasingMethod", AntiAliasingOptions(), 2, DropDownWidth), m_engine(engine)
{
    // Most of these reset when a map loads, so everything is re-applied at fight start.
    tekken.FightStart.Connect([this] { ApplyAll(); });
    engine.PostTick.Connect([this] { UpdateHud(); });
}

void DisplaySettings::Load(const YAML::Node& section)
{
    m_globalIlluminationQuality = Get(section, "WantedGlobalIlluminationQuality", 0);
    m_reflectionQuality = Get(section, "WantedReflectionQuality", 0);
    m_globalIlluminationMethod = Get(section, "WantedGlobalIlluminationMethod", 2);
    m_reflectionMethod = Get(section, "WantedReflectionMethod", 2);
    m_aaMethod = Get(section, "WantedAAMethod", 2);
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
    m_disableHud = Get(section, "ShouldDisableHUD", false); // rebuild-only key
    m_hudWanted = m_disableHud;
    m_consoleConfigInput = m_consoleConfig;
    m_giQualityMenu.SetSelected(m_globalIlluminationQuality);
    m_reflectionQualityMenu.SetSelected(m_reflectionQuality);
    m_giMethodMenu.SetSelected(m_globalIlluminationMethod);
    m_reflectionMethodMenu.SetSelected(m_reflectionMethod);
    m_aaMethodMenu.SetSelected(m_aaMethod);
}

void DisplaySettings::Save(YAML::Node section) const
{
    section["WantedGlobalIlluminationQuality"] = m_globalIlluminationQuality;
    section["WantedReflectionQuality"] = m_reflectionQuality;
    section["WantedGlobalIlluminationMethod"] = m_globalIlluminationMethod;
    section["WantedReflectionMethod"] = m_reflectionMethod;
    section["WantedAAMethod"] = m_aaMethod;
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
    section["ShouldDisableHUD"] = m_disableHud;
}

void DisplaySettings::ApplyAll()
{
    m_engine.ExecuteConsoleCommand(L"sg.GlobalIlluminationQuality =" + std::to_wstring(m_globalIlluminationQuality));
    m_engine.ExecuteConsoleCommand(L"sg.ReflectionQuality =" + std::to_wstring(m_reflectionQuality));
    m_engine.ExecuteConsoleCommand(L"r.AntiAliasingMethod =" + std::to_wstring(m_aaMethod));

    // Volumes may override the method; clear their override bits first (lambda_4 / lambda_5).
    const int giMethod = m_globalIlluminationMethod, reflectionMethod = m_reflectionMethod;
    m_engine.ExecuteOnGameThread([giMethod, reflectionMethod] {
        for (void* volume : ObjectsOf("PostProcessVolume")) {
            Field<uint8_t>(volume, PPVOverrideGIMethod) &= ~0x10;
            Field<uint8_t>(volume, PPVOverrideReflectionMethod) &= ~0x04;
        }
        T8SDK::ExecuteConsoleCommand(L"r.DynamicGlobalIlluminationMethod =" + std::to_wstring(giMethod));
        T8SDK::ExecuteConsoleCommand(L"r.ReflectionMethod =" + std::to_wstring(reflectionMethod));
    });

    m_engine.ExecuteConsoleCommand(m_disableUpscaling ? L"r.Upscale.Quality =0" : L"r.Upscale.Quality =1");
    SetPostProcessingVolumesEnabled(!m_disablePostProcessingVolumes);
    SetCharacterLightsHidden(m_disableCharacterLights);
    if (m_applyCustomCharacterLightingColor)
        ApplyCharacterLightColor();
    if (m_disableOtherLights)
        SetOtherLightsVisible(false);
    ApplyConsoleConfig();
}

// "Custom Config": one console command per line (FUN_18001b320).
void DisplaySettings::ApplyConsoleConfig()
{
    std::istringstream lines(m_consoleConfig);
    std::string line;
    while (std::getline(lines, line)) {
        if (!line.empty() && line.back() == '\r')
            line.pop_back();
        if (!line.empty())
            m_engine.ExecuteConsoleCommand(std::wstring(line.begin(), line.end()));
    }
}

void DisplaySettings::SetPostProcessingVolumesEnabled(bool enabled)
{
    m_engine.ExecuteOnGameThread([enabled] {
        for (void* volume : ObjectsOf("PostProcessVolume")) {
            uint8_t& flags = Field<uint8_t>(volume, PostProcessVolumeEnabled);
            flags = enabled ? (flags | 1) : (flags & ~1);
        }
    });
}

// "Hide Button Prompts" (not in the original overlay): hides the button prompts. A UUserWidget counts as one
// when its class or any parent class has one of PromptClassWords in its name. That covers the native
// PolarisUMGButtonHelp / PolarisUMGControlGuide and their Blueprint subclasses (whatever those are
// named), WBP_UI_HUD_ControlGuide_C in fights and WBP_UI_Guide_ButtonList_C / _Button_C in menus.
//
// Finding them: a slice of GObjects is read every tick (memory reads only, no engine calls), so a
// full pass takes well under a second and costs a few tens of microseconds per tick. Found widgets
// are kept by GObjects slot and checked every tick before use (a destroyed widget frees its slot).
// Every tick each live prompt that is showing is set Hidden, because the game re-shows them.
// Unticking restores what we replaced. (WidgetBlueprintLibrary::GetAllWidgetsOfClass was tried
// first; its out-array came back invalid and crashed the game.)
namespace {
constexpr uint32_t PromptScanSlice = 4096;
constexpr const char* PromptClassWords[] = { "buttonhelp", "controlguide", "guide_button" };

bool IsChildOf(const T8SDK::UClass* cls, const T8SDK::UClass* base)
{
    for (; cls; cls = Field<T8SDK::UClass*>(cls, T8SDK::Offsets::SuperStruct))
        if (cls == base)
            return true;
    return false;
}

bool Alive(T8SDK::UObject* object, uint32_t index)
{
    return T8SDK::ObjectAt(index) == object;
}
} // namespace

void DisplaySettings::ScanForButtonPrompts()
{
    T8SDK::UClass* userWidget = T8SDK::FindClass("UserWidget");
    const uint32_t count = T8SDK::ObjectCount();
    if (!userWidget || count == 0)
        return;
    T8SDK::UClass* lastClass = nullptr;
    bool lastMatch = false;
    for (uint32_t n = 0; n < PromptScanSlice; ++n) {
        const uint32_t index = m_scanCursor;
        m_scanCursor = m_scanCursor + 1 < count ? m_scanCursor + 1 : 0;
        if (m_scanCursor == 0 && Diag::IsEnabled()) { // a full pass is done
            int hidden = 0;
            for (const PromptWidget& w : m_promptWidgets)
                hidden += w.Ours;
            LOG_F(INFO, "[fps-diag] button prompt scan: %u objects, %zu prompt widgets tracked, %d hidden by us",
                  count, m_promptWidgets.size(), hidden);
        }
        T8SDK::UObject* object = T8SDK::ObjectAt(index);
        if (!object)
            continue;
        auto* cls = Field<T8SDK::UClass*>(object, T8SDK::Offsets::ClassPrivate);
        if (cls != lastClass) {
            lastClass = cls;
            auto [it, isNew] = m_promptClasses.try_emplace(cls, false);
            if (isNew && IsChildOf(cls, userWidget)) {
                // The class or any parent up to UserWidget.
                for (auto* c = cls; c && c != userWidget && !it->second;
                     c = Field<T8SDK::UClass*>(c, T8SDK::Offsets::SuperStruct)) {
                    std::string name = T8SDK::GetName(c);
                    for (char& ch : name)
                        ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
                    for (const char* word : PromptClassWords)
                        it->second = it->second || name.find(word) != std::string::npos;
                }
                if (Diag::IsEnabled())
                    LOG_F(INFO, "[fps-diag] widget class %s%s", T8SDK::GetName(cls).c_str(),
                          it->second ? " (button prompt)" : "");
            }
            lastMatch = it->second;
        }
        if (!lastMatch || (Field<uint32_t>(object, T8SDK::Offsets::ObjectFlags) & 0x10 /*RF_ClassDefaultObject*/))
            continue;
        if (std::none_of(m_promptWidgets.begin(), m_promptWidgets.end(),
                         [&](const PromptWidget& w) { return w.Object == object && w.Index == index; }))
            m_promptWidgets.push_back({ object, index, T8SDK::ESlateVisibility::Visible, false });
    }
}

void DisplaySettings::UpdateHud()
{
    using T8SDK::ESlateVisibility;
    const bool wanted = m_hudWanted.load(std::memory_order_relaxed);
    if (!wanted && !m_hudHidden)
        return;
    Diag::ScopedCost cost(Diag::Cost::Hud);

    if (!wanted) { // turning off: put back what we changed
        int restored = 0;
        for (const PromptWidget& w : m_promptWidgets)
            if (w.Ours && Alive(w.Object, w.Index) && T8SDK::GetWidgetVisibility(w.Object) == ESlateVisibility::Hidden) {
                T8SDK::SetWidgetVisibility(w.Object, w.Original);
                ++restored;
            }
        LOG_F(INFO, "Button prompts shown again: restored %d widgets", restored);
        m_promptWidgets.clear();
        m_promptClasses.clear(); // classes can unload; start fresh next time
        m_hudHidden = false;
        return;
    }
    if (!m_hudHidden) {
        m_hudHidden = true;
        m_scanCursor = 0;
        LOG_F(INFO, "Hiding button prompts");
    }

    ScanForButtonPrompts();
    std::erase_if(m_promptWidgets, [](const PromptWidget& w) { return !Alive(w.Object, w.Index); });
    for (PromptWidget& w : m_promptWidgets) {
        const ESlateVisibility visibility = T8SDK::GetWidgetVisibility(w.Object);
        // Collapsed/Hidden already draw nothing; leave the game's own choice alone.
        if (visibility == ESlateVisibility::Collapsed || visibility == ESlateVisibility::Hidden)
            continue;
        if (!w.Ours)
            LOG_F(INFO, "Hiding button prompt %s", T8SDK::GetName(Field<T8SDK::UClass*>(w.Object, T8SDK::Offsets::ClassPrivate)).c_str());
        w.Original = visibility;
        w.Ours = true;
        T8SDK::SetWidgetVisibility(w.Object, ESlateVisibility::Hidden);
    }
}

void DisplaySettings::SetCharacterLightsHidden(bool hidden)
{
    m_engine.ExecuteOnGameThread([hidden] {
        int controllers = 0, lights = 0;
        for (void* controller : ObjectsOf("BP_CharacterLightController_C")) {
            ++controllers;
            for (uintptr_t offset : CharacterLightComponents)
                if (void* light = Field<void*>(controller, offset)) {
                    T8SDK::SetHiddenInGame(light, hidden, true);
                    ++lights;
                }
        }
        LOG_F(INFO, "Character lights %s: %d controllers, %d lights", hidden ? "hidden" : "shown", controllers, lights);
    });
}

void DisplaySettings::ApplyCharacterLightColor()
{
    m_engine.ExecuteOnGameThread([color = m_lightColor] {
        for (void* controller : ObjectsOf("BP_CharacterLightController_C")) {
            auto& colors = Field<T8SDK::TArray<T8SDK::FLinearColor>>(controller, CharacterLightColors);
            if (colors.Data && IsReadable(colors.Data, colors.Num * sizeof(T8SDK::FLinearColor)))
                std::fill(colors.Data, colors.Data + colors.Num, color);
        }
    });
}

// lambda_9 / lambda_10: every LightComponent except the character-controller lights.
void DisplaySettings::SetOtherLightsVisible(bool visible)
{
    m_engine.ExecuteOnGameThread([this, visible] {
        if (visible) {
            for (void* light : m_hiddenLights)
                T8SDK::SetVisibility(light, true, false);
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
            T8SDK::SetVisibility(light, false, false);
            m_hiddenLights.push_back(light);
        }
    });
}

// DisplaySettingsView (0x18006c8f0), the part inside the outer "Display Settings" panel after the
// nested FPS / FOV / Font Size panels.
void DisplaySettings::DrawSettings()
{
    ImGui::Checkbox("Credits OLED Fix", &m_oledFix);
    HelpMarker("Starts to shift credits colors, so that credits don't get burned in on plasma, OLED and other types "
               "of displays where it's a problem.");

    ImGui::Text("Global Illumination Quality");
    if (m_giQualityMenu.Draw()) {
        m_globalIlluminationQuality = m_giQualityMenu.Selected();
        m_engine.ExecuteConsoleCommand(L"sg.GlobalIlluminationQuality =" + std::to_wstring(m_globalIlluminationQuality));
    }
    HelpMarker("Quality setting for the global illumination that the game doesn't let you alter normally.");

    ImGui::Text("Reflection Quality");
    if (m_reflectionQualityMenu.Draw()) {
        m_reflectionQuality = m_reflectionQualityMenu.Selected();
        m_engine.ExecuteConsoleCommand(L"sg.ReflectionQuality =" + std::to_wstring(m_reflectionQuality));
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
        m_aaMethod = m_aaMethodMenu.Selected();
        m_engine.ExecuteConsoleCommand(L"r.AntiAliasingMethod =" + std::to_wstring(m_aaMethod));
    }

    if (ImGui::Checkbox("Disable Upscaling", &m_disableUpscaling))
        m_engine.ExecuteConsoleCommand(m_disableUpscaling ? L"r.Upscale.Quality =0" : L"r.Upscale.Quality =1");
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
    if (ImGui::Checkbox("Hide Button Prompts", &m_disableHud))
        m_hudWanted = m_disableHud;
    HelpMarker("Hides the button icons and text shown at the bottom of the screen.");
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

// The "Custom Config" panel: a "ConsoleCommands" label, a multiline box at least 128 px tall
// that fills the remaining height above the Save button, and an Apply button.
void DisplaySettings::DrawCustomConfig()
{
    TekkenOverlayCommon::View::BeginGroupPanel("Custom Config",
                                               "A list of console commands you'd like to be applied at match start.");
    ImGui::Text("ConsoleCommands");
    // 0x18006cc..: reserve the Apply button (FramePadding.y * 2 + text height) plus half a frame,
    // minus item spacing; fill the rest of the visible area with the box, but never below 128 px.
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
    TekkenOverlayCommon::View::EndGroupPanel();
}

// ---------------------------------------------------------------------------------------------
// PerformanceStages (gateway lambdas 0x180031b80..0x1800324a0)

PerformanceStages::PerformanceStages(UnrealEngineGateway& engine, TekkenGateway& tekken, void* staticLoadObject)
    : m_engine(engine), m_staticLoadObject(staticLoadObject)
{
    tekken.FightStart.Connect([this] { ApplyAtFightStart(); });
}

void PerformanceStages::Load(const YAML::Node& section)
{
    m_simplifiedStage = Get(section, "ShouldCreateSimplifiedStage", false);
    m_defaultMaterials = Get(section, "ShouldReplaceAllMaterialsWithDefaultMaterial", false);
    m_disableAllLights = Get(section, "ShouldDisableAllLights", false);
    m_disableClothPhysics = Get(section, "ShouldDisableClothPhysics", false);
    m_disableEffects = Get(section, "ShouldDisableEffects", false);
    m_disableCameraShakes = Get(section, "ShouldDisableCameraShakes", false);
}

void PerformanceStages::Save(YAML::Node section) const
{
    section["ShouldCreateSimplifiedStage"] = m_simplifiedStage;
    section["ShouldReplaceAllMaterialsWithDefaultMaterial"] = m_defaultMaterials;
    section["ShouldDisableAllLights"] = m_disableAllLights;
    section["ShouldDisableClothPhysics"] = m_disableClothPhysics;
    section["ShouldDisableEffects"] = m_disableEffects;
    section["ShouldDisableCameraShakes"] = m_disableCameraShakes;
}

void PerformanceStages::ApplyAtFightStart()
{
    auto destroyAll = [](const char* className) {
        for (void* actor : ObjectsOf(className))
            if (IsReadable(actor, 0x298) && (Field<uint8_t>(actor, 0xB) & 0x30) == 0)
                T8SDK::DestroyActor(actor);
    };

    if (m_disableEffects)
        m_engine.ExecuteOnGameThread([destroyAll] { destroyAll("PolarisEffectManager"); });
    if (m_disableCameraShakes)
        m_engine.ExecuteOnGameThread([destroyAll] { destroyAll("PolarisDramaManager"); });

    if (m_defaultMaterials && m_staticLoadObject)
        m_engine.ExecuteOnGameThread([load = m_staticLoadObject] {
            using StaticLoadObjectFn = void* (*)(void* cls, void* outer, const wchar_t* name, const wchar_t* file,
                                                 uint32_t flags, void* sandbox, bool reconcile, void* context);
            void* material = reinterpret_cast<StaticLoadObjectFn>(load)(
                T8SDK::FindClass("Material"), nullptr, L"/Engine/EngineMaterials/DefaultMaterial.DefaultMaterial",
                nullptr, 0, nullptr, true, nullptr);
            if (!material)
                return;
            for (void* mesh : ObjectsOf("MeshComponent"))
                for (int i = 0, n = T8SDK::GetNumMaterials(mesh); i < n; ++i)
                    T8SDK::SetMaterial(mesh, i, material);
        });

    if (m_disableAllLights)
        m_engine.ExecuteOnGameThread([] {
            for (void* light : ObjectsOf("LightComponent"))
                T8SDK::SetVisibility(light, false, true);
        });

    if (m_disableClothPhysics)
        m_engine.ExecuteOnGameThread([] {
            for (void* mesh : ObjectsOf("SkeletalMeshComponent")) {
                Field<uint8_t>(mesh, SkeletalMeshClothFlags) |= 4;
                T8SDK::SuspendClothingSimulation(mesh);
                T8SDK::SetAllBodiesSimulatePhysics(mesh, false);
            }
        });

    if (m_simplifiedStage)
        LOG_F(WARNING, "Simplified stages are not reconstructed (geometry tables were not recovered).");
}

// PerformanceStagesSettingsView (0x18007bc20): the original only shows these three options; the
// lights / cloth / camera-shake switches exist in the settings file but have no checkbox.
void PerformanceStages::DrawSettings()
{
    {
        DisabledScope notRebuilt(true); // the per-stage geometry tables were not recovered
        ImGui::Checkbox("Simplified Stages", &m_simplifiedStage);
    }
    HelpMarker("Removes unnecessary objects from the level. Can help to increase FPS and reduce frame drops.\nAt the "
               "moment only some stages are supported. In the near future support for other stages will be added\n"
               "(Not available in this rebuild.)");
    ImGui::Checkbox("Replace All Materials With Default Material", &m_defaultMaterials);
    HelpMarker("Replaces all materials in the world with the default materials. Can help to increase FPS and reduce "
               "frame drops.");
    ImGui::Checkbox("Disable Effects", &m_disableEffects);
    HelpMarker("Removes effects from hits. Can help to increase FPS and reduce frame drops. Quick select stops working "
               "in T8 with this option enabled.");
}

// ---------------------------------------------------------------------------------------------
// EngineFlags: settings keys in bit order (3 x 32-bit words of FEngineShowFlags)

namespace {
const char* const ShowFlagNames[EngineFlags::FlagCount] = {
    // word 0
    "PostProcessing", "Bloom", "LocalExposure", "AntiAliasing", "TemporalAA", "AmbientCubemap", "EyeAdaptation",
    "GlobalIllumination", "Vignette", "AmbientOcclusion", "Decals", "OnScreenDebug", "VisualizeNanite",
    "VisualizeLumen", "VisualizeSubstrate", "VisualizeGroom", "VisualizeVirtualShadowMap", "PointLights",
    "SpotLights", "RectLights", "DepthOfField", "MotionBlur", "CameraInterpolation", "ToneCurve",
    "SeparateTranslucency", "ScreenPercentage", "ReflectionEnvironment", "Specular", "ScreenSpaceReflections",
    "LumenReflections", "ContactShadows", "RayTracedDistanceFieldShadows",
    // word 1
    "CapsuleShadows", "VolumetricLightmap", "IndirectLightingCache", "TexturedLightProfiles", "LightFunctions",
    "NaniteMeshes", "InstancedStaticMeshes", "InstancedFoliage", "InstancedGrass", "DynamicShadows", "Particles",
    "SkeletalMeshes", "Translucency", "LOD", "Lighting", "DeferredLighting", "StaticMeshes", "Landscape", "Fog",
    "Game", "BSP", "LightShafts", "Atmosphere", "TextRender", "Rendering", "HMDDistortion", "StereoRendering",
    "DistanceCulledPrimitives", "SkyLighting", "Paper2DSprites", "ScreenSpaceAO", "DistanceFieldAO",
    // word 2
    "LumenGlobalIllumination", "VolumetricFog", "WidgetComponents", "MediaPlanes", "PathTracing",
    "VisualizeCalibrationColor", "VisualizeCalibrationGrayscale", "VisualizeCalibrationCustom", "LumenScreenTraces",
    "LumenDetailTraces", "LumenGlobalTraces", "LumenFarFieldTraces", "LumenSecondaryBounces",
    "LumenShortRangeAmbientOcclusion", "ShaderPrint"
};
// View-mode options from the static list at 0x18016e498: { EViewModeIndex, name, tooltip }.
constexpr int ViewModeValues[] = { 2 /*VMI_Unlit*/, 3 /*VMI_Lit*/ };
std::vector<DropDownMenu::Option> ViewModeOptions()
{
    return { { "Unlit", "Unlit." }, { "Lit", "Lit." } };
}
int ViewModeToMenuIndex(int viewMode)
{
    return viewMode == ViewModeValues[0] ? 0 : 1;
}

// EngineFlagsView (0x18001f3d0): the checkboxes, in two side-by-side columns. Flags missing here
// (GlobalIllumination, AmbientOcclusion, Translucency, LOD, Lighting, StaticMeshes, Fog, Game,
// BSP, Rendering, HMDDistortion, StereoRendering) are saved and applied but have no checkbox.
const char* const ColumnOne[] = { "PostProcessing", "Bloom", "LocalExposure", "AntiAliasing", "TemporalAA",
    "AmbientCubemap", "EyeAdaptation", "Vignette", "Decals", "OnScreenDebug", "VisualizeNanite", "VisualizeLumen",
    "VisualizeSubstrate", "VisualizeGroom", "VisualizeVirtualShadowMap", "PointLights", "SpotLights", "RectLights",
    "DepthOfField", "MotionBlur", "CameraInterpolation", "ToneCurve", "SeparateTranslucency", "ScreenPercentage",
    "ReflectionEnvironment", "Specular", "ScreenSpaceReflections", "LumenReflections", "ContactShadows",
    "RayTracedDistanceFieldShadows", "CapsuleShadows", "VolumetricLightmap", "IndirectLightingCache",
    "TexturedLightProfiles", "LightFunctions", "NaniteMeshes" };
const char* const ColumnTwo[] = { "InstancedStaticMeshes", "InstancedFoliage", "InstancedGrass", "DynamicShadows",
    "Particles", "SkeletalMeshes", "DeferredLighting", "Landscape", "LightShafts", "Atmosphere", "TextRender",
    "DistanceCulledPrimitives", "SkyLighting", "Paper2DSprites", "ScreenSpaceAO", "DistanceFieldAO",
    "LumenGlobalIllumination", "VolumetricFog", "WidgetComponents", "MediaPlanes", "PathTracing",
    "VisualizeCalibrationColor", "VisualizeCalibrationGrayscale", "VisualizeCalibrationCustom", "LumenScreenTraces",
    "LumenDetailTraces", "LumenGlobalTraces", "LumenFarFieldTraces", "LumenSecondaryBounces",
    "LumenShortRangeAmbientOcclusion", "ShaderPrint" };

int FlagIndex(const char* name)
{
    for (int i = 0; i < EngineFlags::FlagCount; ++i)
        if (ShowFlagNames[i] && std::strcmp(ShowFlagNames[i], name) == 0)
            return i;
    return -1;
}
} // namespace

EngineFlags::EngineFlags(UnrealEngineGateway& engine, void* applyViewMode, int64_t viewModeIndexOffset,
                         int64_t engineShowFlagsOffset)
    : m_engine(engine), m_applyViewMode(applyViewMode), m_viewModeIndexOffset(viewModeIndexOffset),
      m_engineShowFlagsOffset(engineShowFlagsOffset),
      m_viewModeMenu("##ViewModes", ViewModeOptions(), 1, DropDownWidth, "View Modes")
{
    engine.PostTick.Connect([this] {
        // Show flags are applied once the viewport exists, then kept as the user sets them.
        static bool applied = false;
        if (!applied && ShowFlags()) {
            applied = true;
            ApplyAll();
        }
    });
}

uint32_t* EngineFlags::ShowFlags() const
{
    void* viewport = T8SDK::GetGameViewport();
    if (!viewport || m_engineShowFlagsOffset <= 0 || !IsReadable(viewport, m_engineShowFlagsOffset + 12))
        return nullptr;
    return &Field<uint32_t>(viewport, m_engineShowFlagsOffset);
}

void EngineFlags::Load(const YAML::Node& section)
{
    m_viewModeIndex = Get(section, "ViewModeIndex", 3);
    m_viewModeMenu.SetSelected(ViewModeToMenuIndex(m_viewModeIndex));
    for (int i = 0; i < FlagCount; ++i) {
        m_loaded[i] = ShowFlagNames[i] && section && section[ShowFlagNames[i]];
        m_flags[i] = ShowFlagNames[i] ? Get(section, ShowFlagNames[i], true) : true;
    }
}

void EngineFlags::Save(YAML::Node section) const
{
    section["ViewModeIndex"] = m_viewModeIndex;
    for (int i = 0; i < FlagCount; ++i)
        if (ShowFlagNames[i])
            section[ShowFlagNames[i]] = m_flags[i];
}

void EngineFlags::ApplyAll()
{
    m_engine.ExecuteOnGameThread([this] {
        uint32_t* flags = ShowFlags();
        if (!flags)
            return;
        if (m_applyViewMode && m_viewModeIndexOffset > 0) {
            using ApplyViewModeFn = void (*)(int viewMode, bool perspective, uint32_t* showFlags);
            reinterpret_cast<ApplyViewModeFn>(m_applyViewMode)(m_viewModeIndex, true, flags);
            Field<int>(T8SDK::GetGameViewport(), m_viewModeIndexOffset) = m_viewModeIndex;
        }
        for (int i = 0; i < FlagCount; ++i)
            if (m_loaded[i]) {
                uint32_t& word = flags[i / 32];
                word = (word & ~(1u << (i % 32))) | (uint32_t(m_flags[i]) << (i % 32));
            }
    });
}

void EngineFlags::DrawSettings()
{
    uint32_t* flags = ShowFlags();
    DisabledScope unavailable(!flags);
    if (m_viewModeMenu.Draw()) {
        m_viewModeIndex = ViewModeValues[m_viewModeMenu.Selected()];
        ApplyAll();
    }

    auto checkbox = [&](const char* name) {
        const int i = FlagIndex(name);
        if (i < 0)
            return;
        bool value = flags ? ((flags[i / 32] >> (i % 32)) & 1) : m_flags[i];
        if (ImGui::Checkbox(name, &value)) {
            m_flags[i] = value;
            m_loaded[i] = true;
            if (flags)
                flags[i / 32] = (flags[i / 32] & ~(1u << (i % 32))) | (uint32_t(value) << (i % 32));
        }
    };
    ImGui::BeginGroup();
    for (const char* name : ColumnOne)
        checkbox(name);
    ImGui::EndGroup();
    ImGui::SameLine();
    ImGui::BeginGroup();
    for (const char* name : ColumnTwo)
        checkbox(name);
    ImGui::EndGroup();

    if (ImGui::Button("Restore To Defaults")) { // FUN_18001f270
        m_viewModeIndex = 3;
        m_viewModeMenu.SetSelected(ViewModeToMenuIndex(3));
        m_flags.fill(true);
        ApplyAll();
    }
}

} // namespace Tekken8Overlay::BusinessLayer
