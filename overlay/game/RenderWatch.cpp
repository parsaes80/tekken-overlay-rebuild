#include "game/RenderWatch.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <set>

#include "core/Log.h"
#include "core/Memory.h"
#include "game/GameThread.h"
#include "game/Materials.h"
#include "game/Unreal.h"

namespace overlay {

using unreal::Field;

namespace {

// Ints: the scalability groups and what they switch, the methods the overlay sets, and the post-processing passes.
constexpr const wchar_t* Variables[] = {
    L"sg.GlobalIlluminationQuality", L"sg.ReflectionQuality", L"sg.ShadowQuality", L"sg.PostProcessQuality",
    L"sg.EffectsQuality", L"sg.ShadingQuality", L"sg.TextureQuality", L"sg.ViewDistanceQuality",
    L"r.DynamicGlobalIlluminationMethod", L"r.ReflectionMethod", L"r.AntiAliasingMethod", L"r.TemporalAA.Upsampling",
    L"r.FidelityFX.FSR2.Enabled", L"r.FidelityFX.FSR2.CreateReactiveMask", L"r.Lumen.DiffuseIndirect.Allow",
    L"r.Lumen.Reflections.Allow", L"r.Lumen.TranslucencyReflections.FrontLayer.Allow", L"r.SSR.Quality",
    L"r.SSGI.Enable", L"r.SSGI.Quality", L"r.DistanceFieldAO", L"r.AOQuality", L"r.SkyLight.RealTimeReflectionCapture",
    L"r.Shadow.Virtual.Enable", L"r.ContactShadows", L"r.CapsuleShadows", L"r.DistanceFieldShadowing",
    L"r.VolumetricFog", L"r.SSS.Quality", L"r.RefractionQuality", L"r.Tonemapper.Quality", L"r.BloomQuality",
    L"r.LensFlareQuality", L"r.EyeAdaptationQuality", L"r.MotionBlurQuality", L"r.DepthOfFieldQuality",
    L"r.SceneColorFringeQuality", L"r.Water.SingleLayer.Reflection", L"r.HZBOcclusion",
};

constexpr uintptr_t VolumeEnabled = 0x9CC; // the constants GraphicsSettings writes
constexpr uintptr_t VolumeOverrideReflection = 0x2F9;
constexpr uintptr_t VolumeOverrideGI = 0x2FD;

struct VolumeOffsets {
    int Priority = -1, BlendWeight = -1, Unbound = -1;
};

const VolumeOffsets& Offsets()
{
    static const VolumeOffsets offsets = [] {
        VolumeOffsets o;
        std::string all;
        for (const unreal::PropertyInfo& p :
             unreal::PropertiesOf(unreal::FindClass("PostProcessVolume"), unreal::FindClass("Volume"))) {
            if (p.Name == "Priority")
                o.Priority = p.Offset;
            else if (p.Name == "BlendWeight")
                o.BlendWeight = p.Offset;
            else if (p.Name == "bUnbound")
                o.Unbound = p.Offset;
            char entry[96];
            std::snprintf(entry, sizeof(entry), " %s+0x%X", p.Name.c_str(), p.Offset);
            all += entry;
        }
        LOG_F(INFO, "[render-diag] PostProcessVolume properties:%s (overlay writes bEnabled +0x%X, overrides +0x%X +0x%X)",
              all.c_str(), unsigned(VolumeEnabled), unsigned(VolumeOverrideReflection), unsigned(VolumeOverrideGI));
        return o;
    }();
    return offsets;
}

// The package path, e.g. /Game/Stages/ST09/Materials/MI_Glass.
std::string PathOf(void* object)
{
    void* top = object;
    while (void* outer = Field<void*>(top, unreal::Offsets::OuterPrivate))
        top = outer;
    return unreal::GetName(static_cast<unreal::UObject*>(top));
}

std::string Narrow(const wchar_t* text)
{
    std::string result;
    for (; *text; ++text)
        result += static_cast<char>(*text);
    return result;
}

} // namespace

RenderWatch::RenderWatch(GameThread& gameThread) : m_gameThread(gameThread)
{
    m_connection = m_gameThread.PostTick.Connect([this] { Check(); });
    Check(); // created on the game thread before the mods load: these are the game's own values
}

RenderWatch::~RenderWatch()
{
    m_gameThread.PostTick.Disconnect(m_connection);
}

std::string RenderWatch::DescribeVolume(void* volume)
{
    const VolumeOffsets& o = Offsets();
    void* level = Field<void*>(volume, unreal::Offsets::OuterPrivate);
    void* world = level ? Field<void*>(level, unreal::Offsets::OuterPrivate) : nullptr;
    char text[256];
    std::snprintf(text, sizeof(text), "%s in %s: enabled byte 0x%02X, overrides 0x%02X 0x%02X, priority %g, weight %g, unbound byte 0x%02X",
                  unreal::GetName(static_cast<unreal::UObject*>(volume)).c_str(),
                  world ? unreal::GetName(static_cast<unreal::UObject*>(world)).c_str() : "?",
                  Field<uint8_t>(volume, VolumeEnabled), Field<uint8_t>(volume, VolumeOverrideReflection),
                  Field<uint8_t>(volume, VolumeOverrideGI), o.Priority >= 0 ? Field<float>(volume, o.Priority) : -1.0f,
                  o.BlendWeight >= 0 ? Field<float>(volume, o.BlendWeight) : -1.0f,
                  o.Unbound >= 0 ? Field<uint8_t>(volume, o.Unbound) : 0xFF);
    return text;
}

void RenderWatch::Check()
{
    const auto now = std::chrono::steady_clock::now();
    if (!m_first && now - m_last < std::chrono::seconds(1))
        return;
    m_last = now;
    const char* prefix = m_first ? "[render-diag] at start" : "[render-diag] changed";

    for (const wchar_t* name : Variables) {
        const std::string key = Narrow(name);
        const std::string value = std::to_string(unreal::GetConsoleInt(name));
        auto it = m_variables.find(key);
        if (it == m_variables.end() || it->second != value) {
            LOG_F(INFO, "%s: %s = %s%s%s", prefix, key.c_str(), value.c_str(), it == m_variables.end() ? "" : " (was ",
                  it == m_variables.end() ? "" : (it->second + ")").c_str());
            m_variables[key] = value;
        }
    }

    std::set<void*> seen;
    for (void* volume : unreal::ObjectsOf("PostProcessVolume")) {
        seen.insert(volume);
        std::string state = DescribeVolume(volume);
        auto it = m_volumes.find(volume);
        if (it == m_volumes.end())
            LOG_F(INFO, "%s: volume %s", m_first ? prefix : "[render-diag] new", state.c_str());
        else if (it->second != state)
            LOG_F(INFO, "[render-diag] changed: volume %s (was %s)", state.c_str(), it->second.c_str());
        m_volumes[volume] = std::move(state);
    }
    for (auto it = m_volumes.begin(); it != m_volumes.end();)
        if (!seen.contains(it->first)) {
            LOG_F(INFO, "[render-diag] gone: volume %s", it->second.c_str());
            it = m_volumes.erase(it);
        } else {
            ++it;
        }
    ScanMaterials();
    m_first = false;
}

void RenderWatch::ScanMaterials()
{
    if (!materials::Available())
        return;
    for (void* instance : unreal::ObjectsOf("MaterialInstance")) {
        if (!m_materials.insert(instance).second)
            continue;
        std::string chain;
        for (void* m = materials::Parent(instance); m && chain.size() < 400; m = materials::Parent(m))
            chain += " <- " + unreal::GetName(static_cast<unreal::UObject*>(m));
        void* base = materials::Base(instance);
        const uint16_t shading = materials::ShadingModels(base);
        const bool thin = materials::IsThinTranslucent(instance);
        const std::string path = PathOf(instance);

        std::string values;
        float largest = 0;
        for (const materials::ScalarParameter& p : materials::ScalarParameters(instance)) {
            largest = std::max(largest, std::abs(p.Value));
            char text[160];
            std::snprintf(text, sizeof(text), " %s=%g", unreal::NameToText(&p.Name).c_str(), p.Value);
            values += text;
        }
        for (const materials::VectorParameter& p : materials::VectorParameters(instance)) {
            const unreal::FLinearColor& c = p.Value;
            largest = std::max({ largest, std::abs(c.R), std::abs(c.G), std::abs(c.B) });
            char text[200];
            std::snprintf(text, sizeof(text), " %s=(%g,%g,%g,%g)", unreal::NameToText(&p.Name).c_str(), c.R, c.G, c.B, c.A);
            values += text;
        }
        const bool stage = path.find("ST09") != std::string::npos || path.find("st09") != std::string::npos;
        if (!thin && !(stage && largest >= 10.0f))
            continue;
        LOG_F(INFO, "[render-diag] material %s (%s)%s | blend %d, shading models 0x%04X%s |%s",
              unreal::GetName(static_cast<unreal::UObject*>(instance)).c_str(), path.c_str(), chain.c_str(),
              materials::BlendMode(base), shading, thin ? " thin translucent" : "",
              values.empty() ? " no parameters" : values.c_str());
    }
}

} // namespace overlay
