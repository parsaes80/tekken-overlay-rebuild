#include "DataAccess/Gateways.h"

#include <algorithm>
#include <cstring>

#include "Common/Diagnostics.h"
#include "Common/Log.h"
#include "DataAccess/Hook.h"
#include "DataAccess/Memory.h"
#include "DataAccess/UnrealEngine.h"

namespace Tekken8Overlay::DataAccess {

using TekkenOverlayCommon::DataAccess::Hook;

using GameModeTickHook = Hook<void(void* gameMode, float deltaSeconds), 1>;
using TekkenTickHook = Hook<void(double deltaSeconds), 4>;
using FightStartHook = Hook<void(void*, void*, void*), 0>;

UnrealEngineGateway::UnrealEngineGateway(void* gameModeTick)
{
    m_hook = std::make_shared<GameModeTickHook>(
        gameModeTick, [this](GameModeTickHook::Function original, void* gameMode, float deltaSeconds) {
            PreTick.Emit();
            original(gameMode, deltaSeconds);
            RunQueuedTasks();
            PostTick.Emit();
        });
}

UnrealEngineGateway::~UnrealEngineGateway() = default;

void UnrealEngineGateway::ExecuteOnGameThread(std::function<void()> task)
{
    std::lock_guard lock(m_mutex);
    m_tasks.push_back(std::move(task));
}

void UnrealEngineGateway::ExecuteConsoleCommand(std::wstring command)
{
    ExecuteOnGameThread([command = std::move(command)] { T8SDK::ExecuteConsoleCommand(command); });
}

void UnrealEngineGateway::RunQueuedTasks()
{
    std::deque<std::function<void()>> tasks;
    {
        std::lock_guard lock(m_mutex);
        tasks.swap(m_tasks);
    }
    for (auto& task : tasks) {
        try {
            task();
        } catch (const std::exception& e) {
            LOG_F(ERROR, "Game thread task failed: %s", e.what());
        }
    }
}

TekkenGateway::TekkenGateway(void* tekkenTick, void* fightStart, void* playersBase) : m_playersBase(playersBase)
{
    // 0x1800700d0
    m_tickHook = std::make_shared<TekkenTickHook>(tekkenTick, [this](TekkenTickHook::Function original, double dt) {
        TekkenOverlayCommon::Diagnostics::Fps().TekkenTicks++;
        dt = std::clamp(dt, 0.0, 10.0) * m_speed;
        if (const void* world = T8SDK::GetWorld(); world != m_world) {
            // New scene: loading time must not become a burst of catch-up steps, and histories restart.
            m_world = world;
            m_tick += 2;
            dt = std::min(dt, GameplayStepSeconds);
        }
        m_accumulator += dt;
        if (m_accumulator >= GameplayStepSeconds)
            Publish(1.0f); // transforms written during a step are its end state
        while (m_accumulator >= GameplayStepSeconds) {
            if (m_active) {
                original(GameplayStepSeconds);
                m_playersValidCached.store(PlayersValid(), std::memory_order_relaxed);
                TekkenOverlayCommon::Diagnostics::Fps().GameplaySteps++;
                ++m_tick;
                Publish(1.0f);
                GameplayStep.Emit();
            }
            m_accumulator -= GameplayStepSeconds;
        }
        // The game clock's leftover time places this whole frame between the last two steps.
        Publish(static_cast<float>(std::min(m_accumulator / GameplayStepSeconds, 1.0)));
        Frame.Emit(dt);
    });

    if (fightStart)
        m_fightStartHook = std::make_shared<FightStartHook>(
            fightStart, [this](FightStartHook::Function original, void* a, void* b, void* c) {
                original(a, b, c);
                if (PlayersValid()) // FUN_18006fec0
                    FightStart.Emit();
            });
}

TekkenGateway::~TekkenGateway() = default;

bool TekkenGateway::PlayersValid() const
{
    using TekkenOverlayCommon::DataAccess::FollowPointerChain;
    using TekkenOverlayCommon::DataAccess::IsReadable;
    if (!m_playersBase)
        return false;
    for (int64_t offset : { 0x30, 0x38 }) {
        auto slot = FollowPointerChain(reinterpret_cast<uintptr_t>(m_playersBase), { 0, offset });
        auto player = slot ? TekkenOverlayCommon::DataAccess::SafeRead<uintptr_t>(*slot) : std::nullopt;
        if (!player || !*player || !IsReadable(reinterpret_cast<void*>(*player), 0x4000))
            return false;
    }
    return true;
}

void TekkenGateway::Publish(float alpha)
{
    uint32_t bits;
    std::memcpy(&bits, &alpha, sizeof bits);
    m_visual.store((static_cast<uint64_t>(m_tick) << 32) | bits, std::memory_order_release);
}

TekkenGateway::VisualFrame TekkenGateway::Visual() const
{
    const uint64_t packed = m_visual.load(std::memory_order_acquire);
    VisualFrame frame;
    frame.Tick = static_cast<uint32_t>(packed >> 32);
    const uint32_t bits = static_cast<uint32_t>(packed);
    std::memcpy(&frame.Alpha, &bits, sizeof bits);
    return frame;
}

} // namespace Tekken8Overlay::DataAccess
