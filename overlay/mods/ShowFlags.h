#pragma once
// Unreal engine show flags and the Lit / Unlit view mode.

#include <array>
#include <chrono>
#include <cstdint>

#include "game/GameThread.h"
#include "menu/Widgets.h"
#include "mods/Mod.h"

namespace overlay {

class ShowFlags : public Mod {
public:
    static constexpr int FlagCount = 3 * 32;

    ShowFlags(GameThread& gameThread, void* applyViewMode, int64_t viewModeIndexOffset,
              int64_t engineShowFlagsOffset);
    const char* SettingsKey() const override { return "Tekken8Overlay::BusinessLayer::EngineFlags"; }
    void Load(const YAML::Node& section) override;
    void Save(YAML::Node section) const override;
    void DrawSettings() override;

private:
    uint32_t* LiveFlags() const;
    void ApplyAll();
    GameThread& m_gameThread;
    void* m_applyViewMode;
    int64_t m_viewModeIndexOffset, m_engineShowFlagsOffset;
    int m_viewModeIndex = 3;
    DropDownMenu m_viewModeMenu;
    std::array<bool, FlagCount> m_flags {};
    std::array<bool, FlagCount> m_loaded {}; // flags the user changed: the only ones saved and applied
    bool m_viewModeChosen = false;           // likewise for the view mode
    std::chrono::steady_clock::time_point m_created = std::chrono::steady_clock::now();
};

} // namespace overlay
