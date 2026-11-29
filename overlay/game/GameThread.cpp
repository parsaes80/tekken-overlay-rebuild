#include "game/GameThread.h"

#include "core/Hook.h"
#include "core/Log.h"
#include "game/Unreal.h"

namespace overlay {

using GameModeTickHook = Hook<void(void* gameMode, float deltaSeconds), 1>;

GameThread::GameThread(void* gameModeTick)
{
    m_hook = std::make_shared<GameModeTickHook>(
        gameModeTick, [this](GameModeTickHook::Function original, void* gameMode, float deltaSeconds) {
            original(gameMode, deltaSeconds);
            RunQueuedTasks();
            PostTick.Emit();
        });
}

GameThread::~GameThread() = default;

void GameThread::Run(std::function<void()> task)
{
    std::lock_guard lock(m_mutex);
    m_tasks.push_back(std::move(task));
}

void GameThread::ExecuteConsoleCommand(std::wstring command)
{
    Run([command = std::move(command)] { unreal::ExecuteConsoleCommand(command); });
}

void GameThread::RunQueuedTasks()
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

} // namespace overlay
