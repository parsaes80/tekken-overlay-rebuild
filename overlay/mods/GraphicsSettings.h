#pragma once
// Graphics console variables, lights, post-processing, and the Hide All HUD checkbox.

#include <string>
#include <vector>

#include "game/Gameplay.h"
#include "game/GameThread.h"
#include "game/Unreal.h"
#include "menu/Widgets.h"
#include "mods/Upscaling.h"
#include "mods/HudHider.h"
#include "mods/Lights.h"
#include "mods/Mod.h"

namespace overlay {

class GraphicsSettings : public Mod {
public:
    GraphicsSettings(GameThread& gameThread, Gameplay& gameplay, Upscaling& upscaling);
    const char* SettingsKey() const override { return "Tekken8Overlay::BusinessLayer::DisplaySettings"; }
    void Load(const YAML::Node& section) override;
    void Save(YAML::Node section) const override;
    void DrawSettings() override;

    bool OLEDFix() const { return m_oledFix; }
    void DrawCustomConfig(); // the separate "Custom Config" panel

private:
    DropDownMenu m_giQualityMenu, m_reflectionQualityMenu, m_giMethodMenu,
        m_reflectionMethodMenu, m_aaMethodMenu;
    std::string m_consoleConfigInput;
    void ApplyAll();
    void ApplyAntiAliasing();
    void SetAntiAliasingMethod(int method); // game thread
    void SelectAntiAliasing(); // shows the loaded choice in the menu
    void ApplyConsoleConfig();
    void SetPostProcessingVolumesEnabled(bool enabled);
    void ApplyLights();

    GameThread& m_gameThread;
    int m_globalIlluminationQuality = 0;
    int m_reflectionQuality = 0;
    int m_globalIlluminationMethod = 2;
    int m_reflectionMethod = 2;
    int m_aaMethod = 2;         // r.AntiAliasingMethod
    bool m_gameDefaultAA = true; // leave the game's choice alone
    int m_gameAA = 0, m_setAA = -1; // game thread: the game's method, and ours if we set one
    Upscaling& m_upscaling;
    unreal::FLinearColor m_lightColor;
    std::string m_consoleConfig;
    bool m_disablePostProcessingVolumes = false;
    struct DisabledVolume {
        void* Volume;
        uint32_t Index; // GObjects slot, to tell whether it still exists
    };
    std::vector<DisabledVolume> m_disabledVolumes; // game thread
    bool m_disableBakedInLighting = false;
    bool m_disableCharacterLights = false;
    bool m_applyCustomCharacterLightingColor = false;
    bool m_disableWaterLighting = false;
    bool m_disableOtherLights = false;
    bool m_oledFix = true;
    bool m_hideHud = false;
    Lights m_lights;
    HudHider m_hudHider;
};

} // namespace overlay
