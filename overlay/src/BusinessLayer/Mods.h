#pragma once
// The feature mods, one class per original BusinessLayer class. Each reads/writes its own
// section of Tekken8OverlaySettings.yaml under the same key as the original, and draws the
// same controls/tooltips as the original *View class.

#include <array>
#include <atomic>
#include <chrono>
#include <mutex>
#include <memory>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "BusinessLayer/ModBase.h"
#include "BusinessLayer/InterpolationHistory.h"
#include "BusinessLayer/TransformMath.h"
#include "Common/FramePacer.h"
#include "DataAccess/Gateways.h"
#include "DataAccess/UnrealEngine.h"
#include "View/Widgets.h"

namespace Tekken8Overlay::BusinessLayer {

using TekkenOverlayCommon::BusinessLayer::ModBase;
using Tekken8Overlay::DataAccess::TekkenGateway;
using Tekken8Overlay::DataAccess::UnrealEngineGateway;

// TekkenOverlayCommon::BusinessLayer::FPSUnlocker + Tekken8Overlay::DataAccess::FPSUnlockerGateway
class FPSUnlocker : public ModBase {
public:
    FPSUnlocker(TekkenGateway& tekken, float** fpsVariable);
    ~FPSUnlocker() override;
    const char* SettingsKey() const override { return "TekkenOverlayCommon::BusinessLayer::FPSUnlocker"; }
    const char* MenuName() const override { return "FPS Unlocker"; }
    void Load(const YAML::Node& section) override;
    void Save(YAML::Node section) const override;
    void DrawSettings() override;
    void PaceFrame() { m_pacer.Wait(); } // presenting thread, right before Present

private:
    void Apply(); // 0x180029580, every rendered frame
    void Restore(); // puts back the game's own values wherever ours are still in place
    float** m_fpsVariable;
    // The game's own frame-rate values, captured before our writes (and whenever the game changes them).
    struct {
        bool Applied = false;
        bool FixedFrameRateFlag = false; // UEngine+0x9DC bit 0x40
        float EngineFrameRate = 0, MaxFps = 0;
        float Written = 0;
    } m_native;
    TekkenOverlayCommon::FramePacer m_pacer;
    std::atomic<bool> m_precise { true }; // rebuild-only: limit with m_pacer instead of Unreal's t.MaxFPS
    bool m_enabled = true;
    int m_fps = 300;
    int m_fpsInput = 300;
};

// Tekken8Overlay::BusinessLayer::NetworkLag: replaces int GetInputLag(InputLag*, int).
class NetworkLag : public ModBase {
public:
    explicit NetworkLag(void* inputLagGetter);
    const char* SettingsKey() const override { return "Tekken8Overlay::BusinessLayer::NetworkLag"; }
    const char* MenuName() const override { return "Network Lag"; }
    void Load(const YAML::Node& section) override;
    void Save(YAML::Node section) const override;
    void DrawSettings() override;

private:
    std::shared_ptr<void> m_hook;
    bool m_enabled = false;
    int m_inputLag = 0;
};

// Tekken8Overlay::BusinessLayer::FOVChanger: pre-hook on CalculateProjectionMatrixGivenView.
class FOVChanger : public ModBase {
public:
    FOVChanger(UnrealEngineGateway& engine, void* calculateProjectionMatrixGivenView);
    const char* SettingsKey() const override { return "Tekken8Overlay::BusinessLayer::FOVChanger"; }
    const char* MenuName() const override { return "FOV"; }
    void Load(const YAML::Node& section) override;
    void Save(YAML::Node section) const override;
    void DrawSettings() override;

private:
    void ApplyAspectRatioConstraint();
    void ApplyPreserveYFOV();
    UnrealEngineGateway& m_engine;
    std::shared_ptr<void> m_hook;
    bool m_enabled = false;
    bool m_unlockAspectRatio = false;
    bool m_preserveYFOV = false;
    float m_wantedFOV = -1.0f;
    float m_cameraAspectRatio = -1.0f;
};

// Tekken8Overlay::BusinessLayer::Interpolation: renders camera and characters between the
// last two 60 Hz gameplay states.
class Interpolation : public ModBase {
public:
    Interpolation(UnrealEngineGateway& engine, TekkenGateway& tekken, void* doUpdateCamera,
                  void* setActorLocationAndRotation, void* performAnimationProcessing);
    const char* SettingsKey() const override { return "Tekken8Overlay::BusinessLayer::Interpolation"; }
    const char* MenuName() const override { return "Interpolation"; }
    void Load(const YAML::Node& section) override;
    void Save(YAML::Node section) const override;
    void DrawSettings() override;

    using Track = InterpolationHistory::Track;

    // UE5 FTransform (double precision): quaternion, translation, scale; each padded to 4 doubles.
    using Transform = TransformMath::Transform;

    // Per-character bone state (+0x260 / +0x2C0 in the original object).
    struct BoneTrack {
        std::mutex Lock; // fight-start reset (game thread) vs blending (animation worker threads)
        InterpolationHistory::Pose History;
    };

private:
    void OnFightStart();
    void InterpolateCamera(void* cameraManager);
    void InterpolateBones(BoneTrack& track, T8SDK::TArray<Transform>& spaceBases, const void* mesh,
                          const void* animation, bool evaluated, TekkenGateway::VisualFrame frame); // FUN_1800244e0

    bool CharacterAlive(size_t side) const;
    bool MeshAlive(size_t side, const void* mesh) const;

    TekkenGateway& m_tekken;
    std::shared_ptr<void> m_cameraHook;
    std::shared_ptr<void> m_actorHook;
    std::shared_ptr<void> m_boneHook;
    bool m_enabled = true;
    Track m_camera;
    std::array<void*, 2> m_characters {};
    std::array<uint32_t, 2> m_characterSlots {}; // GObjects slots: an actor is alive while its slot still holds it
    std::array<Track, 2> m_characterTracks;
    std::array<std::atomic<void*>, 2> m_meshes {}; // character skeletal mesh components (+0x258 / +0x2B8)
    std::array<std::atomic<uint32_t>, 2> m_meshSlots {};
    std::array<BoneTrack, 2> m_boneTracks;
    std::atomic<bool> m_rescan { false }; // a fighter or mesh went away: look them up again
    std::chrono::steady_clock::time_point m_lastRescan;
};

// Tekken8Overlay::BusinessLayer::EngineFlags: FEngineShowFlags bits + view mode.
class EngineFlags : public ModBase {
public:
    static constexpr int FlagCount = 3 * 32;

    EngineFlags(UnrealEngineGateway& engine, void* applyViewMode, int64_t viewModeIndexOffset,
                int64_t engineShowFlagsOffset);
    const char* SettingsKey() const override { return "Tekken8Overlay::BusinessLayer::EngineFlags"; }
    const char* MenuName() const override { return "Engine Show Flags"; }
    void Load(const YAML::Node& section) override;
    void Save(YAML::Node section) const override;
    void DrawSettings() override;

private:
    uint32_t* ShowFlags() const;
    void ApplyAll();
    UnrealEngineGateway& m_engine;
    void* m_applyViewMode;
    int64_t m_viewModeIndexOffset, m_engineShowFlagsOffset;
    int m_viewModeIndex = 3;
    TekkenOverlayCommon::View::DropDownMenu m_viewModeMenu;
    std::array<bool, FlagCount> m_flags {};
    std::array<bool, FlagCount> m_loaded {}; // flags the user changed: the only ones saved and applied
    bool m_viewModeChosen = false;           // likewise for the view mode
    std::chrono::steady_clock::time_point m_created = std::chrono::steady_clock::now();
};

// TekkenOverlayCommon::BusinessLayer::AddConsoleMod: brings back the "~" UE console.
class AddConsoleMod : public ModBase {
public:
    explicit AddConsoleMod(UnrealEngineGateway& engine);
    const char* SettingsKey() const override { return "TekkenOverlayCommon::BusinessLayer::AddConsoleMod"; }
    const char* MenuName() const override { return "Console"; }
    void Load(const YAML::Node& section) override;
    void Save(YAML::Node section) const override;
    void DrawSettings() override;

private:
    void SetEnabled(bool enabled);
    UnrealEngineGateway& m_engine;
    bool m_enabled = false;
};

// Tekken8Overlay::BusinessLayer::DisplaySettings: cvars + light/post-process tweaks.
class DisplaySettings : public ModBase {
public:
    DisplaySettings(UnrealEngineGateway& engine, TekkenGateway& tekken);
    const char* SettingsKey() const override { return "Tekken8Overlay::BusinessLayer::DisplaySettings"; }
    const char* MenuName() const override { return "Display Settings"; }
    void Load(const YAML::Node& section) override;
    void Save(YAML::Node section) const override;
    void DrawSettings() override;

    bool OLEDFix() const { return m_oledFix; }
    void DrawCustomConfig(); // the separate "Custom Config" panel

private:
    TekkenOverlayCommon::View::DropDownMenu m_giQualityMenu, m_reflectionQualityMenu, m_giMethodMenu,
        m_reflectionMethodMenu, m_aaMethodMenu;
    std::string m_consoleConfigInput;
    void ApplyAll();
    void ApplyConsoleConfig();
    void SetPostProcessingVolumesEnabled(bool enabled);
    void SetCharacterLightsHidden(bool hidden);
    void ApplyCharacterLightColor();
    void SetOtherLightsVisible(bool visible);
    void UpdateHud(); // game thread, every tick
    void ScanForHudWidgets();
    bool IsHudClass(T8SDK::UClass* cls, T8SDK::UClass* userWidget);
    float ReadOpacity(T8SDK::UObject* widget);
    void HideWidget(T8SDK::UObject* widget, float current);

    UnrealEngineGateway& m_engine;
    TekkenGateway& m_tekken;
    // Hide All HUD only acts inside a fight, from FightStartDelay after it starts until the fighters are gone.
    bool m_inFight = false;
    std::chrono::steady_clock::time_point m_fightStart;
    int m_globalIlluminationQuality = 0;
    int m_reflectionQuality = 0;
    int m_globalIlluminationMethod = 2;
    int m_reflectionMethod = 2;
    int m_aaMethod = 2;
    T8SDK::FLinearColor m_lightColor;
    std::string m_consoleConfig;
    bool m_disablePostProcessingVolumes = false;
    bool m_disableBakedInLighting = false;
    bool m_disableUpscaling = false;
    bool m_disableCharacterLights = false;
    bool m_applyCustomCharacterLightingColor = false;
    bool m_disableOtherLights = false;
    bool m_oledFix = true;
    std::vector<void*> m_hiddenLights;

    // "Hide All HUD Elements" (rebuild-only feature). m_disableHud is the checkbox; the game thread
    // mirrors it through m_hudWanted and owns everything below it.
    struct HudWidget {
        T8SDK::UObject* Object;
        uint32_t Index;                     // GObjects slot; the widget is alive while the slot still holds Object
        float Original;                     // render opacity we replaced (valid when Ours)
        bool Ours;                          // we set it Hidden
    };
    bool m_disableHud = false;
    std::atomic<bool> m_hudWanted { false };
    bool m_hudHidden = false;
    std::vector<HudWidget> m_hudWidgets;                    // top-level HUD widgets only
    std::unordered_map<T8SDK::UClass*, bool> m_hudClasses; // widget class -> is HUD
    bool m_restoring = false;               // unticked: restores are being verified and retried
    std::vector<HudWidget> m_pendingRestore; // restores that didn't take effect yet
    std::chrono::steady_clock::time_point m_restoreStart;
    std::vector<HudWidget> m_restoreChecks; // diagnostics: restored widgets re-checked 1 s and 3 s later
    int m_restoreCheckStage = 0;
    void LogRestoredWidgets(const char* when);
    std::unordered_set<T8SDK::UClass*> m_loggedHudClasses;  // "Hiding HUD widget" logged once per class
    std::chrono::steady_clock::time_point m_lastScanLog;
    // Byte offset of UWidget::RenderOpacity, learned from the first widgets we hide (see HideWidget).
    // Reading it directly replaces one ProcessEvent call per widget per tick.
    static constexpr int OpacityOffsetUnknown = -1, OpacityOffsetFailed = -2;
    int m_opacityOffset = OpacityOffsetUnknown;
    std::vector<int> m_opacityCandidates;
    int m_opacitySamples = 0;
    int m_opacityChecksLeft = 64; // reads still cross-checked against Widget::GetRenderOpacity
    uint32_t m_scanCursor = 0;
};

// TekkenOverlayCommon::BusinessLayer::PerformanceStages + PerformanceStagesGateway.
class PerformanceStages : public ModBase {
public:
    PerformanceStages(UnrealEngineGateway& engine, TekkenGateway& tekken, void* staticLoadObject);
    const char* SettingsKey() const override { return "TekkenOverlayCommon::BusinessLayer::PerformanceStages"; }
    const char* MenuName() const override { return "Performance Tweaks"; }
    void Load(const YAML::Node& section) override;
    void Save(YAML::Node section) const override;
    void DrawSettings() override;

private:
    void ApplyAtFightStart();
    UnrealEngineGateway& m_engine;
    void* m_staticLoadObject;
    bool m_simplifiedStage = false;
    bool m_defaultMaterials = false;
    bool m_disableAllLights = false;
    bool m_disableClothPhysics = false;
    bool m_disableEffects = false;
    bool m_disableCameraShakes = false;
};

// TekkenOverlayCommon::BusinessLayer::DefaultFontChanger: assets\fonts\ui.ttf (or Segoe UI) at FontSize.
class DefaultFontChanger : public ModBase {
public:
    const char* SettingsKey() const override { return "TekkenOverlayCommon::BusinessLayer::DefaultFontChanger"; }
    const char* MenuName() const override { return "UI Font"; }
    void Load(const YAML::Node& section) override;
    void Save(YAML::Node section) const override;
    void DrawSettings() override;

    // Render thread, before NewFrame. Returns true if the font atlas was rebuilt.
    bool ApplyPendingChange();

private:
    bool m_enabled = false;
    int m_fontSize = 20;
    int m_fontSizeInput = 20;
    bool m_pending = true;
};

// TekkenOverlayCommon::BusinessLayer::Credits (+ CreditsView with the OLED colour shift).
class Credits : public ModBase {
public:
    explicit Credits(const DisplaySettings& display);
    const char* SettingsKey() const override { return "TekkenOverlayCommon::BusinessLayer::Credits"; }
    const char* MenuName() const override { return "Credits"; }
    void Load(const YAML::Node&) override {}
    void Save(YAML::Node) const override {}
    void DrawSettings() override;
    void DrawWatermark(); // every frame, menu open or not

private:
    const DisplaySettings& m_display;
    std::vector<std::string> m_names;
    std::string m_text;
    int8_t m_oledColor[3] {};
    int m_oledFrame = 0;
};

} // namespace Tekken8Overlay::BusinessLayer
