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
      m_aaMethodMenu("##AntiAliasingMethod", AntiAliasingOptions(), 2, DropDownWidth), m_engine(engine), m_tekken(tekken)
{
    // Most of these reset when a map loads, so everything is re-applied at fight start.
    tekken.FightStart.Connect([this] {
        ApplyAll();
        m_inFight = true; // same game thread as UpdateHud
        m_fightStart = std::chrono::steady_clock::now();
    });
    // Every rendered frame on the game thread, also while the game is paused (the GameMode tick may not run).
    tekken.Frame.Connect([this](double) { UpdateHud(); });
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

// "Hide All HUD Elements" (not in the original overlay). Tekken's HUD is UMG: the fight HUD
// (WBP_UI_HUD_* on native PolarisUMGHud*: health, timer, round counter, names, gauges), the
// ROUND/FIGHT/KO banners (WBP_UI_GameMessage_*), button prompts (PolarisUMGButtonHelp /
// PolarisUMGControlGuide and their Blueprint subclasses), practice overlays and replay info.
// A UUserWidget is HUD when its class or a parent class name contains one of HudClassWords, and
// none of the chain contains one of NotHudWords (menus, options, dialogs, the scene fader stay).
//
// Finding them: a slice of GObjects is read every tick (memory reads only, no engine calls), so a
// full pass (~150k objects) takes well under a second. A widget whose Outer chain already contains
// a HUD widget is a designer-placed child of it and is not tracked: hiding the outer one hides it,
// which keeps the per-tick work to the top-level HUD widgets. Tracked widgets are kept by GObjects
// slot and only touched while the slot still holds them (a destroyed widget frees its slot). Every
// tick each one that is visible gets render opacity 0 (children inherit it), because the game resets
// it; unticking restores what we replaced. Opacity, not Hidden: hidden widgets stop ticking, which
// froze HUD intros started meanwhile and left health bars invisible after restoring. (WidgetBlueprintLibrary::GetAllWidgetsOfClass was tried first; its out-array
// came back invalid and calling into it crashed the game, so no engine list functions are used.)
namespace {
constexpr uint32_t HudScanSlice = 4096;
constexpr int MaxOuterDepth = 16;
constexpr const char* HudClassWords[] = {
    "hud",           "gamemessage",    "buttonhelp",     "controlguide", "guide_button",
    "ragearts",      "matchinfo",      "replayinfo",     "replaycontrol", "combochallenge",
    "counterpractice", "storyiw",      "suppressiongauge", "wbp_ui_practice_",
};
constexpr const char* HudExactNames[] = { "polarisumgpractice" }; // not PolarisUMGPracticeMenu
constexpr const char* NotHudWords[] = { "menu", "option", "dialog", "fader", "arrowbutton", "wbp_ui_op_" };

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

std::string LowerName(const T8SDK::UObject* object)
{
    std::string name = T8SDK::GetName(object);
    for (char& c : name)
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return name;
}

// The class and its parents up to (not including) UserWidget.
bool ClassIsHud(T8SDK::UClass* cls, const T8SDK::UClass* userWidget)
{
    bool hud = false;
    for (auto* c = cls; c && c != userWidget; c = Field<T8SDK::UClass*>(c, T8SDK::Offsets::SuperStruct)) {
        const std::string name = LowerName(c);
        for (const char* word : NotHudWords)
            if (name.find(word) != std::string::npos)
                return false;
        for (const char* word : HudClassWords)
            hud = hud || name.find(word) != std::string::npos;
        for (const char* exact : HudExactNames)
            hud = hud || name == exact;
    }
    return hud;
}
} // namespace

bool DisplaySettings::IsHudClass(T8SDK::UClass* cls, T8SDK::UClass* userWidget)
{
    auto [it, isNew] = m_hudClasses.try_emplace(cls, false);
    if (isNew && IsChildOf(cls, userWidget)) {
        it->second = ClassIsHud(cls, userWidget);
        if (Diag::IsEnabled())
            LOG_F(INFO, "[fps-diag] widget class %s%s", T8SDK::GetName(cls).c_str(), it->second ? " (HUD)" : "");
    }
    return it->second;
}

void DisplaySettings::ScanForHudWidgets()
{
    T8SDK::UClass* userWidget = T8SDK::FindClass("UserWidget");
    const uint32_t count = T8SDK::ObjectCount();
    if (!userWidget || count == 0)
        return;
    T8SDK::UClass* lastClass = nullptr;
    bool lastMatch = false;
    for (uint32_t n = 0; n < HudScanSlice; ++n) {
        const uint32_t index = m_scanCursor;
        m_scanCursor = m_scanCursor + 1 < count ? m_scanCursor + 1 : 0;
        if (m_scanCursor == 0 && Diag::IsEnabled()) { // a full pass is done; log at most every 5 s
            const auto now = std::chrono::steady_clock::now();
            if (now - m_lastScanLog >= std::chrono::seconds(5)) {
                m_lastScanLog = now;
                int hidden = 0;
                for (const HudWidget& w : m_hudWidgets)
                    hidden += w.Ours;
                LOG_F(INFO, "[fps-diag] HUD scan: %u objects, %zu HUD widgets tracked, %d hidden by us, opacity offset %d",
                      count, m_hudWidgets.size(), hidden, m_opacityOffset);
            }
        }
        T8SDK::UObject* object = T8SDK::ObjectAt(index);
        if (!object)
            continue;
        auto* cls = Field<T8SDK::UClass*>(object, T8SDK::Offsets::ClassPrivate);
        if (cls != lastClass) {
            lastClass = cls;
            lastMatch = IsHudClass(cls, userWidget);
        }
        if (!lastMatch || (Field<uint32_t>(object, T8SDK::Offsets::ObjectFlags) & 0x10 /*RF_ClassDefaultObject*/))
            continue;
        if (std::any_of(m_hudWidgets.begin(), m_hudWidgets.end(),
                        [&](const HudWidget& w) { return w.Object == object && w.Index == index; }))
            continue;
        // Skip children of another HUD widget (their Outer chain is WidgetTree -> parent UserWidget).
        bool nested = false;
        auto* outer = Field<T8SDK::UObject*>(object, T8SDK::Offsets::OuterPrivate);
        for (int depth = 0; outer && depth < MaxOuterDepth && !nested; ++depth) {
            auto* outerClass = Field<T8SDK::UClass*>(outer, T8SDK::Offsets::ClassPrivate);
            nested = outerClass && IsHudClass(outerClass, userWidget);
            outer = Field<T8SDK::UObject*>(outer, T8SDK::Offsets::OuterPrivate);
        }
        if (!nested)
            m_hudWidgets.push_back({ object, index, 1.0f, false });
    }
}

// fps-diag only: what restored widgets look like (visibility, opacity, animation) shortly after restoring.
void DisplaySettings::LogRestoredWidgets(const char* when)
{
    for (const HudWidget& w : m_restoreChecks) {
        if (!Alive(w.Object, w.Index)) {
            LOG_F(INFO, "[fps-diag] HUD restore %s: (gone)", when);
            continue;
        }
        LOG_F(INFO, "[fps-diag] HUD restore %s: %s visibility %d opacity %.2f animating %d", when,
              T8SDK::GetName(Field<T8SDK::UClass*>(w.Object, T8SDK::Offsets::ClassPrivate)).c_str(),
              static_cast<int>(T8SDK::GetWidgetVisibility(w.Object)), T8SDK::GetWidgetRenderOpacity(w.Object),
              T8SDK::IsAnyWidgetAnimationPlaying(w.Object));
    }
}

void DisplaySettings::UpdateHud()
{
    if (m_restoreCheckStage > 0 && Diag::IsEnabled()) {
        const auto elapsed = std::chrono::steady_clock::now() - m_restoreStart;
        if (m_restoreCheckStage == 1 && elapsed >= std::chrono::seconds(1)) {
            LogRestoredWidgets("+1s");
            m_restoreCheckStage = 2;
        } else if (m_restoreCheckStage == 2 && elapsed >= std::chrono::seconds(3)) {
            LogRestoredWidgets("+3s");
            m_restoreCheckStage = 0;
            m_restoreChecks.clear();
        }
    }
    // Only inside a fight: loading screens and fight setup build and animate the HUD, and changing it
    // then left parts of it stuck. Leaving the fight shows it again for the next one.
    constexpr auto FightStartDelay = std::chrono::seconds(1);
    const bool settled = m_inFight && std::chrono::steady_clock::now() - m_fightStart >= FightStartDelay;
    if (settled && !m_tekken.PlayersValidCached()) // the cached flag lags fight start by a step
        m_inFight = false;
    const bool wanted = m_hudWanted.load(std::memory_order_relaxed) && m_inFight && settled;
    if (!wanted && !m_hudHidden)
        return;
    Diag::ScopedCost cost(Diag::Cost::Hud);

    if (!wanted) { // turning off: put back what we changed, checking that each restore took effect
        const auto now = std::chrono::steady_clock::now();
        if (!m_restoring) {
            m_restoring = true;
            m_restoreStart = now;
            m_pendingRestore.clear();
            int restored = 0, changedByGame = 0, gone = 0;
            for (const HudWidget& w : m_hudWidgets) {
                if (!w.Ours)
                    continue;
                if (!Alive(w.Object, w.Index)) {
                    ++gone;
                } else if (const float opacity = ReadOpacity(w.Object); opacity != 0.0f) {
                    ++changedByGame; // the game set its own opacity since; leave it
                    LOG_F(INFO, "HUD widget %s was set to opacity %.2f by the game while hidden; left as is",
                          T8SDK::GetName(Field<T8SDK::UClass*>(w.Object, T8SDK::Offsets::ClassPrivate)).c_str(), opacity);
                } else {
                    T8SDK::SetWidgetRenderOpacity(w.Object, w.Original);
                    if (ReadOpacity(w.Object) == 0.0f)
                        m_pendingRestore.push_back(w);
                    else
                        ++restored;
                    if (Diag::IsEnabled())
                        m_restoreChecks.push_back(w);
                }
            }
            if (Diag::IsEnabled()) {
                m_restoreCheckStage = 1;
                LogRestoredWidgets("now");
            }
            LOG_F(INFO, "HUD shown again: restored %d widgets, %d changed by the game, %d gone, %zu to retry", restored,
                  changedByGame, gone, m_pendingRestore.size());
        } else {
            std::erase_if(m_pendingRestore, [this](const HudWidget& w) {
                if (!Alive(w.Object, w.Index) || ReadOpacity(w.Object) != 0.0f)
                    return true;
                T8SDK::SetWidgetRenderOpacity(w.Object, w.Original);
                return ReadOpacity(w.Object) != 0.0f;
            });
        }
        if (!m_pendingRestore.empty() && now - m_restoreStart < std::chrono::seconds(2))
            return;
        for (const HudWidget& w : m_pendingRestore)
            LOG_F(WARNING, "HUD widget %s stayed transparent after restoring",
                  T8SDK::GetName(Field<T8SDK::UClass*>(w.Object, T8SDK::Offsets::ClassPrivate)).c_str());
        m_pendingRestore.clear();
        m_hudWidgets.clear();
        m_hudClasses.clear(); // classes can unload; start fresh next time
        m_loggedHudClasses.clear();
        m_hudHidden = false;
        m_restoring = false;
        return;
    }
    m_restoring = false; // ticked again while restoring: hide everything as before
    m_pendingRestore.clear();
    if (!m_hudHidden) {
        m_hudHidden = true;
        m_scanCursor = 0;
        LOG_F(INFO, "Hiding all HUD elements");
    }

    ScanForHudWidgets();
    std::erase_if(m_hudWidgets, [](const HudWidget& w) { return !Alive(w.Object, w.Index); });
    for (HudWidget& w : m_hudWidgets) {
        const float opacity = ReadOpacity(w.Object);
        if (opacity == 0.0f)
            continue; // already transparent (ours, or the game's own choice)
        auto* cls = Field<T8SDK::UClass*>(w.Object, T8SDK::Offsets::ClassPrivate);
        if (!w.Ours && m_loggedHudClasses.insert(cls).second)
            LOG_F(INFO, "Hiding HUD widget %s", T8SDK::GetName(cls).c_str());
        w.Original = opacity;
        w.Ours = true;
        HideWidget(w.Object, opacity);
    }
}

// Reads UWidget::RenderOpacity from memory once its offset is known. The first reads are cross-checked
// against Widget::GetRenderOpacity; any mismatch drops back to the engine call for good.
float DisplaySettings::ReadOpacity(T8SDK::UObject* widget)
{
    if (m_opacityOffset < 0)
        return T8SDK::GetWidgetRenderOpacity(widget);
    const float value = Field<float>(widget, static_cast<uintptr_t>(m_opacityOffset));
    if (m_opacityChecksLeft > 0) {
        --m_opacityChecksLeft;
        const float actual = T8SDK::GetWidgetRenderOpacity(widget);
        if (actual != value) {
            LOG_F(WARNING, "HUD: learned RenderOpacity offset 0x%X read %.2f, engine says %.2f; using the engine call",
                  m_opacityOffset, value, actual);
            m_opacityOffset = OpacityOffsetFailed;
            return actual;
        }
    }
    return value;
}

// SetRenderOpacity(0): unlike Hidden, the widget keeps ticking, so the game's HUD intros, timers and
// animations keep running while it can't be seen (Hidden froze them, leaving health bars invisible).
// Until the RenderOpacity offset is known, each call also compares the widget's floats before and
// after: the offset is the one that went from the old opacity to 0 in every widget hidden so far.
// Reads stay inside the object (its class's PropertiesSize).
void DisplaySettings::HideWidget(T8SDK::UObject* widget, float current)
{
    if (m_opacityOffset != OpacityOffsetUnknown) {
        T8SDK::SetWidgetRenderOpacity(widget, 0.0f);
        return;
    }
    auto* cls = Field<T8SDK::UClass*>(widget, T8SDK::Offsets::ClassPrivate);
    const int size = cls ? Field<int32_t>(cls, T8SDK::Offsets::PropertiesSize) : 0;
    constexpr int First = 0x28; // past the UObjectBase header
    const int last = std::min(size, 0x800) & ~3;
    if (size < 0x30 || size > 0x100000) { // not a plausible object size: just hide it
        T8SDK::SetWidgetRenderOpacity(widget, 0.0f);
        return;
    }
    const auto* bytes = reinterpret_cast<const uint8_t*>(widget);
    std::vector<uint8_t> before(bytes + First, bytes + last);
    T8SDK::SetWidgetRenderOpacity(widget, 0.0f);

    std::vector<int> changed;
    for (int o = First; o + 4 <= last; o += 4) {
        float was, now;
        std::memcpy(&was, before.data() + (o - First), 4);
        std::memcpy(&now, bytes + o, 4);
        if (was == current && now == 0.0f)
            changed.push_back(o);
    }
    if (m_opacitySamples++ == 0) {
        m_opacityCandidates = std::move(changed);
    } else {
        std::erase_if(m_opacityCandidates,
                      [&](int o) { return std::find(changed.begin(), changed.end(), o) == changed.end(); });
    }
    if (m_opacityCandidates.empty()) {
        m_opacityOffset = OpacityOffsetFailed;
        LOG_F(WARNING, "HUD: could not learn the RenderOpacity offset; using the engine call");
    } else if (m_opacitySamples >= 3 && m_opacityCandidates.size() == 1) {
        m_opacityOffset = m_opacityCandidates.front();
        LOG_F(INFO, "HUD: learned UWidget::RenderOpacity offset 0x%X", m_opacityOffset);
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
    if (ImGui::Checkbox("Hide All HUD Elements", &m_disableHud))
        m_hudWanted = m_disableHud;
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
        // Applied once the game is past its boot map and settled: writing show flags while the renderer is
        // still starting up crashed the game when the overlay loads with it (dwmapi.dll proxy).
        static bool applied = false;
        if (applied || !ShowFlags() || std::chrono::steady_clock::now() - m_created < std::chrono::seconds(5))
            return;
        void* world = T8SDK::GetWorld();
        if (!world || T8SDK::GetName(world) == "Boot")
            return;
        applied = true;
        ApplyAll();
    });
}

uint32_t* EngineFlags::ShowFlags() const
{
    void* viewport = T8SDK::GetGameViewport();
    if (!viewport || m_engineShowFlagsOffset <= 0 || !IsReadable(viewport, m_engineShowFlagsOffset + 12))
        return nullptr;
    return &Field<uint32_t>(viewport, m_engineShowFlagsOffset);
}

// Format 2 stores only what the user changed. Older files store every flag (unset ones as true), so from
// those only flags turned off are kept; a stored "true" can't be told apart from "never touched".
constexpr int EngineFlagsFormat = 2;

void EngineFlags::Load(const YAML::Node& section)
{
    const bool onlyChanges = Get(section, "Format", 1) >= EngineFlagsFormat;
    m_viewModeIndex = Get(section, "ViewModeIndex", 3);
    m_viewModeChosen = onlyChanges && section && section["ViewModeIndex"];
    m_viewModeMenu.SetSelected(ViewModeToMenuIndex(m_viewModeIndex));
    for (int i = 0; i < FlagCount; ++i) {
        const bool stored = ShowFlagNames[i] && section && section[ShowFlagNames[i]];
        m_flags[i] = ShowFlagNames[i] ? Get(section, ShowFlagNames[i], true) : true;
        m_loaded[i] = stored && (onlyChanges || !m_flags[i]);
    }
}

void EngineFlags::Save(YAML::Node section) const
{
    section["Format"] = EngineFlagsFormat;
    if (m_viewModeChosen)
        section["ViewModeIndex"] = m_viewModeIndex;
    else if (section["ViewModeIndex"])
        section.remove("ViewModeIndex");
    for (int i = 0; i < FlagCount; ++i) {
        if (!ShowFlagNames[i])
            continue;
        if (m_loaded[i])
            section[ShowFlagNames[i]] = m_flags[i];
        else if (section[ShowFlagNames[i]])
            section.remove(ShowFlagNames[i]);
    }
}

void EngineFlags::ApplyAll()
{
    m_engine.ExecuteOnGameThread([this] {
        uint32_t* flags = ShowFlags();
        if (!flags)
            return;
        if (m_viewModeChosen && m_applyViewMode && m_viewModeIndexOffset > 0
            && Field<int>(T8SDK::GetGameViewport(), m_viewModeIndexOffset) != m_viewModeIndex) {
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
        m_viewModeChosen = true;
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
