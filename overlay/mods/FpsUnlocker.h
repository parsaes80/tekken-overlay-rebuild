#pragma once
// Raises the 60 fps cap and limits frames with FramePacer.

#include <atomic>

#include "core/FramePacer.h"
#include "game/Gameplay.h"
#include "mods/Mod.h"

namespace overlay {

class FpsUnlocker : public Mod {
public:
    FpsUnlocker(Gameplay& gameplay, float** fpsVariable);
    ~FpsUnlocker() override;
    const char* SettingsKey() const override { return "TekkenOverlayCommon::BusinessLayer::FPSUnlocker"; }
    void Load(const YAML::Node& section) override;
    void Save(YAML::Node section) const override;
    void DrawSettings() override;
    void PaceFrame() { m_pacer.Wait(); } // presenting thread, right before Present

private:
    void Apply(); // 0x180029580, every rendered frame
    void Restore(); // puts back the game's own values wherever ours are still in place
    float** m_fpsVariable;
    // The game's own frame-rate values, captured before our writes (and whenever the game changes them).
    struct {
        bool Applied = false;
        bool FixedFrameRateFlag = false; // UEngine+0x9DC bit 0x40
        float EngineFrameRate = 0, MaxFps = 0;
        float Written = 0;
    } m_native;
    FramePacer m_pacer;
    std::atomic<bool> m_precise { true }; // rebuild-only: limit with m_pacer instead of Unreal's t.MaxFPS
    bool m_enabled = true;
    int m_fps = 300;
    int m_fpsInput = 300;
};

} // namespace overlay
