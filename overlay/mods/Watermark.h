#pragma once
// The original's credits line at the bottom of the screen (currently not drawn).

#include <cstdint>
#include <string>
#include <vector>

#include "mods/GraphicsSettings.h"
#include "mods/Mod.h"

namespace overlay {

class Watermark : public Mod {
public:
    explicit Watermark(const GraphicsSettings& graphics);
    const char* SettingsKey() const override { return "TekkenOverlayCommon::BusinessLayer::Credits"; }
    void Load(const YAML::Node&) override {}
    void Save(YAML::Node) const override {}
    void DrawSettings() override;
    void DrawWatermark(); // every frame, menu open or not

private:
    const GraphicsSettings& m_graphics;
    std::vector<std::string> m_names;
    std::string m_text;
    int8_t m_oledColor[3] {};
    int m_oledFrame = 0;
};

} // namespace overlay
