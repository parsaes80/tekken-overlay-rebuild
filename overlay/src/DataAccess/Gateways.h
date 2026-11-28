#pragma once
// Tekken8Overlay::DataAccess::UnrealEngineGateway and TekkenGateway.
//
// UnrealEngineGateway hooks AGameModeBase::Tick (0x1801611a0). After the original runs it
// drains a queue of tasks (ExecuteOnGameThread, 0x180015ea0) so every engine mutation
// happens on the game thread, then emits PostTick.
//
// TekkenGateway hooks the Tekken 8 tick void(double) (0x1801611c0, detour 0x1800700d0) and
// runs the game in fixed 1/60 s steps from an accumulator, so render rate and gameplay are
// decoupled; it emits GameplayStep after each step and Frame after every call. It also
// hooks the "fight start" function (0x180161140) and emits FightStart.

#include <atomic>
#include <chrono>
#include <deque>
#include <functional>
#include <memory>
#include <mutex>
#include <string>

#include "Common/Signal.h"

namespace Tekken8Overlay::DataAccess {

class UnrealEngineGateway {
public:
    explicit UnrealEngineGateway(void* gameModeTick);
    ~UnrealEngineGateway();

    void ExecuteOnGameThread(std::function<void()> task);
    void ExecuteConsoleCommand(std::wstring command);

    TekkenOverlayCommon::Signal<> PreTick;
    TekkenOverlayCommon::Signal<> PostTick;

private:
    void RunQueuedTasks();

    std::mutex m_mutex;
    std::deque<std::function<void()>> m_tasks;
    std::shared_ptr<void> m_hook;
};

class TekkenGateway {
public:
    static constexpr double GameplayStepSeconds = static_cast<double>(1.0f / 60.0f); // 0x1801208f0

    // playersBase: static from "4C 89 35 ?? ?? ?? ?? 41 88 5E 28"; Player1 = *(*base + 0x30),
    // Player2 = *(*base + 0x38).
    TekkenGateway(void* tekkenTick, void* fightStart, void* playersBase);
    bool PlayersValid() const;
    // PlayersValid() as of the latest 60 Hz gameplay step: a lock-free read for per-frame and
    // per-mesh callers (the full check costs several VirtualQuery calls, ~0.7 us each under Wine).
    bool PlayersValidCached() const { return m_playersValidCached.load(std::memory_order_relaxed); }
    ~TekkenGateway();

    // What every interpolation hook renders this frame: Tick counts gameplay steps (0 = none yet) and
    // Alpha is the 0..1 position between ticks Tick-1 and Tick (1 while a step is running).
    struct VisualFrame {
        uint32_t Tick = 0;
        float Alpha = 1.0f;
    };
    VisualFrame Visual() const;

    TekkenOverlayCommon::Signal<> FightStart;
    TekkenOverlayCommon::Signal<> GameplayStep;
    TekkenOverlayCommon::Signal<double> Frame;

private:
    double m_accumulator = 0.0;
    void* m_playersBase;
    std::atomic<bool> m_playersValidCached { false };
    float m_speed = 1.0f;  // +0x58
    bool m_active = true;  // +0x38
    void Publish(float alpha);
    uint32_t m_tick = 0;
    std::atomic<uint64_t> m_visual { 0 }; // Tick in the high half, Alpha's bits in the low half
    const void* m_world = nullptr;
    std::shared_ptr<void> m_tickHook;
    std::shared_ptr<void> m_fightStartHook;
};

} // namespace Tekken8Overlay::DataAccess
