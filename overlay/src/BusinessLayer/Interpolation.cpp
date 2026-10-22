// Tekken8Overlay::BusinessLayer::Interpolation (ctor 0x180058d00 -> 0x1800231d0).
//
// Gameplay runs in fixed 60 Hz steps (TekkenGateway). When rendering faster, the camera and
// both characters would only move every few frames. Every step the mod shifts
// previous <- target <- (state the game just produced) and each rendered frame shows
// Lerp(previous, target, alpha), alpha = time since the last step * 60 (clamped to 0..1).
// The picture therefore lags the simulation by at most one step (interpolation, not
// extrapolation). Three things are interpolated, exactly as in the original:
//   camera POV       APlayerCameraManager::DoUpdateCamera post-hook        (0x180023e90)
//   actor transform  AActor::SetActorLocationAndRotation replacement      (0x180024140)
//   skeleton pose    USkeletalMeshComponent::PerformAnimationProcessing    (0x180024480 -> 0x1800244e0)

#include <imgui.h>

#include <algorithm>
#include <cmath>
#include <mutex>

#include "BusinessLayer/Mods.h"
#include "BusinessLayer/SettingsManager.h"
#include "BusinessLayer/TransformMath.h"
#include "Common/Diagnostics.h"
#include "Common/Log.h"
#include "DataAccess/Hook.h"
#include "DataAccess/Memory.h"
#include "View/Widgets.h"

namespace Tekken8Overlay::BusinessLayer {

using TekkenOverlayCommon::BusinessLayer::Get;
using TekkenOverlayCommon::DataAccess::Hook;
using TekkenOverlayCommon::DataAccess::IsReadable;
using T8SDK::Field;
using T8SDK::FRotator;
using T8SDK::FVector;
namespace Offsets = T8SDK::Offsets;
namespace Diag = TekkenOverlayCommon::Diagnostics;

namespace {

using Transform = Interpolation::Transform;
using TransformMath::TLerp;
using CameraHook = Hook<void(void* cameraManager, float deltaTime), 11>;
// bool AActor::SetActorLocationAndRotation(FVector, FRotator, bool, FHitResult*, ETeleportType)
using ActorHook = Hook<bool(void* actor, FVector location, FRotator rotation, bool sweep, void* hit, uint8_t teleport), 2>;
// void USkeletalMeshComponent::PerformAnimationProcessing(const USkeletalMesh*, UAnimInstance*,
//     bool bInDoEvaluation, TArray<FTransform>& OutSpaceBases, TArray<FTransform>& OutBoneSpaceTransforms,
//     FVector& OutRootBoneTranslation, FBlendedHeapCurve& OutCurve, FMeshAttributeContainer& OutAttributes)
using BoneHook = Hook<void(void* component, void* skeletalMesh, void* animInstance, bool evaluate,
                           T8SDK::TArray<Transform>* spaceBases, T8SDK::TArray<Transform>* boneSpaceTransforms,
                           FVector* rootBoneTranslation, void* curve, void* attributes),
                      3>;

// USkinnedMeshComponent component-space transform array the original seeds the bone caches from.
constexpr uintptr_t MeshComponentSpaceTransforms = 0x950;

void Shift(Interpolation::Track& track, const FVector& location, const FRotator& rotation)
{
    if (!track.Valid) {
        track.PreviousLocation = track.TargetLocation = location;
        track.PreviousRotation = track.TargetRotation = rotation;
        track.Valid = true;
    } else {
        track.PreviousLocation = track.TargetLocation;
        track.PreviousRotation = track.TargetRotation;
        track.TargetLocation = location;
        track.TargetRotation = rotation;
    }
    track.NewStep = false;
}

void CopyFrom(const T8SDK::TArray<Transform>& source, std::vector<Transform>& destination) // FUN_180023090
{
    destination.assign(source.Data, source.Data + std::max(source.Num, 0));
}

} // namespace

Interpolation::Interpolation(UnrealEngineGateway& engine, TekkenGateway& tekken, void* doUpdateCamera,
                             void* setActorLocationAndRotation, void* performAnimationProcessing)
    : m_tekken(tekken)
{
    tekken.FightStart.Connect([this, &engine] { engine.ExecuteOnGameThread([this] { OnFightStart(); }); });
    tekken.GameplayStep.Connect([this] { // 0x180024c80
        m_camera.NewStep = true;
        for (Track& track : m_characterTracks)
            track.NewStep = true;
        for (BoneTrack& track : m_boneTracks)
            track.NewStep = true;
    });

    if (doUpdateCamera)
        m_cameraHook = std::make_shared<CameraHook>(doUpdateCamera,
                                                    [this](CameraHook::Function original, void* manager, float dt) {
                                                        original(manager, dt);
                                                        if (m_enabled) {
                                                            Diag::ScopedCost cost(Diag::Cost::Camera);
                                                            InterpolateCamera(manager);
                                                        }
                                                    });

    if (setActorLocationAndRotation)
        m_actorHook = std::make_shared<ActorHook>(
            setActorLocationAndRotation,
            [this](ActorHook::Function original, void* actor, FVector location, FRotator rotation, bool sweep, void* hit,
                   uint8_t teleport) {
                {
                    Diag::ScopedCost cost(Diag::Cost::Actors); // overlay work only, not the game's original
                    for (size_t i = 0; m_enabled && i < m_characters.size(); ++i) {
                        if (actor != m_characters[i])
                            continue;
                        Track& track = m_characterTracks[i];
                        if (track.NewStep || !track.Valid)
                            Shift(track, location, rotation);
                        const float alpha = m_tekken.StepAlpha();
                        location = T8SDK::VLerp(track.PreviousLocation, track.TargetLocation, alpha);
                        rotation = T8SDK::RLerp(track.PreviousRotation, track.TargetRotation, alpha, true);
                        if (Diag::IsEnabled())
                            Diag::Fps().ActorInterpolations++;
                    }
                }
                return original(actor, location, rotation, sweep, hit, teleport);
            });

    // 0x180024480 is a post-listener: the engine has just evaluated the new pose into OutSpaceBases.
    if (performAnimationProcessing)
        m_boneHook = std::make_shared<BoneHook>(
            performAnimationProcessing,
            [this](BoneHook::Function original, void* component, void* mesh, void* anim, bool evaluate,
                   T8SDK::TArray<Transform>* spaceBases, T8SDK::TArray<Transform>* boneSpace, FVector* root,
                   void* curve, void* attributes) {
                original(component, mesh, anim, evaluate, spaceBases, boneSpace, root, curve, attributes);
                if (Diag::IsEnabled())
                    Diag::Fps().BoneHookCalls++;
                Diag::ScopedCost cost(Diag::Cost::Bones);
                if (!m_enabled || !component || !spaceBases)
                    return;
                for (size_t i = 0; i < m_meshes.size(); ++i)
                    if (component == m_meshes[i].load()) {
                        if (m_tekken.PlayersValidCached()) // FUN_180070310 (refreshed every gameplay step)
                            InterpolateBones(m_boneTracks[i], *spaceBases);
                        return;
                    }
            });
}

// 0x180023e90: the camera cache POV is written after DoUpdateCamera.
void Interpolation::InterpolateCamera(void* manager)
{
    if (!IsReadable(manager, Offsets::CameraCachePOVRotation + sizeof(FRotator)) || T8SDK::IsGamePaused())
        return;
    FVector& location = Field<FVector>(manager, Offsets::CameraCachePOVLocation);
    FRotator& rotation = Field<FRotator>(manager, Offsets::CameraCachePOVRotation);
    if (m_camera.NewStep || !m_camera.Valid)
        Shift(m_camera, location, rotation);
    const float alpha = m_tekken.StepAlpha();
    location = T8SDK::VLerp(m_camera.PreviousLocation, m_camera.TargetLocation, alpha);
    rotation = T8SDK::RLerp(m_camera.PreviousRotation, m_camera.TargetRotation, alpha, true);
    if (Diag::IsEnabled())
        Diag::Fps().CameraInterpolations++;
}

// FUN_1800244e0: resize the caches to the bone count; on a new 60 Hz step shift
// previous <- target <- engine pose; then write TLerp(previous, target, alpha) for every bone
// back into the engine's component-space array.
void Interpolation::InterpolateBones(BoneTrack& track, T8SDK::TArray<Transform>& spaceBases)
{
    const int count = spaceBases.Num;
    if (count <= 0 || !spaceBases.Data || !IsReadable(spaceBases.Data, count * sizeof(Transform)))
        return;

    std::lock_guard lock(track.Lock);
    track.Previous.resize(count, Transform {});
    track.Target.resize(count, Transform {});
    track.Output.resize(count, Transform {});

    if (track.NewStep.exchange(false)) {
        track.Previous = track.Target;
        CopyFrom(spaceBases, track.Target);
    }

    const float alpha = m_tekken.StepAlpha();
    for (int i = 0; i < count; ++i) {
        TLerp(track.Previous[i], track.Target[i], alpha, track.Output[i]);
        spaceBases.Data[i] = track.Output[i];
    }
    if (Diag::IsEnabled()) {
        Diag::Fps().BoneBlends++;
        Diag::Fps().BoneCount = count;
    }
}

// PolarisCharacterActor::GetMeshComponent (FUN_180077170), called through ProcessEvent.
static void* GetMeshComponent(void* character)
{
    struct {
        void* ReturnValue;
    } params { nullptr };
    static T8SDK::FunctionRef ref { "PolarisCharacterActor", "GetMeshComponent" };
    T8SDK::CallFunction(character, ref, &params);
    return params.ReturnValue;
}

// FUN_180024a10: find both PolarisCharacterActors (side index at +0x7AC), their mesh components,
// and seed the camera, actor and bone caches with the current state.
void Interpolation::OnFightStart()
{
    m_camera = {};
    m_characterTracks = {};
    m_characters = {};
    for (auto& mesh : m_meshes)
        mesh = nullptr;

    for (void* actor : T8SDK::GetAllObjectsOfClass(T8SDK::FindClass("PolarisCharacterActor"))) {
        if (!IsReadable(actor, Offsets::PolarisCharacterSide + 4))
            continue;
        const int side = Field<int>(actor, Offsets::PolarisCharacterSide);
        if (side != 0 && side != 1)
            continue;
        m_characters[side] = actor;
        void* mesh = GetMeshComponent(actor);

        BoneTrack& track = m_boneTracks[side];
        std::lock_guard lock(track.Lock);
        track.NewStep = false;
        track.Previous.clear();
        track.Target.clear();
        track.Output.clear();
        if (mesh && IsReadable(mesh, MeshComponentSpaceTransforms + sizeof(T8SDK::TArray<Transform>))) {
            const auto& transforms = Field<T8SDK::TArray<Transform>>(mesh, MeshComponentSpaceTransforms);
            if (transforms.Data && transforms.Num > 0
                && IsReadable(transforms.Data, transforms.Num * sizeof(Transform))) {
                CopyFrom(transforms, track.Previous);
                CopyFrom(transforms, track.Target);
                CopyFrom(transforms, track.Output);
            }
        }
        m_meshes[side] = mesh;
    }
    if (Diag::IsEnabled())
        LOG_F(INFO, "[fps-diag] fight start: P1 actor %p mesh %p (%zu bones), P2 actor %p mesh %p (%zu bones)",
              m_characters[0], m_meshes[0].load(), m_boneTracks[0].Target.size(), m_characters[1],
              m_meshes[1].load(), m_boneTracks[1].Target.size());
}

void Interpolation::Load(const YAML::Node& section)
{
    m_enabled = Get(section, "Enabled", true);
}

void Interpolation::Save(YAML::Node section) const
{
    section["Enabled"] = m_enabled;
}

// ModBaseView (0x18006ee10), shown inside the "FPS Unlocker" panel.
void Interpolation::DrawSettings()
{
    ImGui::Checkbox("Enable Interpolation", &m_enabled);
    TekkenOverlayCommon::View::HelpMarker("Enables interpolation of actors that need interpolation in-between gameplay "
                                          "updates: camera and character actors");
}

} // namespace Tekken8Overlay::BusinessLayer
