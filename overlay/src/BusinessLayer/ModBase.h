#pragma once
// TekkenOverlayCommon::BusinessLayer::ModBase: every feature reads its own section of the
// settings file in its constructor, writes it back on Save, and draws its own page in the
// Settings window (the original splits this into a BusinessLayer class plus a *View class).

#include <yaml-cpp/yaml.h>

#include <string>

namespace TekkenOverlayCommon::BusinessLayer {

class ModBase {
public:
    virtual ~ModBase() = default;

    virtual const char* SettingsKey() const = 0; // e.g. "Tekken8Overlay::BusinessLayer::FOVChanger"
    virtual const char* MenuName() const = 0;
    virtual void Load(const YAML::Node& section) = 0;
    virtual void Save(YAML::Node section) const = 0;
    virtual void DrawSettings() = 0;

    // Game-thread work, called from the hooked AGameModeBase tick.
    virtual void OnGameTick() {}
};

} // namespace TekkenOverlayCommon::BusinessLayer
