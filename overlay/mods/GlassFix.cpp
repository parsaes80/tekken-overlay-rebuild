#include "mods/GlassFix.h"

#include <imgui.h>

#include <algorithm>
#include <cstdio>

#include "core/Log.h"
#include "core/SettingsFile.h"
#include "game/Materials.h"
#include "game/Unreal.h"
#include "menu/Widgets.h"

namespace overlay {

using unreal::Field;
using unreal::UObject;

constexpr uint32_t ScanSlice = 1024; // engine objects looked at per frame between full passes
constexpr int MaxSlots = 64;
constexpr int MaxLogged = 40;

GlassFix::GlassFix(Gameplay& gameplay) : m_gameplay(gameplay), m_scanner({ "MeshComponent" })
{
    gameplay.Frame.Connect([this](double) { Update(); });
}

void GlassFix::Load(const YAML::Node& section)
{
    m_enabled = Get(section, "Enabled", true);
}

void GlassFix::Save(YAML::Node section) const
{
    section["Enabled"] = m_enabled.load();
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

void GlassFix::Visit(UObject* mesh, uint32_t index)
{
    for (int slot = 0, n = std::min(unreal::GetNumMaterials(mesh), MaxSlots); slot < n; ++slot) {
        UObject* material = unreal::GetMaterial(mesh, slot);
        if (!material || !materials::IsInstance(material) || !materials::IsThinTranslucent(material))
            continue;
        const auto key = std::make_pair(mesh, slot);
        if (auto it = m_fixed.find(key); it != m_fixed.end() && it->second.Dynamic == material)
            continue;
        std::vector<Tint> tints = OverflowingTints(material);
        if (tints.empty())
            continue;

        Fixed fixed { index, nullptr, 0, material, 0, std::move(tints) };
        if (!materials::IsDynamic(material)) {
            fixed.Original = material;
            fixed.OriginalIndex = Field<uint32_t>(material, unreal::Offsets::InternalIndex);
            fixed.Dynamic = materials::CreateDynamicInstance(mesh, slot, material);
            if (!fixed.Dynamic) {
                if (m_logged++ < MaxLogged)
                    LOG_F(WARNING, "Glass fix: no dynamic copy of %s", unreal::GetName(material).c_str());
                continue;
            }
        }
        fixed.DynamicIndex = Field<uint32_t>(fixed.Dynamic, unreal::Offsets::InternalIndex);
        for (const Tint& t : fixed.Tints) {
            const unreal::FLinearColor safe = SafeTint(t.Original);
            materials::SetVectorParameter(fixed.Dynamic, t.Name, safe);
            if (m_logged++ < MaxLogged)
                LOG_F(INFO, "Glass fix: %s slot %d, %s %s: (%g,%g,%g) -> (%g,%g,%g)", unreal::GetName(mesh).c_str(), slot,
                      unreal::GetName(fixed.Original ? fixed.Original : material).c_str(),
                      unreal::NameToText(&t.Name).c_str(), t.Original.R, t.Original.G, t.Original.B, safe.R, safe.G,
                      safe.B);
        }
        m_fixed[key] = std::move(fixed);
    }
}

void GlassFix::Restore()
{
    int restored = 0;
    for (const auto& [key, fixed] : m_fixed) {
        if (!unreal::IsAlive(key.first, fixed.ComponentIndex))
            continue;
        if (fixed.Original) {
            if (unreal::IsAlive(fixed.Original, fixed.OriginalIndex) && !unreal::IsTemplateOrDying(fixed.Original))
                unreal::SetMaterial(key.first, key.second, fixed.Original);
        } else if (unreal::IsAlive(fixed.Dynamic, fixed.DynamicIndex)) {
            for (const Tint& t : fixed.Tints)
                materials::SetVectorParameter(fixed.Dynamic, t.Name, t.Original);
        }
        ++restored;
    }
    LOG_F(INFO, "Glass fix off: restored %d of %zu", restored, m_fixed.size());
    m_fixed.clear();
}

void GlassFix::Update()
{
    const void* world = unreal::GetWorld();
    if (world != m_world) { // the old components are gone with their world
        m_fixed.clear();
        m_fixing = false;
        m_world = world;
    }
    const bool fix = m_enabled && m_gameplay.PlayersValidCached() && materials::Available();
    if (fix) {
        auto visit = [this](UObject* mesh, uint32_t index, size_t) { Visit(mesh, index); };
        if (!m_fixing) {
            m_scanner.FullPass(visit);
            LOG_F(INFO, "Glass fix on: %zu material slots", m_fixed.size());
        } else {
            m_scanner.Step(ScanSlice, visit);
        }
    } else if (m_fixing) {
        Restore();
    }
    m_fixing = fix;
    m_fixedCount = static_cast<int>(m_fixed.size());
}

void GlassFix::DrawSettings()
{
    bool enabled = m_enabled;
    if (ImGui::Checkbox("Fix Overflowing Stage Glass", &enabled))
        m_enabled = enabled;
    HelpMarker("Some stage glass (Descent into Subconscious) is tinted brighter than the light behind it, which turns "
               "infinite when seen at a steep angle: black squares without anti-aliasing, shimmering with TAA, noise "
               "with FSR. This lowers those tints during fights.");
    if (m_fixedCount > 0) {
        ImGui::SameLine();
        ImGui::Text("(%d fixed)", m_fixedCount.load());
    }
}

} // namespace overlay
