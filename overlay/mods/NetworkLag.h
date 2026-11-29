#pragma once
// Replaces the game's input delay with a fixed number of frames.

#include <memory>

#include "mods/Mod.h"

namespace overlay {

class NetworkLag : public Mod {
public:
    explicit NetworkLag(void* inputLagGetter);
    const char* SettingsKey() const override { return "Tekken8Overlay::BusinessLayer::NetworkLag"; }
    void Load(const YAML::Node& section) override;
    void Save(YAML::Node section) const override;
    void DrawSettings() override;

private:
    std::shared_ptr<void> m_hook;
    bool m_enabled = false;
    int m_inputLag = 0;
};

} // namespace overlay
