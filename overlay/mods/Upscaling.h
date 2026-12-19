#pragma once
// The last anti-aliasing option: the game's DLSS where the GPU has it, else AMD's FSR in place of the game's FSR 2.

#include <atomic>
#include <chrono>
#include <memory>
#include <string>
#include <vector>

#include "game/GameThread.h"
#include "game/Gameplay.h"
#include "menu/Widgets.h"
#include "mods/Dlss.h"
#include "mods/Mod.h"
#include "render/FsrUpscaler.h"

namespace overlay {

class Upscaling : public Mod {
public:
    Upscaling(GameThread& gameThread, Gameplay& gameplay, std::shared_ptr<FsrUpscaler> upscaler);
    const char* SettingsKey() const override { return "Fsr4"; }
    void Load(const YAML::Node& section) override; // game thread: asks the game whether DLSS is supported
    void Save(YAML::Node section) const override;
    void DrawSettings() override; // quality, sharpness and status, below the Anti Aliasing Method

    DropDownMenu::Option MenuOption() const; // valid after Load
    bool Enabled() const { return m_enabled; }
    void SetEnabled(bool enabled);
    void Apply(bool restart = false); // sends the console variables; restart makes the game pick up a new quality

private:
    void ApplyRatio();
    void ApplyFsr(bool restart);  // game thread
    void RestoreFsr();            // game thread
    void CheckRunning();          // game thread, every frame
    void UpdateReactiveMask();    // game thread

    struct SavedVariable {
        std::wstring Name;
        int Value;
    };

    GameThread& m_gameThread;
    Gameplay& m_gameplay;
    std::shared_ptr<FsrUpscaler> m_upscaler;
    Dlss m_dlss;
    bool m_useDlss = false; // set once, by Load
    DropDownMenu m_qualityMenu;
    std::vector<SavedVariable> m_saved; // game thread: the game's values before FSR was turned on
    int m_savedReactiveMask = -1;       // game thread: likewise, -1 while the game's own is in use
    std::chrono::steady_clock::time_point m_applied; // game thread
    std::atomic<size_t> m_nativeStep { 0 };
    std::atomic<bool> m_enabled { false };
    float m_sharpness = 0.0f;
    bool m_clampInput = false;
};

} // namespace overlay
