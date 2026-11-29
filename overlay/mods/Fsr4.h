#pragma once
// The "FSR 4" anti-aliasing option: turns the game's FSR 2 on and lets FsrUpscaler replace it.

#include <atomic>
#include <chrono>
#include <memory>
#include <string>
#include <vector>

#include "game/GameThread.h"
#include "game/Gameplay.h"
#include "menu/Widgets.h"
#include "mods/Mod.h"
#include "render/FsrUpscaler.h"

namespace overlay {

class Fsr4 : public Mod {
public:
    Fsr4(GameThread& gameThread, Gameplay& gameplay, std::shared_ptr<FsrUpscaler> upscaler);
    const char* SettingsKey() const override { return "Fsr4"; }
    void Load(const YAML::Node& section) override;
    void Save(YAML::Node section) const override;
    void DrawSettings() override; // quality, sharpness and status, below the Anti Aliasing Method

    bool Enabled() const { return m_enabled; }
    void SetEnabled(bool enabled);
    void Apply(bool restart = false); // sends the console variables; restart makes the game pick up a new quality

private:
    void ApplyRatio();
    void CheckRunning(); // game thread, every frame

    struct SavedVariable {
        std::wstring Name;
        int Value;
    };

    GameThread& m_gameThread;
    Gameplay& m_gameplay;
    std::shared_ptr<FsrUpscaler> m_upscaler;
    DropDownMenu m_qualityMenu;
    std::vector<SavedVariable> m_saved; // game thread: the game's values before FSR 4 was turned on
    std::chrono::steady_clock::time_point m_applied; // game thread
    std::atomic<size_t> m_nativeStep { 0 };
    bool m_enabled = false;
    float m_sharpness = 0.0f;
};

} // namespace overlay
