#include "mods/FovChanger.h"

#include <imgui.h>

#include "core/Hook.h"
#include "core/SettingsFile.h"
#include "game/Unreal.h"
#include "menu/Widgets.h"

namespace overlay {

namespace Offsets = unreal::Offsets;

using ProjectionHook = Hook<void(void* viewInfo, uint8_t aspectRatioAxisConstraint, void*, void*), 5>;
constexpr uintptr_t ViewInfoFOV = 0x30;
constexpr uintptr_t ViewInfoAspectRatio = 0x48;
constexpr uintptr_t ViewInfoConstrainFlags = 0x4C; // bit 0 = bConstrainAspectRatio

FovChanger::FovChanger(GameThread& gameThread, void* calculateProjectionMatrixGivenView) : m_gameThread(gameThread)
{
    if (!calculateProjectionMatrixGivenView)
        return;
    m_hook = std::make_shared<ProjectionHook>(
        calculateProjectionMatrixGivenView,
        [this](ProjectionHook::Function original, void* view, uint8_t constraint, void* a, void* b) {
            if (m_enabled) { // 0x180021d20
                if (m_wantedFOV != -1.0f) {
                    unreal::Field<float>(view, ViewInfoFOV) = m_wantedFOV;
                    uint8_t& flags = unreal::Field<uint8_t>(view, ViewInfoConstrainFlags);
                    flags = (flags & ~1) | (m_unlockAspectRatio ? 0 : 1);
                }
                if (m_cameraAspectRatio != -1.0f)
                    unreal::Field<float>(view, ViewInfoAspectRatio) = m_cameraAspectRatio;
            }
            original(view, constraint, a, b);
        });
}

void FovChanger::Load(const YAML::Node& section)
{
    m_enabled = Get(section, "IsEnabled", false);
    m_preserveYFOV = Get(section, "PreserveYFOV", false);
    m_unlockAspectRatio = Get(section, "UnlockAspectRatio", false);
    m_cameraAspectRatio = Get(section, "CameraAspectRatio", -1.0f);
    m_wantedFOV = Get(section, "WantedFOV", -1.0f);
    if (m_unlockAspectRatio)
        ApplyAspectRatioConstraint();
    if (m_preserveYFOV)
        ApplyPreserveYFOV();
}

void FovChanger::Save(YAML::Node section) const
{
    section["IsEnabled"] = m_enabled;
    section["PreserveYFOV"] = m_preserveYFOV;
    section["UnlockAspectRatio"] = m_unlockAspectRatio;
    section["CameraAspectRatio"] = m_cameraAspectRatio;
    section["WantedFOV"] = m_wantedFOV;
}

// "Black bars fix": UCameraComponent::SetConstraintAspectRatio(!unlock) on every camera.
void FovChanger::ApplyAspectRatioConstraint()
{
    m_gameThread.Run([constrain = !m_unlockAspectRatio] {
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
    ImGui::Checkbox("Enabled", &m_enabled);
    ImGui::PushItemWidth(ImGui::GetFontSize() * 4.0f);
    {
        DisabledScope disabled(!m_enabled);
        if (ImGui::Checkbox("Black bars fix", &m_unlockAspectRatio))
            ApplyAspectRatioConstraint();
        HelpMarker("Don't constraint aspect ratio to 16:9 and 21:9. Useful if you play on a monitor that isn't using "
                   "one of those aspect ratios.");
        if (ImGui::Checkbox("Preserve Y FOV", &m_preserveYFOV))
            ApplyPreserveYFOV();
        HelpMarker("Preserves vertical FOV. When you set FOV on one aspect ratio and then change to a different "
                   "aspect ratio, the game will preserve vertical FOV and change the horizontal FOV, instead of zooming "
                   "in and out on different aspect ratio monitors");
        ImGui::InputFloat("FOV", &m_wantedFOV, 0.0f, 0.0f, "%.3f");
        ImGui::InputFloat("Camera Aspect Ratio", &m_cameraAspectRatio, 0.0f, 0.0f, "%.3f");
        HelpMarker("Set aspect ratio for the camera\nSet to -1 to not apply it.");
    }
    ImGui::PopItemWidth();
}

} // namespace overlay
