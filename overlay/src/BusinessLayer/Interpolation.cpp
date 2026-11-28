// Tekken8Overlay::BusinessLayer::Interpolation (ctor 0x180058d00 -> 0x1800231d0).
//
// Gameplay runs in fixed 60 Hz steps (TekkenGateway). Each hook records the state of the latest tick
// and shows Lerp(previous tick, latest tick, alpha), where alpha is the game clock's leftover time,
// published once per frame so every thread renders the same instant (rules: InterpolationHistory.h).
// The original used wall-clock time since the last step, computed per call. Hooks, as in the original:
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

using InterpolationHistory::Finite;
using InterpolationHistory::Sample;

} // namespace

Interpolation::Interpolation(UnrealEngineGateway& engine, TekkenGateway& tekken, void* doUpdateCamera,
                             void* setActorLocationAndRotation, void* performAnimationProcessing)
    : m_tekken(tekken)
{
    tekken.FightStart.Connect([this, &engine] { engine.ExecuteOnGameThread([this] { OnFightStart(); }); });
    tekken.GameplayStep.Connect([this] { // game thread
        const auto now = std::chrono::steady_clock::now();
        if (m_rescan.load(std::memory_order_relaxed) && now - m_lastRescan >= std::chrono::seconds(1)) {
            m_lastRescan = now;
            OnFightStart();
        }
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
                    const auto frame = m_tekken.Visual();
                    for (size_t i = 0; m_enabled && frame.Tick != 0 && i < m_characters.size(); ++i) {
                        if (actor != m_characters[i])
                            continue;
                        Track& track = m_characterTracks[i];
                        if (!CharacterAlive(i)) { // freed; this address now belongs to another object
                            m_characters[i] = nullptr;
                            track.Tick = 0;
                            m_rescan = true;
                            continue;
                        }
                        // Sweeps, physics resets and bad values are left to the game; history restarts.
                        if (sweep || teleport == 2 /*ETeleportType::ResetPhysics*/ || !Finite(location)
                            || !Finite(rotation)) {
                            track.Tick = 0;
                            continue;
                        }
                        Sample(track, frame, location, rotation);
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
                const auto start = m_tekken.Visual();
                original(component, mesh, anim, evaluate, spaceBases, boneSpace, root, curve, attributes);
                if (Diag::IsEnabled())
                    Diag::Fps().BoneHookCalls++;
                Diag::ScopedCost cost(Diag::Cost::Bones);
                if (!m_enabled || !component || !spaceBases)
                    return;
                for (size_t i = 0; i < m_meshes.size(); ++i)
                    if (component == m_meshes[i].load()) {
                        if (!MeshAlive(i, component)) {
                            m_rescan = true;
                            return;
                        }
                        // A step that finished during this evaluation makes the pose belong to neither tick.
                        const auto frame = m_tekken.Visual();
                        if (m_tekken.PlayersValidCached() && frame.Tick == start.Tick) // FUN_180070310
                            InterpolateBones(m_boneTracks[i], *spaceBases, mesh, anim, evaluate, frame);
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
    const auto frame = m_tekken.Visual();
    if (frame.Tick == 0 || !Finite(location) || !Finite(rotation)) {
        m_camera.Tick = 0;
        return;
    }
    Sample(m_camera, frame, location, rotation);
    if (Diag::IsEnabled())
        Diag::Fps().CameraInterpolations++;
}

// FUN_1800244e0: resize the caches to the bone count; on a new 60 Hz step shift
// previous <- target <- engine pose; then write TLerp(previous, target, alpha) for every bone
// back into the engine's component-space array.
void Interpolation::InterpolateBones(BoneTrack& track, T8SDK::TArray<Transform>& spaceBases, const void* mesh,
                                     const void* animation, bool evaluated, TekkenGateway::VisualFrame frame)
{
    const int count = spaceBases.Num;
    if (count <= 0 || !spaceBases.Data || !IsReadable(spaceBases.Data, count * sizeof(Transform)))
        return;
    std::lock_guard lock(track.Lock);
    if (InterpolationHistory::UpdatePose(track.History, spaceBases.Data, count, mesh, animation, evaluated, frame)
        && Diag::IsEnabled()) {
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
bool Interpolation::CharacterAlive(size_t side) const
{
    return m_characters[side] && T8SDK::ObjectAt(m_characterSlots[side]) == m_characters[side];
}

bool Interpolation::MeshAlive(size_t side, const void* mesh) const
{
    return T8SDK::ObjectAt(m_meshSlots[side].load(std::memory_order_relaxed)) == mesh;
}

// Also runs when a fighter or mesh disappeared mid-match (m_rescan).
void Interpolation::OnFightStart()
{
    m_rescan = false;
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
        m_characterSlots[side] = Field<uint32_t>(actor, Offsets::InternalIndex);
        void* mesh = GetMeshComponent(actor);
        if (mesh)
            m_meshSlots[side] = Field<uint32_t>(mesh, Offsets::InternalIndex);

        BoneTrack& track = m_boneTracks[side];
        std::lock_guard lock(track.Lock);
        track.History = {}; // the first fresh pose restarts the history
        m_meshes[side] = mesh;
    }
    if (Diag::IsEnabled())
        LOG_F(INFO, "[fps-diag] fight start: P1 actor %p mesh %p, P2 actor %p mesh %p", m_characters[0],
              m_meshes[0].load(), m_characters[1], m_meshes[1].load());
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
