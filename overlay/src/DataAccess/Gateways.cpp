#include "DataAccess/Gateways.h"

#include <algorithm>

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
        m_accumulator += dt;
        while (m_accumulator >= GameplayStepSeconds) {
            if (m_active) {
                m_lastStep = std::chrono::steady_clock::now();
                original(GameplayStepSeconds);
                m_playersValidCached.store(PlayersValid(), std::memory_order_relaxed);
                TekkenOverlayCommon::Diagnostics::Fps().GameplaySteps++;
                GameplayStep.Emit();
            }
            m_accumulator -= GameplayStepSeconds;
        }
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

float TekkenGateway::StepAlpha() const
{
    const double elapsed = std::chrono::duration<double>(std::chrono::steady_clock::now() - m_lastStep).count();
    return static_cast<float>(std::clamp(m_speed * elapsed / GameplayStepSeconds, 0.0, 1.0));
}

} // namespace Tekken8Overlay::DataAccess
