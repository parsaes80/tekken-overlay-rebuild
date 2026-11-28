#include "DataAccess/UnrealEngine.h"

#include <map>
#include <mutex>

#include "Common/Log.h"
#include "DataAccess/Memory.h"

namespace T8SDK {

using namespace Offsets;
using TekkenOverlayCommon::DataAccess::IsReadable;

EngineGlobals& Globals()
{
    static EngineGlobals globals;
    return globals;
}

void* GetEngine()
{
    return Globals().GEngine ? *Globals().GEngine : nullptr;
}

uint32_t ObjectCount()
{
    return Globals().GObjects ? Field<uint32_t>(Globals().GObjects, NumElements) : 0;
}

UObject* ObjectAt(uint32_t index)
{
    void* array = Globals().GObjects;
    if (!array)
        return nullptr;
    auto chunks = Field<uint8_t**>(array, ObjectsChunks);
    if (!chunks || index >= Field<uint32_t>(array, NumElements))
        return nullptr;
    if (index / ElementsPerChunk >= Field<uint32_t>(array, NumChunks))
        return nullptr;
    uint8_t* chunk = chunks[index / ElementsPerChunk];
    if (!chunk)
        return nullptr;
    return *reinterpret_cast<UObject**>(chunk + (index % ElementsPerChunk) * ObjectItemSize);
}

void ForEachObject(const std::function<bool(UObject*)>& visitor)
{
    if (!Globals().GObjects)
        return;
    const uint32_t count = Field<uint32_t>(Globals().GObjects, NumElements);
    for (uint32_t i = 0; i < count; ++i)
        if (UObject* object = ObjectAt(i); object && !visitor(object))
            return;
}

// FName::AppendString(FString&) appends into the caller's FString. Giving it a
// pre-sized buffer keeps it from reallocating with the engine allocator.
std::string GetName(const UObject* object)
{
    if (!object || !Globals().AppendString)
        return {};
    wchar_t buffer[1024];
    FString out;
    out.Data = buffer;
    out.Num = 0;
    out.Max = 1024;
    using AppendStringFn = void (*)(const void* name, FString& out);
    reinterpret_cast<AppendStringFn>(Globals().AppendString)(
        reinterpret_cast<const uint8_t*>(object) + NamePrivate, out);
    if (out.Data != buffer) // engine had to grow it; don't free engine memory
        return {};
    std::string result;
    for (int i = 0; i < out.Num && buffer[i]; ++i)
        result.push_back(static_cast<char>(buffer[i]));
    // FUN_1800062c0 returns the part after the last '/'.
    if (size_t slash = result.rfind('/'); slash != std::string::npos)
        result.erase(0, slash + 1);
    return result;
}

std::string GetClassName(const UObject* object)
{
    return object ? GetName(Field<UClass*>(object, ClassPrivate)) : std::string();
}

bool IsA(const UObject* object, const UClass* cls)
{
    for (auto current = Field<UClass*>(object, ClassPrivate); current; current = Field<UClass*>(current, SuperStruct))
        if (current == cls)
            return true;
    return false;
}

UClass* FindClass(const std::string& name, bool warnIfMissing)
{
    // Like the original's class getters (e.g. FUN_18001d750), remember the class's GObjects index
    // and FName rather than trusting the pointer: Blueprint classes (BP_*_C) are unloaded with
    // their level and come back as a new object, so a raw cached pointer goes stale.
    struct Entry {
        uint32_t Index;
        uint64_t Name;
    };
    static std::mutex mutex;
    static std::map<std::string, Entry> cache;
    std::lock_guard lock(mutex);
    if (auto it = cache.find(name); it != cache.end()) {
        if (UObject* object = ObjectAt(it->second.Index); object && Field<uint64_t>(object, NamePrivate) == it->second.Name)
            return object;
        cache.erase(it);
    }

    UClass* found = nullptr;
    ForEachObject([&](UObject* object) {
        UClass* cls = Field<UClass*>(object, ClassPrivate);
        if (cls && (Field<uint64_t>(cls, ClassCastFlags) & CASTCLASS_UClass) && GetName(object) == name) {
            found = object;
            return false;
        }
        return true;
    });
    if (found)
        cache[name] = { Field<uint32_t>(found, InternalIndex), Field<uint64_t>(found, NamePrivate) };
    else if (warnIfMissing)
        LOG_F(WARNING, "Class %s not found", name.c_str());
    return found;
}

UObject* GetDefaultObject(const UClass* cls)
{
    return cls ? Field<UObject*>(cls, ClassDefaultObject) : nullptr;
}

std::vector<UObject*> GetAllObjectsOfClass(const UClass* cls, bool skipDefaultObjects)
{
    std::vector<UObject*> result;
    if (!cls)
        return result;
    ForEachObject([&](UObject* object) {
        if (IsA(object, cls) && !(skipDefaultObjects && (Field<uint32_t>(object, ObjectFlags) & 0x10 /*RF_ClassDefaultObject*/)))
            result.push_back(object);
        return true;
    });
    return result;
}

UFunction* FindFunction(const UClass* cls, const std::string& functionName)
{
    for (const UClass* current = cls; current; current = Field<UClass*>(current, SuperStruct))
        for (auto field = Field<UObject*>(current, Children); field; field = Field<UObject*>(field, FieldNext))
            if ((Field<uint64_t>(Field<UClass*>(field, ClassPrivate), ClassCastFlags) & 0x80000 /*CASTCLASS_UFunction*/)
                && GetName(field) == functionName)
                return field;
    return nullptr;
}

void ProcessEvent(UObject* object, UFunction* function, void* params)
{
    using ProcessEventFn = void (*)(UObject*, UFunction*, void*);
    auto vtable = *reinterpret_cast<ProcessEventFn**>(object);
    uint32_t& flags = Field<uint32_t>(function, FunctionFlags);
    const uint32_t saved = flags;
    flags |= FUNC_Native;
    vtable[ProcessEventIndex](object, function, params);
    flags = saved;
}

namespace {

UFunction* Resolve(FunctionRef& ref)
{
    if (ref.Resolved.load(std::memory_order_acquire))
        return ref.Function.load(std::memory_order_relaxed);

    static std::mutex mutex; // only taken until each call site has resolved once
    std::lock_guard lock(mutex);
    if (!ref.Resolved.load(std::memory_order_relaxed)) {
        // Like the original's per-wrapper globals, a miss is remembered (no repeated object walks).
        UClass* cls = FindClass(ref.ClassName);
        UFunction* function = cls ? FindFunction(cls, ref.FunctionName) : nullptr;
        if (!function)
            LOG_F(WARNING, "Function %s::%s not found", ref.ClassName, ref.FunctionName);
        ref.Function.store(function, std::memory_order_relaxed);
        ref.DefaultObject.store(GetDefaultObject(cls), std::memory_order_relaxed);
        ref.Resolved.store(true, std::memory_order_release);
    }
    return ref.Function.load(std::memory_order_relaxed);
}

} // namespace

bool CallFunction(UObject* object, FunctionRef& ref, void* params)
{
    UFunction* function = Resolve(ref);
    if (!function)
        return false;
    if (!object) {
        object = ref.DefaultObject.load(std::memory_order_relaxed);
        if (!object)
            return false;
    } else if (!IsReadable(object, 0x28)) {
        return false;
    }
    ProcessEvent(object, function, params);
    return true;
}

void* GetGameViewport()
{
    void* engine = GetEngine();
    return engine ? Field<void*>(engine, EngineGameViewport) : nullptr;
}

void* GetWorld()
{
    void* viewport = GetGameViewport();
    return viewport ? Field<void*>(viewport, ViewportWorld) : nullptr;
}

UObject* GetPlayerController(int index)
{
    struct {
        void* WorldContextObject;
        int32_t PlayerIndex;
        UObject* ReturnValue;
    } params { GetWorld(), index, nullptr };
    static FunctionRef ref { "GameplayStatics", "GetPlayerController" };
    CallFunction(nullptr, ref, &params);
    return params.ReturnValue;
}

bool IsGamePaused()
{
    struct {
        void* WorldContextObject;
        bool ReturnValue;
    } params { GetWorld(), false };
    static FunctionRef ref { "GameplayStatics", "IsGamePaused" };
    CallFunction(nullptr, ref, &params);
    return params.ReturnValue;
}

void ExecuteConsoleCommand(const std::wstring& command)
{
    struct {
        void* WorldContextObject;
        FString Command;
        UObject* SpecificPlayer;
    } params { GetWorld(), FString(command), GetPlayerController(0) };
    LOG_F(INFO, "Console: %ls", command.c_str());
    static FunctionRef ref { "KismetSystemLibrary", "ExecuteConsoleCommand" };
    CallFunction(nullptr, ref, &params);
}

UObject* SpawnObject(UClass* cls, UObject* outer)
{
    struct {
        UClass* ObjectClass;
        UObject* Outer;
        UObject* ReturnValue;
    } params { cls, outer, nullptr };
    static FunctionRef ref { "GameplayStatics", "SpawnObject" };
    CallFunction(nullptr, ref, &params);
    return params.ReturnValue;
}

void SetVisibility(UObject* component, bool visible, bool propagate)
{
    struct {
        bool NewVisibility, PropagateToChildren;
    } params { visible, propagate };
    static FunctionRef ref { "SceneComponent", "SetVisibility" };
    CallFunction(component, ref, &params);
}

void SetHiddenInGame(UObject* component, bool hidden, bool propagate)
{
    struct {
        bool NewHidden, PropagateToChildren;
    } params { hidden, propagate };
    static FunctionRef ref { "SceneComponent", "SetHiddenInGame" };
    CallFunction(component, ref, &params);
}

float GetWidgetRenderOpacity(UObject* widget)
{
    struct {
        float ReturnValue;
    } params { -1.0f };
    static FunctionRef ref { "Widget", "GetRenderOpacity" };
    CallFunction(widget, ref, &params);
    return params.ReturnValue;
}

void SetWidgetRenderOpacity(UObject* widget, float opacity)
{
    struct {
        float InOpacity;
    } params { opacity };
    static FunctionRef ref { "Widget", "SetRenderOpacity" };
    CallFunction(widget, ref, &params);
}

bool IsAnyWidgetAnimationPlaying(UObject* userWidget)
{
    struct {
        bool ReturnValue;
    } params { false };
    static FunctionRef ref { "UserWidget", "IsAnyAnimationPlaying" };
    CallFunction(userWidget, ref, &params);
    return params.ReturnValue;
}

ESlateVisibility GetWidgetVisibility(UObject* widget)
{
    struct {
        ESlateVisibility ReturnValue;
    } params { ESlateVisibility::Visible };
    static FunctionRef ref { "Widget", "GetVisibility" };
    CallFunction(widget, ref, &params);
    return params.ReturnValue;
}

void SetWidgetVisibility(UObject* widget, ESlateVisibility visibility)
{
    struct {
        ESlateVisibility InVisibility;
    } params { visibility };
    static FunctionRef ref { "Widget", "SetVisibility" };
    CallFunction(widget, ref, &params);
}

void DestroyActor(UObject* actor)
{
    static FunctionRef ref { "Actor", "K2_DestroyActor" };
    CallFunction(actor, ref, nullptr);
}

int GetNumMaterials(UObject* component)
{
    struct {
        int32_t ReturnValue;
    } params { 0 };
    static FunctionRef ref { "PrimitiveComponent", "GetNumMaterials" };
    CallFunction(component, ref, &params);
    return params.ReturnValue;
}

void SetMaterial(UObject* component, int index, UObject* material)
{
    struct {
        int32_t ElementIndex;
        UObject* Material;
    } params { index, material };
    static FunctionRef ref { "PrimitiveComponent", "SetMaterial" };
    CallFunction(component, ref, &params);
}

void SetConstraintAspectRatio(UObject* camera, bool constrain)
{
    struct {
        bool Constrain;
    } params { constrain };
    static FunctionRef ref { "CameraComponent", "SetConstraintAspectRatio" };
    CallFunction(camera, ref, &params);
}

void SuspendClothingSimulation(UObject* component)
{
    static FunctionRef ref { "SkeletalMeshComponent", "SuspendClothingSimulation" };
    CallFunction(component, ref, nullptr);
}

void SetAllBodiesSimulatePhysics(UObject* component, bool simulate)
{
    struct {
        bool Simulate;
    } params { simulate };
    static FunctionRef ref { "SkeletalMeshComponent", "SetAllBodiesSimulatePhysics" };
    CallFunction(component, ref, &params);
}





} // namespace T8SDK
