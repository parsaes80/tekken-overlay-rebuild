#pragma once
// Graphics console variables, lights, post-processing, and the Hide All HUD checkbox.

#include <string>
#include <vector>

#include "game/Gameplay.h"
#include "game/GameThread.h"
#include "game/Unreal.h"
#include "menu/Widgets.h"
#include "mods/HudHider.h"
#include "mods/Mod.h"

namespace overlay {

class GraphicsSettings : public Mod {
public:
    GraphicsSettings(GameThread& gameThread, Gameplay& gameplay);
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
    void ApplyConsoleConfig();
    void SetPostProcessingVolumesEnabled(bool enabled);
    void SetCharacterLightsHidden(bool hidden);
    void ApplyCharacterLightColor();
    void SetOtherLightsVisible(bool visible);

    GameThread& m_gameThread;
    int m_globalIlluminationQuality = 0;
    int m_reflectionQuality = 0;
    int m_globalIlluminationMethod = 2;
    int m_reflectionMethod = 2;
    int m_aaMethod = 2;
    unreal::FLinearColor m_lightColor;
    std::string m_consoleConfig;
    bool m_disablePostProcessingVolumes = false;
    bool m_disableBakedInLighting = false;
    bool m_disableUpscaling = false;
    bool m_disableCharacterLights = false;
    bool m_applyCustomCharacterLightingColor = false;
    bool m_disableOtherLights = false;
    bool m_oledFix = true;
    std::vector<void*> m_hiddenLights;
    bool m_hideHud = false;
    HudHider m_hudHider;
};

} // namespace overlay
