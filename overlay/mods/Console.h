#pragma once
// Brings back the "~" Unreal console.

#include "game/GameThread.h"
#include "mods/Mod.h"

namespace overlay {

class Console : public Mod {
public:
    explicit Console(GameThread& gameThread);
    const char* SettingsKey() const override { return "TekkenOverlayCommon::BusinessLayer::AddConsoleMod"; }
    void Load(const YAML::Node& section) override;
    void Save(YAML::Node section) const override;
    void DrawSettings() override;

private:
    void SetEnabled(bool enabled);
    GameThread& m_gameThread;
    bool m_enabled = false;
};

} // namespace overlay
