#pragma once
// Default materials, no effects and similar tweaks, applied at every fight start.

#include "game/Gameplay.h"
#include "game/GameThread.h"
#include "mods/Mod.h"

namespace overlay {

class PerformanceTweaks : public Mod {
public:
    PerformanceTweaks(GameThread& gameThread, Gameplay& gameplay, void* staticLoadObject);
    const char* SettingsKey() const override { return "TekkenOverlayCommon::BusinessLayer::PerformanceStages"; }
    void Load(const YAML::Node& section) override;
    void Save(YAML::Node section) const override;
    void DrawSettings() override;

private:
    void ApplyAtFightStart();
    GameThread& m_gameThread;
    void* m_staticLoadObject;
    bool m_simplifiedStage = false;
    bool m_defaultMaterials = false;
    bool m_disableAllLights = false;
    bool m_disableClothPhysics = false;
    bool m_disableEffects = false;
    bool m_disableCameraShakes = false;
};

} // namespace overlay
