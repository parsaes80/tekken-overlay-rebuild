#include "mods/FovChanger.h"

#include <imgui.h>

#include <algorithm>

#include "core/Hook.h"
#include "core/SettingsFile.h"
#include "game/Unreal.h"
#include "menu/Widgets.h"

namespace overlay {

namespace Offsets = unreal::Offsets;

using ProjectionHook = Hook<void(void* viewInfo, uint8_t aspectRatioAxisConstraint, void*, void*), 5>;
constexpr uintptr_t ViewInfoFOV = 0x30;
constexpr uintptr_t ViewInfoAspectRatio = 0x48;
constexpr float MinFov = 5.0f, MaxFov = 150.0f;
constexpr uintptr_t ViewInfoConstrainFlags = 0x4C; // bit 0 = bConstrainAspectRatio

FovChanger::FovChanger(GameThread& gameThread, void* calculateProjectionMatrixGivenView) : m_gameThread(gameThread)
{
    if (!calculateProjectionMatrixGivenView)
        return;
    m_hook = std::make_shared<ProjectionHook>(
        calculateProjectionMatrixGivenView,
        [this](ProjectionHook::Function original, void* view, uint8_t constraint, void* a, void* b) {
            float& fov = unreal::Field<float>(view, ViewInfoFOV);
            float& aspectRatio = unreal::Field<float>(view, ViewInfoAspectRatio);
            uint8_t& flags = unreal::Field<uint8_t>(view, ViewInfoConstrainFlags);
            const float gameFov = fov, gameAspectRatio = aspectRatio;
            const uint8_t gameFlags = flags;
            m_gameFov = gameFov;
            if (m_enabled) { // 0x180021d20
                if (const float wanted = m_wantedFOV; wanted > 0.0f)
                    fov = wanted;
                if (const float wanted = m_cameraAspectRatio; wanted > 0.0f) {
                    aspectRatio = wanted;
                    flags |= 1; // the engine ignores the ratio of an unconstrained camera
                }
                if (m_unlockAspectRatio)
                    flags &= ~1;
            }
            original(view, constraint, a, b);
            fov = gameFov; // some callers keep the view
            aspectRatio = gameAspectRatio;
            flags = gameFlags;
        });
}

void FovChanger::Load(const YAML::Node& section)
{
    m_enabled = Get(section, "IsEnabled", false);
    m_preserveYFOV = Get(section, "PreserveYFOV", false);
    m_unlockAspectRatio = Get(section, "UnlockAspectRatio", false);
    SetFov(Get(section, "WantedFOV", -1.0f));
    SetAspectRatio(Get(section, "CameraAspectRatio", -1.0f));
    if (m_unlockAspectRatio)
        ApplyAspectRatioConstraint();
    if (m_preserveYFOV)
        ApplyPreserveYFOV();
}

void FovChanger::Save(YAML::Node section) const
{
    section["IsEnabled"] = m_enabled.load();
    section["PreserveYFOV"] = m_preserveYFOV;
    section["UnlockAspectRatio"] = m_unlockAspectRatio.load();
    section["CameraAspectRatio"] = m_cameraAspectRatio.load();
    section["WantedFOV"] = m_wantedFOV.load();
}

// Anything not positive means "leave it to the game".
void FovChanger::SetFov(float fov)
{
    m_wantedFOV = m_fovInput = fov > 0.0f ? std::clamp(fov, MinFov, MaxFov) : -1.0f;
}

void FovChanger::SetAspectRatio(float ratio)
{
    m_cameraAspectRatio = m_aspectRatioInput = ratio > 0.0f ? std::clamp(ratio, 0.5f, 10.0f) : -1.0f;
}

// "Black bars fix": UCameraComponent::SetConstraintAspectRatio(!unlock) on every camera.
void FovChanger::ApplyAspectRatioConstraint()
{
    m_gameThread.Run([constrain = !m_unlockAspectRatio.load()] {
        for (void* camera : unreal::GetAllObjectsOfClass(unreal::FindClass("CameraComponent")))
            unreal::SetConstraintAspectRatio(camera, constrain);
    });
}

// ULocalPlayer::AspectRatioAxisConstraint: 0 = MaintainYFOV, 1 = MaintainXFOV.
void FovChanger::ApplyPreserveYFOV()
{
    m_gameThread.Run([value = static_cast<uint8_t>(!m_preserveYFOV)] {
        for (void* player : unreal::GetAllObjectsOfClass(unreal::FindClass("LocalPlayer")))
            unreal::Field<uint8_t>(player, Offsets::LocalPlayerAspectRatioAxisConstraint) = value;
    });
}

// FOVChangerView (0x180021d60)
void FovChanger::DrawSettings()
{
    DisabledScope unavailable(!m_hook);
    bool enabled = m_enabled;
    if (ImGui::Checkbox("Enabled", &enabled)) {
        m_enabled = enabled;
        if (enabled && m_wantedFOV <= 0.0f && m_gameFov > 0.0f)
            SetFov(m_gameFov);
    }
    ImGui::PushItemWidth(ImGui::GetFontSize() * 4.0f);
    {
        DisabledScope disabled(!m_enabled);
        bool unlock = m_unlockAspectRatio;
        if (ImGui::Checkbox("Black bars fix", &unlock)) {
            m_unlockAspectRatio = unlock;
            ApplyAspectRatioConstraint();
        }
        HelpMarker("Don't constraint aspect ratio to 16:9 and 21:9. Useful if you play on a monitor that isn't using "
                   "one of those aspect ratios.");
        if (ImGui::Checkbox("Preserve Y FOV", &m_preserveYFOV))
            ApplyPreserveYFOV();
        HelpMarker("Preserves vertical FOV. When you set FOV on one aspect ratio and then change to a different "
                   "aspect ratio, the game will preserve vertical FOV and change the horizontal FOV, instead of zooming "
                   "in and out on different aspect ratio monitors");
        // Only once typing is done: half a number is an extreme zoom.
        ImGui::InputFloat("FOV", &m_fovInput, 0.0f, 0.0f, "%.1f");
        if (ImGui::IsItemDeactivatedAfterEdit())
            SetFov(m_fovInput);
        HelpMarker("Press Enter to apply. Set to -1 to not apply it.");
        if (m_gameFov > 0.0f) {
            ImGui::SameLine();
            ImGui::Text("(game: %.1f)", m_gameFov.load());
        }
        {
            DisabledScope unconstrained(m_unlockAspectRatio && !m_preserveYFOV);
            ImGui::InputFloat("Camera Aspect Ratio", &m_aspectRatioInput, 0.0f, 0.0f, "%.3f");
            if (ImGui::IsItemDeactivatedAfterEdit())
                SetAspectRatio(m_aspectRatioInput);
        }
        HelpMarker("Set aspect ratio for the camera, for example 2.37 (21:9) or 1.33 (4:3). Press Enter to apply.\nSet to "
                   "-1 to not apply it. Has no effect with the black bars fix, which removes the bars it needs.");
    }
    ImGui::PopItemWidth();
}

} // namespace overlay
