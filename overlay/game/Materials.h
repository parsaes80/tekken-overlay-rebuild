#pragma once
// Materials read through the engine's reflection: parent chains, the parameters an instance overrides, the base
// material's shading, and the dynamic-instance functions the engine offers at runtime. Game thread only.

#include <cstdint>
#include <vector>

#include "game/Unreal.h"

namespace overlay::materials {

struct VectorParameter {
    uint64_t Name; // FName
    unreal::FLinearColor Value;
};

struct ScalarParameter {
    uint64_t Name; // FName
    float Value;
};

bool Available(); // this engine's layout was recognised
bool IsInstance(const unreal::UObject* material);
bool IsDynamic(const unreal::UObject* material);
unreal::UObject* Parent(const unreal::UObject* instance); // nullptr for a base material
unreal::UObject* Base(unreal::UObject* material);         // the UMaterial at the end of the parent chain
int BlendMode(const unreal::UObject* base);               // EBlendMode, -1 if unknown
uint16_t ShadingModels(const unreal::UObject* base);      // bit n = EMaterialShadingModel n
bool IsThinTranslucent(unreal::UObject* material);

// The parameters this instance overrides itself; its parents may override others.
std::vector<VectorParameter> VectorParameters(const unreal::UObject* instance);
std::vector<ScalarParameter> ScalarParameters(const unreal::UObject* instance);

// UPrimitiveComponent::CreateDynamicMaterialInstance: a new dynamic instance of source, put into the slot.
unreal::UObject* CreateDynamicInstance(unreal::UObject* component, int slot, unreal::UObject* source);
bool SetVectorParameter(unreal::UObject* dynamicInstance, uint64_t name, const unreal::FLinearColor& value);

} // namespace overlay::materials
