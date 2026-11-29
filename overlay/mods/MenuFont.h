#pragma once
// The menu's font: ui.ttf next to the DLL if present, else Segoe UI.

#include "mods/Mod.h"

namespace overlay {

class MenuFont : public Mod {
public:
    const char* SettingsKey() const override { return "TekkenOverlayCommon::BusinessLayer::DefaultFontChanger"; }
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

} // namespace overlay
