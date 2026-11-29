#pragma once
// Runs tasks on the game thread, the only place engine objects may be changed (AGameModeBase::Tick hook).

#include <deque>
#include <functional>
#include <memory>
#include <mutex>
#include <string>

#include "core/Signal.h"

namespace overlay {

class GameThread {
public:
    explicit GameThread(void* gameModeTick);
    ~GameThread();

    void Run(std::function<void()> task);
    void ExecuteConsoleCommand(std::wstring command);

    Signal<> PostTick;

private:
    void RunQueuedTasks();

    std::mutex m_mutex;
    std::deque<std::function<void()>> m_tasks;
    std::shared_ptr<void> m_hook;
};

} // namespace overlay
