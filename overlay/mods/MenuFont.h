#pragma once
// The menu's font: ui.ttf next to the DLL if present, else a Windows font, else ImGui's own at that size.

#include "mods/Mod.h"

namespace overlay {

class MenuFont : public Mod {
public:
    const char* SettingsKey() const override { return "TekkenOverlayCommon::BusinessLayer::DefaultFontChanger"; }
    void Load(const YAML::Node& section) override;
    void Save(YAML::Node section) const override;
    void DrawSettings() override;

    bool IsChangePending() const { return m_pending; }
    void ApplyPendingChange(); // render thread, before NewFrame, with the GPU idle

private:
    bool m_enabled = false;
    int m_fontSize = 20;
    int m_fontSizeInput = 20;
    bool m_pending = true;
};

} // namespace overlay
