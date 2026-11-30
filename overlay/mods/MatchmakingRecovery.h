#pragma once
// Gets online matchmaking going again when the game waits forever for a failed session to be torn down.

#include <atomic>
#include <chrono>
#include <cstdint>

#include "mods/Mod.h"

namespace overlay {

// The game's matchmaking state machine (docs/features.md); only what is read here is named.
struct MatchmakingState {
    const uint8_t* const* VTable; // destroy, enter, update, event
    bool Done;                    // state 10: the session is gone
};
struct MatchmakingNode { // std::map<int, MatchmakingState*> of the MSVC runtime
    MatchmakingNode *Left, *Parent, *Right;
    bool Black, IsNil;
    alignas(8) int Id;
    MatchmakingState* State;
};
struct MatchmakingMachine {
    MatchmakingNode* Head;
    size_t Count;
    int Current; // the state whose enter function has run
    bool HasCurrent;
};

class MatchmakingRecovery : public Mod {
public:
    explicit MatchmakingRecovery(void* runState); // void run(machine, result, state, task), once per gameplay step
    ~MatchmakingRecovery() override;
    const char* SettingsKey() const override { return "MatchmakingRecovery"; }
    void Load(const YAML::Node& section) override;
    void Save(YAML::Node section) const override;
    void DrawSettings() override;

    using Clock = std::chrono::steady_clock;
    void OnState(MatchmakingMachine& machine, int state, Clock::time_point now); // before every run; on one of the game's fibers

private:
    static constexpr int TearingDown = 10;
    bool m_hooked = false;
    std::atomic<bool> m_enabled { true };
    std::atomic<int> m_recoveries { 0 };
    int m_state = -1;
    bool m_finishedEarly = false;
    Clock::time_point m_entered;
};

} // namespace overlay
