#include "game/Materials.h"

#include <cstring>

#include "core/Log.h"

namespace overlay::materials {

using unreal::Field;
using unreal::UObject;

namespace {

constexpr uint16_t ThinTranslucent = 1u << 11; // EMaterialShadingModel MSM_ThinTranslucent
constexpr int MaxParameters = 256;

struct Layout {
    int Parent = -1, Scalars = -1, ScalarSize = 0, Vectors = -1, VectorSize = 0; // MaterialInstance
    int BlendMode = -1, ShadingModels = -1;                                     // Material
    // An array element starts with FMaterialParameterInfo: FName, association, index (16 bytes), then the value.
    static constexpr int Value = 16;
};

const Layout& Offsets()
{
    static const Layout layout = [] {
        Layout o;
        const unreal::UClass* base = unreal::FindClass("MaterialInterface");
        for (const unreal::PropertyInfo& p : unreal::PropertiesOf(unreal::FindClass("MaterialInstance"), base)) {
            if (p.Name == "Parent")
                o.Parent = p.Offset;
            else if (p.Name == "ScalarParameterValues")
                o.Scalars = p.Offset, o.ScalarSize = p.InnerSize;
            else if (p.Name == "VectorParameterValues")
                o.Vectors = p.Offset, o.VectorSize = p.InnerSize;
        }
        for (const unreal::PropertyInfo& p : unreal::PropertiesOf(unreal::FindClass("Material"), base)) {
            if (p.Name == "BlendMode")
                o.BlendMode = p.Offset;
            else if (p.Name == "ShadingModels")
                o.ShadingModels = p.Offset;
        }
        LOG_F(INFO, "Material layout: Parent +0x%X, scalars +0x%X (%d bytes each), vectors +0x%X (%d), BlendMode +0x%X, "
                    "ShadingModels +0x%X", o.Parent, o.Scalars, o.ScalarSize, o.Vectors, o.VectorSize, o.BlendMode,
              o.ShadingModels);
        return o;
    }();
    return layout;
}

// A UFunction's parameter offsets, from the engine's reflection.
struct Call {
    unreal::FunctionRef& Function;
    std::vector<unreal::PropertyInfo> Parameters;

    int Offset(const char* name, int size) const
    {
        for (const unreal::PropertyInfo& p : Parameters)
            if (p.Name == name)
                return p.ElementSize == size ? p.Offset : -1;
        return -1;
    }
};

std::vector<unreal::PropertyInfo> ParametersOf(const char* cls, const char* function)
{
    const unreal::UClass* owner = unreal::FindClass(cls);
    const unreal::UFunction* f = owner ? unreal::FindFunction(owner, function) : nullptr;
    return f ? unreal::PropertiesOf(f, nullptr) : std::vector<unreal::PropertyInfo> {};
}

} // namespace

bool Available()
{
    const Layout& o = Offsets();
    return o.Parent >= 0 && o.Vectors >= 0 && o.Scalars >= 0 && o.ShadingModels >= 0 && o.VectorSize >= Layout::Value + 16
           && o.ScalarSize >= Layout::Value + 4;
}

bool IsInstance(const UObject* material)
{
    static const unreal::UClass* cls = unreal::FindClass("MaterialInstance");
    return material && cls && unreal::IsA(material, cls);
}

bool IsDynamic(const UObject* material)
{
    static const unreal::UClass* cls = unreal::FindClass("MaterialInstanceDynamic");
    return material && cls && unreal::IsA(material, cls);
}

UObject* Parent(const UObject* instance)
{
    return IsInstance(instance) && Offsets().Parent >= 0 ? Field<UObject*>(instance, Offsets().Parent) : nullptr;
}

UObject* Base(UObject* material)
{
    static const unreal::UClass* cls = unreal::FindClass("Material");
    for (int depth = 0; material && depth < 16; ++depth, material = Parent(material))
        if (cls && unreal::IsA(material, cls))
            return material;
    return nullptr;
}

int BlendMode(const UObject* base)
{
    return base && Offsets().BlendMode >= 0 ? Field<uint8_t>(base, Offsets().BlendMode) : -1;
}

uint16_t ShadingModels(const UObject* base)
{
    return base && Offsets().ShadingModels >= 0 ? Field<uint16_t>(base, Offsets().ShadingModels) : 0;
}

bool IsThinTranslucent(UObject* material)
{
    return ShadingModels(Base(material)) & ThinTranslucent;
}

std::vector<VectorParameter> VectorParameters(const UObject* instance)
{
    std::vector<VectorParameter> result;
    if (!IsInstance(instance) || !Available())
        return result;
    const auto& array = Field<unreal::TArray<uint8_t>>(instance, Offsets().Vectors);
    for (int i = 0; i < array.Num && i < MaxParameters; ++i) {
        const uint8_t* e = array.Data + size_t(i) * Offsets().VectorSize;
        VectorParameter p;
        std::memcpy(&p.Name, e, sizeof(p.Name));
        std::memcpy(&p.Value, e + Layout::Value, sizeof(p.Value));
        result.push_back(p);
    }
    return result;
}

std::vector<ScalarParameter> ScalarParameters(const UObject* instance)
{
    std::vector<ScalarParameter> result;
    if (!IsInstance(instance) || !Available())
        return result;
    const auto& array = Field<unreal::TArray<uint8_t>>(instance, Offsets().Scalars);
    for (int i = 0; i < array.Num && i < MaxParameters; ++i) {
        const uint8_t* e = array.Data + size_t(i) * Offsets().ScalarSize;
        ScalarParameter p;
        std::memcpy(&p.Name, e, sizeof(p.Name));
        std::memcpy(&p.Value, e + Layout::Value, sizeof(p.Value));
        result.push_back(p);
    }
    return result;
}

UObject* CreateDynamicInstance(UObject* component, int slot, UObject* source)
{
    static unreal::FunctionRef ref { "PrimitiveComponent", "CreateDynamicMaterialInstance" };
    static const Call call { ref, ParametersOf("PrimitiveComponent", "CreateDynamicMaterialInstance") };
    const int index = call.Offset("ElementIndex", 4), material = call.Offset("SourceMaterial", 8),
              name = call.Offset("OptionalName", 8), result = call.Offset("ReturnValue", 8);
    if (index < 0 || material < 0 || name < 0 || result < 0)
        return nullptr;
    alignas(16) uint8_t params[128] {}; // OptionalName stays NAME_None (all zero)
    std::memcpy(params + index, &slot, 4);
    std::memcpy(params + material, &source, 8);
    if (!unreal::CallFunction(component, ref, params))
        return nullptr;
    UObject* created = nullptr;
    std::memcpy(&created, params + result, 8);
    return created;
}

bool SetVectorParameter(UObject* dynamicInstance, uint64_t name, const unreal::FLinearColor& value)
{
    static unreal::FunctionRef ref { "MaterialInstanceDynamic", "SetVectorParameterValue" };
    static const Call call { ref, ParametersOf("MaterialInstanceDynamic", "SetVectorParameterValue") };
    const int nameAt = call.Offset("ParameterName", 8), valueAt = call.Offset("Value", 16);
    if (!IsDynamic(dynamicInstance) || nameAt < 0 || valueAt < 0)
        return false;
    alignas(16) uint8_t params[64] {};
    std::memcpy(params + nameAt, &name, 8);
    std::memcpy(params + valueAt, &value, 16);
    return unreal::CallFunction(dynamicInstance, ref, params);
}

} // namespace overlay::materials
