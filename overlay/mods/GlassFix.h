#pragma once
// Thin translucent glass whose tint is above 1 raises a value above 1 to the power 1/cos(angle), which overflows to
// infinity at grazing angles (Descent into Subconscious). Its pixels then show as black squares, shimmer or noise.
// During fights this lowers those tints on the materials the stage's meshes draw with. Always on, no setting.

#include <map>
#include <unordered_map>
#include <utility>
#include <vector>

#include "game/Gameplay.h"
#include "game/ObjectScanner.h"

namespace overlay {

class GlassFix {
public:
    explicit GlassFix(Gameplay& gameplay);

    // The tint to use instead of one above 1, so the glass never lets more light through than reaches it.
    static unreal::FLinearColor SafeTint(const unreal::FLinearColor& tint);

private:
    struct Tint {
        uint64_t Name; // FName
        unreal::FLinearColor Original;
    };
    void Update(); // game thread, every rendered frame
    void Visit(unreal::UObject* mesh);
    std::vector<Tint> OverflowingTints(unreal::UObject* material);
    bool IsTintName(uint64_t name);

    Gameplay& m_gameplay;

    ObjectScanner m_scanner; // everything below belongs to the game thread
    std::map<std::pair<unreal::UObject*, int>, unreal::UObject*> m_fixed; // (mesh, slot) -> the instance we set
    std::unordered_map<uint64_t, bool> m_tintNames;
    const void* m_world = nullptr;
    bool m_scanning = false;
    int m_logged = 0;
};

} // namespace overlay
