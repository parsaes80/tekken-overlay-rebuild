#pragma once
// Base class of every mod: one section of the settings file and one panel in the menu.

#include <yaml-cpp/yaml.h>

namespace overlay {

class Mod {
public:
    virtual ~Mod() = default;

    virtual const char* SettingsKey() const = 0; // the original overlay's class names, so its settings files still load
    virtual void Load(const YAML::Node& section) = 0;
    virtual void Save(YAML::Node section) const = 0;
    virtual void DrawSettings() = 0;
};

} // namespace overlay
