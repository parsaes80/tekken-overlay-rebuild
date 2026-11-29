#include "mods/PerformanceTweaks.h"

#include <imgui.h>

#include "core/Log.h"
#include "core/Memory.h"
#include "core/SettingsFile.h"
#include "game/Unreal.h"
#include "menu/Widgets.h"

namespace overlay {

using unreal::Field;
using unreal::ObjectsOf;

constexpr uintptr_t SkeletalMeshClothFlags = 0xAAA;  // |= 4

PerformanceTweaks::PerformanceTweaks(GameThread& gameThread, Gameplay& gameplay, void* staticLoadObject)
    : m_gameThread(gameThread), m_staticLoadObject(staticLoadObject)
{
    gameplay.FightStart.Connect([this] { ApplyAtFightStart(); });
}

void PerformanceTweaks::Load(const YAML::Node& section)
{
    m_simplifiedStage = Get(section, "ShouldCreateSimplifiedStage", false);
    m_defaultMaterials = Get(section, "ShouldReplaceAllMaterialsWithDefaultMaterial", false);
    m_disableAllLights = Get(section, "ShouldDisableAllLights", false);
    m_disableClothPhysics = Get(section, "ShouldDisableClothPhysics", false);
    m_disableEffects = Get(section, "ShouldDisableEffects", false);
    m_disableCameraShakes = Get(section, "ShouldDisableCameraShakes", false);
}

void PerformanceTweaks::Save(YAML::Node section) const
{
    section["ShouldCreateSimplifiedStage"] = m_simplifiedStage;
    section["ShouldReplaceAllMaterialsWithDefaultMaterial"] = m_defaultMaterials;
    section["ShouldDisableAllLights"] = m_disableAllLights;
    section["ShouldDisableClothPhysics"] = m_disableClothPhysics;
    section["ShouldDisableEffects"] = m_disableEffects;
    section["ShouldDisableCameraShakes"] = m_disableCameraShakes;
}

void PerformanceTweaks::ApplyAtFightStart()
{
    auto destroyAll = [](const char* className) {
        for (void* actor : ObjectsOf(className))
            if (IsReadable(actor, 0x298) && (Field<uint8_t>(actor, 0xB) & 0x30) == 0)
                unreal::DestroyActor(actor);
    };

    if (m_disableEffects)
        m_gameThread.Run([destroyAll] { destroyAll("PolarisEffectManager"); });
    if (m_disableCameraShakes)
        m_gameThread.Run([destroyAll] { destroyAll("PolarisDramaManager"); });

    if (m_defaultMaterials && m_staticLoadObject)
        m_gameThread.Run([load = m_staticLoadObject] {
            using StaticLoadObjectFn = void* (*)(void* cls, void* outer, const wchar_t* name, const wchar_t* file,
                                                 uint32_t flags, void* sandbox, bool reconcile, void* context);
            void* material = reinterpret_cast<StaticLoadObjectFn>(load)(
                unreal::FindClass("Material"), nullptr, L"/Engine/EngineMaterials/DefaultMaterial.DefaultMaterial",
                nullptr, 0, nullptr, true, nullptr);
            if (!material)
                return;
            for (void* mesh : ObjectsOf("MeshComponent"))
                for (int i = 0, n = unreal::GetNumMaterials(mesh); i < n; ++i)
                    unreal::SetMaterial(mesh, i, material);
        });

    if (m_disableAllLights)
        m_gameThread.Run([] {
            for (void* light : ObjectsOf("LightComponent"))
                unreal::SetVisibility(light, false, true);
        });

    if (m_disableClothPhysics)
        m_gameThread.Run([] {
            for (void* mesh : ObjectsOf("SkeletalMeshComponent")) {
                Field<uint8_t>(mesh, SkeletalMeshClothFlags) |= 4;
                unreal::SuspendClothingSimulation(mesh);
                unreal::SetAllBodiesSimulatePhysics(mesh, false);
            }
        });

    if (m_simplifiedStage)
        LOG_F(WARNING, "Simplified stages are not reconstructed (geometry tables were not recovered).");
}

// The other switches exist in the settings file but have no checkbox, as in the original.
void PerformanceTweaks::DrawSettings()
{
    {
        DisabledScope notRebuilt(true); // the per-stage geometry tables were not recovered
        ImGui::Checkbox("Simplified Stages", &m_simplifiedStage);
    }
    HelpMarker("Removes unnecessary objects from the level. Can help to increase FPS and reduce frame drops.\nAt the "
               "moment only some stages are supported. In the near future support for other stages will be added\n"
               "(Not available in this rebuild.)");
    ImGui::Checkbox("Replace All Materials With Default Material", &m_defaultMaterials);
    HelpMarker("Replaces all materials in the world with the default materials. Can help to increase FPS and reduce "
               "frame drops.");
    ImGui::Checkbox("Disable Effects", &m_disableEffects);
    HelpMarker("Removes effects from hits. Can help to increase FPS and reduce frame drops. Quick select stops working "
               "in T8 with this option enabled.");
}

} // namespace overlay
