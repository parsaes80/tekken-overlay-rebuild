#pragma once
// Field of view and aspect ratio, set right before the projection matrix is computed.

#include <atomic>
#include <memory>

#include "game/GameThread.h"
#include "mods/Mod.h"

namespace overlay {

class FovChanger : public Mod {
public:
    FovChanger(GameThread& gameThread, void* calculateProjectionMatrixGivenView);
    const char* SettingsKey() const override { return "Tekken8Overlay::BusinessLayer::FOVChanger"; }
    void Load(const YAML::Node& section) override;
    void Save(YAML::Node section) const override;
    void DrawSettings() override;

private:
    void ApplyAspectRatioConstraint();
    void ApplyPreserveYFOV();
    GameThread& m_gameThread;
    std::shared_ptr<void> m_hook;
    void SetFov(float fov);
    void SetAspectRatio(float ratio);
    std::atomic<bool> m_enabled { false };
    std::atomic<bool> m_unlockAspectRatio { false };
    bool m_preserveYFOV = false;
    std::atomic<float> m_wantedFOV { -1.0f };
    std::atomic<float> m_cameraAspectRatio { -1.0f };
    std::atomic<float> m_gameFov { 0.0f }; // what the game asked for last
    float m_fovInput = -1.0f;
    float m_aspectRatioInput = -1.0f;
};

} // namespace overlay
