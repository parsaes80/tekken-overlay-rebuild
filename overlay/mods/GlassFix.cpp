#include "mods/GlassFix.h"

#include <algorithm>
#include <cstdio>

#include "core/Log.h"
#include "game/Materials.h"
#include "game/Unreal.h"

namespace overlay {

using unreal::UObject;

constexpr uint32_t ScanSlice = 1024; // engine objects looked at per frame between full passes
constexpr int MaxSlots = 64;
constexpr int MaxLogged = 40;

GlassFix::GlassFix(Gameplay& gameplay) : m_gameplay(gameplay), m_scanner({ "MeshComponent" })
{
    gameplay.Frame.Connect([this](double) { Update(); });
}

unreal::FLinearColor GlassFix::SafeTint(const unreal::FLinearColor& tint)
{
    float max = std::max({tint.R,tint.G,tint.B});
    
    float mult_value = 1.0f /(max*1.1f);
    if (max<1) mult_value = 1;
    unreal::FLinearColor outTint {
        .R =  tint.R * mult_value,
        .G =  tint.G * mult_value,
        .B =  tint.B * mult_value,
        .A =  tint.A * mult_value
    };
    return outTint;
}

bool GlassFix::IsTintName(uint64_t name)
{
    auto [it, added] = m_tintNames.try_emplace(name, false);
    if (added)
        it->second = unreal::NameToText(&name).find("TintColor") != std::string::npos;
    return it->second;
}

std::vector<GlassFix::Tint> GlassFix::OverflowingTints(UObject* material)
{
    // The nearest instance in the parent chain that overrides a parameter decides its value.
    std::vector<Tint> tints;
    std::vector<uint64_t> decided;
    for (UObject* m = material; m && materials::IsInstance(m); m = materials::Parent(m))
        for (const materials::VectorParameter& p : materials::VectorParameters(m)) {
            if (!IsTintName(p.Name) || std::find(decided.begin(), decided.end(), p.Name) != decided.end())
                continue;
            decided.push_back(p.Name);
            if (std::max({ p.Value.R, p.Value.G, p.Value.B }) > 1.0f)
                tints.push_back({ p.Name, p.Value });
        }
    return tints;
}

void GlassFix::Visit(UObject* mesh)
{
    for (int slot = 0, n = std::min(unreal::GetNumMaterials(mesh), MaxSlots); slot < n; ++slot) {
        UObject* material = unreal::GetMaterial(mesh, slot);
        if (!material || !materials::IsInstance(material) || !materials::IsThinTranslucent(material))
            continue;
        const auto key = std::make_pair(mesh, slot);
        if (auto it = m_fixed.find(key); it != m_fixed.end() && it->second == material)
            continue;
        std::vector<Tint> tints = OverflowingTints(material);
        if (tints.empty())
            continue;

        UObject* dynamic = material;
        if (!materials::IsDynamic(material) && !(dynamic = materials::CreateDynamicInstance(mesh, slot, material))) {
            if (m_logged++ < MaxLogged)
                LOG_F(WARNING, "Glass fix: no dynamic copy of %s", unreal::GetName(material).c_str());
            continue;
        }
        for (const Tint& t : tints) {
            const unreal::FLinearColor safe = SafeTint(t.Original);
            materials::SetVectorParameter(dynamic, t.Name, safe);
            if (m_logged++ < MaxLogged)
                LOG_F(INFO, "Glass fix: %s slot %d, %s %s: (%g,%g,%g) -> (%g,%g,%g)", unreal::GetName(mesh).c_str(), slot,
                      unreal::GetName(material).c_str(), unreal::NameToText(&t.Name).c_str(), t.Original.R, t.Original.G,
                      t.Original.B, safe.R, safe.G, safe.B);
        }
        m_fixed[key] = dynamic;
    }
}

void GlassFix::Update()
{
    const void* world = unreal::GetWorld();
    if (world != m_world) { // the old components are gone with their world
        m_fixed.clear();
        m_scanning = false;
        m_world = world;
    }
    if (!m_gameplay.PlayersValidCached() || !materials::Available()) {
        m_scanning = false;
        return;
    }
    auto visit = [this](UObject* mesh, uint32_t, size_t) { Visit(mesh); };
    if (!m_scanning) {
        m_scanner.FullPass(visit);
        LOG_F(INFO, "Glass fix: %zu material slots", m_fixed.size());
    } else {
        m_scanner.Step(ScanSlice, visit);
    }
    m_scanning = true;
}

} // namespace overlay
