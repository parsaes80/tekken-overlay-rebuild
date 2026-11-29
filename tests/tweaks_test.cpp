// Lights, default materials, effects and FOV against a small fake Unreal: objects, names, reflection, ProcessEvent.

#include <cstdio>
#include <cstring>
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include <windows.h>

#include <yaml-cpp/yaml.h>

#include "core/Paths.h"
#include "game/Gameplay.h"
#include "game/GameThread.h"
#include "game/ObjectScanner.h"
#include "game/Unreal.h"
#include "mods/FovChanger.h"
#include "mods/Lights.h"
#include "mods/PerformanceTweaks.h"
#include "mods/ShowFlags.h"

using namespace overlay;
namespace O = unreal::Offsets;
using unreal::Field;
using unreal::FLinearColor;

void ImGui_ImplDX12_InvalidateDeviceObjects() {}

static int g_failures = 0;

static void Check(bool ok, const char* what)
{
    std::printf("%s %s\n", ok ? "PASS" : "FAIL", what);
    g_failures += !ok;
}

// ---- the fake engine ---------------------------------------------------------------------------------------------

constexpr uint32_t MaxObjects = 512;
static std::vector<std::string> g_names { "None" };
static uint8_t g_chunk[MaxObjects * O::ObjectItemSize];
static uint8_t* g_chunks[1] = { g_chunk };
static uint8_t g_objectArray[0x40];
static std::map<void*, FLinearColor> g_lightColors;
static std::map<void*, bool> g_visible;
static std::map<void*, std::vector<void*>> g_materials;
static std::map<void*, void*> g_meshMaterial; // what a null override falls back to

static uint64_t Name(const std::string& text)
{
    for (size_t i = 0; i < g_names.size(); ++i)
        if (g_names[i] == text)
            return i;
    g_names.push_back(text);
    return g_names.size() - 1;
}

static void AppendString(const void* name, unreal::FString& out)
{
    const std::string& text = g_names[*static_cast<const uint64_t*>(name)];
    for (char c : text)
        out.Data[out.Num++] = static_cast<wchar_t>(c);
    out.Data[out.Num++] = 0;
}

static uint8_t& Channels(void* light) { return Field<uint8_t>(light, 0x31C); }

static void ProcessEvent(void* object, void* function, void* params)
{
    const std::string name = unreal::GetName(function);
    auto* bytes = static_cast<uint8_t*>(params);
    if (name == "SetLightColor")
        g_lightColors[object] = *static_cast<FLinearColor*>(params);
    else if (name == "GetLightColor")
        *static_cast<FLinearColor*>(params) = g_lightColors[object];
    else if (name == "SetLightingChannels")
        Channels(object) = static_cast<uint8_t>(bytes[0] | bytes[1] << 1 | bytes[2] << 2);
    else if (name == "SetAffectTranslucentLighting")
        Field<uint8_t>(object, 0x2BC) = static_cast<uint8_t>((Field<uint8_t>(object, 0x2BC) & ~0x10) | (bytes[0] ? 0x10 : 0));
    else if (name == "SetVisibility")
        g_visible[object] = bytes[0];
    else if (name == "IsVisible")
        bytes[0] = g_visible[object];
    else if (name == "GetNumMaterials")
        *static_cast<int32_t*>(params) = static_cast<int32_t>(g_materials[object].size());
    else if (name == "GetMaterial") {
        void* material = g_materials[object][Field<int32_t>(params, 0)];
        Field<void*>(params, 8) = material ? material : g_meshMaterial[object];
    } else if (name == "SetMaterial")
        g_materials[object][Field<int32_t>(params, 0)] = Field<void*>(params, 8);
}

static void* g_vtable[128];

static uint8_t* NewObject(const std::string& name, void* cls, void* outer = nullptr, uint32_t flags = 0)
{
    auto* object = new uint8_t[0x1000] {};
    uint32_t& count = Field<uint32_t>(g_objectArray, O::NumElements);
    Field<void*>(object, 0) = g_vtable;
    Field<uint32_t>(object, O::ObjectFlags) = flags;
    Field<uint32_t>(object, O::InternalIndex) = count;
    Field<void*>(object, O::ClassPrivate) = cls;
    Field<uint64_t>(object, O::NamePrivate) = Name(name);
    Field<void*>(object, O::OuterPrivate) = outer;
    *reinterpret_cast<void**>(g_chunk + count++ * O::ObjectItemSize) = object;
    return object;
}

static void Delete(void* object)
{
    *reinterpret_cast<void**>(g_chunk + Field<uint32_t>(object, O::InternalIndex) * O::ObjectItemSize) = nullptr;
}

static uint8_t *g_classClass, *g_functionClass;

static uint8_t* NewClass(const std::string& name, void* super, int size = 0x800)
{
    auto* cls = NewObject(name, g_classClass);
    Field<void*>(cls, O::SuperStruct) = super;
    Field<int32_t>(cls, O::PropertiesSize) = size;
    Field<void*>(cls, O::ClassDefaultObject) = NewObject("Default__" + name, cls, nullptr, 0x10);
    return cls;
}

static void NewFunction(void* cls, const std::string& name)
{
    auto* function = NewObject(name, g_functionClass);
    Field<void*>(function, O::FieldNext) = Field<void*>(cls, O::Children);
    Field<void*>(cls, O::Children) = function;
}

struct Layout { // of FField / FProperty
    uintptr_t Next, Name, ElementSize, Offset, Inner;
};
constexpr Layout Ue52 { 0x20, 0x28, 0x3C, 0x4C, 0x80 };

static uint8_t* NewProperty(void* cls, const char* type, const char* name, int offset, int size, uint8_t* inner = nullptr)
{
    static std::map<std::string, uint64_t*> types;
    if (!types.count(type))
        types[type] = new uint64_t(Name(type));
    auto* property = new uint8_t[0x100] {};
    Field<void*>(property, 0x08) = types[type];
    Field<uint64_t>(property, Ue52.Name) = Name(name);
    Field<int32_t>(property, Ue52.Offset) = offset;
    Field<int32_t>(property, Ue52.ElementSize) = size;
    Field<void*>(property, Ue52.Inner) = inner;
    if (cls) {
        Field<void*>(property, Ue52.Next) = Field<void*>(cls, O::ChildProperties);
        Field<void*>(cls, O::ChildProperties) = property;
    }
    return property;
}

// ---- hooked game functions ---------------------------------------------------------------------------------------

static volatile float g_seenFov, g_seenAspect;
static volatile uint8_t g_seenFlags;
__declspec(noinline) static void StubTekkenTick(double dt) { static volatile double sink; sink = dt; sink = sink + 1; }
__declspec(noinline) static void StubGameModeTick(void*, float dt) { static volatile float sink; sink = dt; sink = sink * 2; }
__declspec(noinline) static void StubProjection(void* view, uint8_t, void*, void*)
{
    g_seenFov = Field<float>(view, 0x30);
    g_seenAspect = Field<float>(view, 0x48);
    g_seenFlags = Field<uint8_t>(view, 0x4C);
}

static uint8_t* g_loadedMaterial;
static void* StaticLoadObject(void*, void*, const wchar_t*, const wchar_t*, uint32_t, void*, bool, void*) { return g_loadedMaterial; }

static void Frames(int count)
{
    void (*volatile tick)(double) = &StubTekkenTick;
    for (int i = 0; i < count; ++i)
        tick(1.01 / 60.0);
}

int main()
{
    Paths::Initialize(GetModuleHandleA(nullptr));
    g_vtable[O::ProcessEventIndex] = reinterpret_cast<void*>(&ProcessEvent);
    Field<void*>(g_objectArray, O::ObjectsChunks) = g_chunks;
    Field<uint32_t>(g_objectArray, O::NumChunks) = 1;
    g_classClass = NewObject("Class", nullptr);
    Field<void*>(g_classClass, O::ClassPrivate) = g_classClass;
    Field<uint64_t>(g_classClass, O::ClassCastFlags) = O::CASTCLASS_UClass;
    g_functionClass = NewObject("Function", g_classClass);
    Field<uint64_t>(g_functionClass, O::ClassCastFlags) = 0x80000;

    auto* object = NewClass("Object", nullptr);
    auto* engine = NewClass("Engine", object, 0x1000);
    auto* actor = NewClass("Actor", object, 0x2A0);
    auto* lightController = NewClass("BP_CharacterLightController_C", actor, 0x400);
    auto* stageLight = NewClass("PointLight", actor);
    auto* scene = NewClass("SceneComponent", object);
    auto* lightBase = NewClass("LightComponentBase", scene);
    auto* lightComponent = NewClass("LightComponent", lightBase);
    auto* primitive = NewClass("PrimitiveComponent", scene);
    auto* mesh = NewClass("MeshComponent", primitive);
    auto* skeletal = NewClass("SkeletalMeshComponent", mesh);
    auto* materialInterface = NewClass("MaterialInterface", object);
    auto* material = NewClass("Material", materialInterface);
    for (const char* f : { "SetVisibility", "IsVisible" })
        NewFunction(scene, f);
    NewFunction(lightBase, "GetLightColor");
    for (const char* f : { "SetLightColor", "SetLightingChannels", "SetAffectTranslucentLighting" })
        NewFunction(lightComponent, f);
    NewProperty(lightComponent, "StructProperty", "LightingChannels", 0x31C, 1);
    NewProperty(lightBase, "BoolProperty", "bAffectTranslucentLighting", 0x2BC, 1);
    for (const char* f : { "GetNumMaterials", "GetMaterial", "SetMaterial" })
        NewFunction(primitive, f);

    NewProperty(engine, "FloatProperty", "FixedFrameRate", 0x9E0, 4);
    NewProperty(lightController, "ObjectProperty", "KeyLight", 0x2B8, 8);
    NewProperty(lightController, "ObjectProperty", "Target", 0x2C0, 8);
    NewProperty(lightController, "ObjectProperty", "MainLightDirectionSceneComponent", 0x2C8, 8);
    NewProperty(lightController, "ArrayProperty", "LightColors", 0x380, 16, NewProperty(nullptr, "StructProperty", "LightColors", 0, 16));
    NewProperty(lightController, "ArrayProperty", "Intensities", 0x358, 16, NewProperty(nullptr, "DoubleProperty", "Intensities", 0, 8));

    // Engine -> viewport -> world, with show flags at 0xB8.
    auto* viewport = NewObject("Viewport", object);
    auto* engineObject = NewObject("GameEngine", engine);
    Field<void*>(engineObject, O::EngineGameViewport) = viewport;
    Field<void*>(viewport, O::ViewportWorld) = NewObject("Stage", object);
    Field<uint32_t>(viewport, 0xB8 + 4) = 0xFFFFFFFF;
    static void* enginePointer = engineObject;
    unreal::Globals() = { g_objectArray, &enginePointer, reinterpret_cast<void*>(&AppendString) };

    // ---- reflection
    const auto properties = unreal::PropertiesOf(lightController, actor);
    Check(properties.size() == 5, "reads a Blueprint class's properties");
    bool foundColors = false;
    for (const auto& p : properties)
        foundColors |= p.Name == "LightColors" && p.Type == "ArrayProperty" && p.Offset == 0x380 && p.InnerType == "StructProperty" && p.InnerSize == 16;
    Check(foundColors, "reads an array's element type and size");

    // ---- the scene
    auto* controller = NewObject("Controller", lightController);
    auto* characterLight = NewObject("KeyLight", lightComponent, controller);
    Field<void*>(controller, 0x2B8) = characterLight;
    Field<void*>(controller, 0x2C0) = NewObject("NotALight", actor);
    auto* mainLight = NewObject("MainLight", lightComponent, NewObject("Sun", stageLight));
    Field<void*>(controller, 0x2C8) = mainLight;
    g_visible[mainLight] = true;
    Channels(mainLight) = 1;
    Channels(characterLight) = 2;
    Field<uint8_t>(characterLight, 0x2BC) = Field<uint8_t>(mainLight, 0x2BC) = 0x19;
    FLinearColor colors[2] = { { 0.1f, 0.2f, 0.3f, 1 }, { 0.4f, 0.5f, 0.6f, 1 } };
    Field<unreal::TArray<FLinearColor>>(controller, 0x380) = { colors, 2, 2 };
    double intensities[4] = { 1, 2, 3, 4 };
    Field<unreal::TArray<double>>(controller, 0x358) = { intensities, 4, 4 };
    auto* stageLightComponent = NewObject("Lamp", lightComponent, NewObject("LampActor", stageLight));
    auto* darkLight = NewObject("DarkLamp", lightComponent, NewObject("LampActor2", stageLight));
    g_visible[characterLight] = g_visible[stageLightComponent] = true;
    g_lightColors[characterLight] = { 0.9f, 0.8f, 0.7f, 1 };

    g_loadedMaterial = NewObject("DefaultMaterial", material);
    auto* skin = NewObject("Skin", material);
    auto* cloth = NewObject("Cloth", material);
    auto* body = NewObject("Body", skeletal);
    g_materials[body] = { skin, nullptr }; // slot 1 uses the mesh's own material
    g_meshMaterial[body] = cloth;
    auto* templateMesh = NewObject("Body_GEN_VARIABLE", skeletal, nullptr, 0x20);
    g_materials[templateMesh] = { skin };

    static uint8_t player[0x8000];
    static void* players[16] = {};
    players[6] = players[7] = player;
    static void* playersBase = players;

    GameThread gameThread(reinterpret_cast<void*>(&StubGameModeTick));
    Gameplay gameplay(reinterpret_cast<void*>(&StubTekkenTick), nullptr, &playersBase);
    ShowFlags flags(gameThread, nullptr, 0xB0, 0xB8);
    PerformanceTweaks tweaks(gameThread, gameplay, flags, reinterpret_cast<void*>(&StaticLoadObject));
    Lights lights(gameplay);
    auto set = [&](const char* key, bool value) {
        YAML::Node section(YAML::NodeType::Map);
        section[key] = value;
        tweaks.Load(section);
        Frames(3);
    };
    Frames(2);

    // ---- default materials
    set("ShouldReplaceAllMaterialsWithDefaultMaterial", true);
    Check(g_materials[body] == std::vector<void*>({ g_loadedMaterial, g_loadedMaterial }), "ticking it mid-fight replaces every material");
    Check(g_materials[templateMesh][0] == skin, "Blueprint templates are left alone");
    g_materials[body][0] = cloth; // the game sets its own again
    Frames(3);
    Check(g_materials[body][0] == g_loadedMaterial, "a material the game sets later is replaced too");
    set("ShouldReplaceAllMaterialsWithDefaultMaterial", false);
    Check(g_materials[body] == std::vector<void*>({ cloth, cloth }), "unticking it restores the latest materials");
    set("ShouldReplaceAllMaterialsWithDefaultMaterial", true);
    Delete(cloth);
    set("ShouldReplaceAllMaterialsWithDefaultMaterial", false);
    Check(g_materials[body] == std::vector<void*>({ nullptr, nullptr }), "a material that no longer exists is not restored");

    // ---- effects: Particles is bit 10 of the second word
    set("ShouldDisableEffects", true);
    Check(Field<uint32_t>(viewport, 0xBC) == (0xFFFFFFFF & ~(1u << 10)), "Disable Effects hides particles and nothing else");
    set("ShouldDisableEffects", false);
    Check(Field<uint32_t>(viewport, 0xBC) == 0xFFFFFFFF, "effects come back");

    // ---- lights
    const FLinearColor red { 1, 0, 0, 1 };
    lights.SetCharacterColor(true, red);
    Frames(3);
    Check(lights.ControllerCount() == 1, "finds the character light controller");
    Check(g_lightColors[characterLight].G == 0 && colors[1].B == 0 && colors[0].R == 1, "colors the lights and the color list");
    Check(Field<uint8_t>(characterLight, 0x2BC) == 0x19, "a colored light still reaches water");
    lights.SetWaterOff(true);
    Frames(2);
    Check(Field<uint8_t>(characterLight, 0x2BC) == 0x09 && Field<uint8_t>(mainLight, 0x2BC) == 0x19, "Disable Water Lighting keeps only character lights off water");
    Check(g_lightColors[characterLight].G == 0, "without changing their color");
    Field<uint8_t>(characterLight, 0x2BC) = 0x19; // the game sets its own again
    Frames(2);
    Check(Field<uint8_t>(characterLight, 0x2BC) == 0x09, "and stays applied");
    lights.SetWaterOff(false);
    Frames(2);
    Check(Field<uint8_t>(characterLight, 0x2BC) == 0x19, "unticking it lights the water again");
    lights.SetWaterOff(true);
    Frames(2);
    Check(intensities[0] == 1 && intensities[3] == 4, "an array of something else at the original's offset is not touched");
    Check(g_lightColors.count(stageLightComponent) + g_lightColors.count(mainLight) == 0, "stage lights keep their color, even one the controller refers to");
    g_lightColors[characterLight] = { 0.5f, 0.5f, 0.5f, 1 };
    Frames(2);
    Check(g_lightColors[characterLight].G == 0, "a color the game sets is overridden again");
    lights.SetCharacterColor(false, red);
    Frames(2);
    Check(g_lightColors[characterLight].G == 0.8f && colors[1].B == 0.6f, "turning it off restores the colors");
    lights.SetWaterOff(false);
    Frames(2);
    Check(Field<uint8_t>(characterLight, 0x2BC) == 0x19, "and the last option turned off restores the water");

    lights.SetCharacterHidden(true);
    Frames(2);
    Check(Channels(characterLight) == 0 && Channels(mainLight) == 1, "hides character lights but not the stage's main light");
    Check(g_visible[characterLight] && Field<uint8_t>(characterLight, 0x2BC) == 0x19, "which still reach water");
    Channels(characterLight) = 4; // the Blueprint sets its own
    Frames(2);
    Check(Channels(characterLight) == 0, "and stay hidden when the game changes them");
    lights.SetCharacterColor(true, red);
    Frames(2);
    Check(g_lightColors[characterLight].G == 0.8f, "hidden lights are not colored, or only the water would be");
    lights.SetCharacterColor(false, red);
    lights.SetCharacterHidden(false);
    Frames(2);
    Check(Channels(characterLight) == 4, "showing them restores the game's channels");
    lights.SetOthersHidden(true);
    Frames(2);
    Check(g_visible[characterLight], "other lights don't include character lights");
    Check(!g_visible[stageLightComponent] && !g_visible[mainLight], "hides other lights, including the main light");
    Delete(stageLightComponent);
    lights.SetOthersHidden(false);
    Frames(2);
    Check(!g_visible[stageLightComponent] && !g_visible[darkLight], "doesn't touch lights that are gone or were already off");

    // ---- paused games still run queued tasks
    {
        void (*volatile modeTick)(void*, float) = &StubGameModeTick;
        modeTick(nullptr, 0.016f);
        bool ran = false;
        gameThread.Run([&] { ran = true; });
        gameThread.RunTasksIfPaused();
        Check(!ran, "tasks wait for the GameMode while it ticks");
        Sleep(300);
        gameThread.RunTasksIfPaused();
        Check(ran, "tasks run while the GameMode is paused");
    }

    // ---- FOV
    FovChanger fov(gameThread, reinterpret_cast<void*>(&StubProjection));
    static uint8_t view[0x100];
    void (*volatile project)(void*, uint8_t, void*, void*) = &StubProjection;
    auto run = [&](const char* yaml) {
        fov.Load(YAML::Load(yaml));
        Field<float>(view, 0x30) = 40.0f;
        Field<float>(view, 0x48) = 1.5f;
        Field<uint8_t>(view, 0x4C) = 0x05;
        project(view, 0, nullptr, nullptr);
    };
    run("{IsEnabled: true, WantedFOV: 70}");
    Check(g_seenFov == 70 && g_seenAspect == 1.5f && g_seenFlags == 5, "sets only the FOV");
    Check(Field<float>(view, 0x30) == 40.0f, "the game's own view is not changed");
    run("{IsEnabled: true, WantedFOV: 0.001}");
    Check(g_seenFov == 5, "a tiny FOV is limited");
    run("{IsEnabled: true, WantedFOV: 500}");
    Check(g_seenFov == 150, "a huge FOV is limited");
    run("{IsEnabled: true, WantedFOV: -1, UnlockAspectRatio: true, CameraAspectRatio: 2.4}");
    Check(g_seenFov == 40 && g_seenAspect == 2.4f && g_seenFlags == 4, "-1 leaves the FOV; black bars fix works on its own");
    run("{IsEnabled: true, WantedFOV: -1, CameraAspectRatio: 2.4}");
    Check(g_seenAspect == 2.4f && g_seenFlags == 5, "an aspect ratio keeps a constrained camera constrained");
    Field<uint8_t>(view, 0x4C) = 0x04;
    project(view, 0, nullptr, nullptr);
    Check(g_seenFlags == 5 && Field<uint8_t>(view, 0x4C) == 4, "and constrains one that isn't, or it would be ignored");
    run("{IsEnabled: false, WantedFOV: 70}");
    Check(g_seenFov == 40, "disabled does nothing");

    std::puts(g_failures ? "SOME TESTS FAILED" : "ALL TESTS PASSED");
    std::fflush(stdout);
    _Exit(g_failures ? 1 : 0);
}
