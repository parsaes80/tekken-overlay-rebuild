#pragma once
// Thin translucent glass whose tint is above 1 raises a value above 1 to the power 1/cos(angle), which overflows to
// infinity at grazing angles (Descent into Subconscious). Its pixels then show as black squares, shimmer or noise.
// During fights this lowers those tints on the materials the stage's meshes draw with, and puts them back when off.

#include <atomic>
#include <map>
#include <unordered_map>
#include <utility>
#include <vector>

#include "game/Gameplay.h"
#include "game/ObjectScanner.h"
#include "mods/Mod.h"

namespace overlay {

class GlassFix : public Mod {
public:
    explicit GlassFix(Gameplay& gameplay);
    const char* SettingsKey() const override { return "TekkenOverlay::GlassFix"; }
    void Load(const YAML::Node& section) override;
    void Save(YAML::Node section) const override;
    void DrawSettings() override;

    // The tint to use instead of one above 1, so the glass never lets more light through than reaches it.
    static unreal::FLinearColor SafeTint(const unreal::FLinearColor& tint);

private:
    struct Tint {
        uint64_t Name; // FName
        unreal::FLinearColor Original;
    };
    struct Fixed {
        uint32_t ComponentIndex;     // GObjects slots, to tell whether the objects still exist
        unreal::UObject* Original;   // the material we replaced with a dynamic copy; nullptr if it was dynamic already
        uint32_t OriginalIndex;
        unreal::UObject* Dynamic;    // the dynamic instance whose tints we set
        uint32_t DynamicIndex;
        std::vector<Tint> Tints;
    };

    void Update(); // game thread, every rendered frame
    void Visit(unreal::UObject* mesh, uint32_t index);
    std::vector<Tint> OverflowingTints(unreal::UObject* material);
    bool IsTintName(uint64_t name);
    void Restore();

    Gameplay& m_gameplay;
    std::atomic<bool> m_enabled { true };
    std::atomic<int> m_fixedCount { 0 };

    ObjectScanner m_scanner; // everything below belongs to the game thread
    std::map<std::pair<unreal::UObject*, int>, Fixed> m_fixed; // (mesh, material slot)
    std::unordered_map<uint64_t, bool> m_tintNames;
    const void* m_world = nullptr;
    bool m_fixing = false;
    int m_logged = 0;
};

} // namespace overlay
