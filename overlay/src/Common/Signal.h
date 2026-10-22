#pragma once
// Minimal stand-in for the vdk::signal library the original uses for every event
// (Present, tick, window messages, Save button...). connect() returns an id; emit()
// calls listeners in connection order. Listeners may disconnect themselves while
// being emitted.

#include <functional>
#include <mutex>
#include <vector>

namespace TekkenOverlayCommon {

template <typename... Args>
class Signal {
public:
    using Listener = std::function<void(Args...)>;

    int Connect(Listener listener)
    {
        std::lock_guard lock(m_mutex);
        m_listeners.push_back({ ++m_nextId, std::move(listener) });
        return m_nextId;
    }

    void Disconnect(int id)
    {
        std::lock_guard lock(m_mutex);
        std::erase_if(m_listeners, [id](const auto& entry) { return entry.Id == id; });
    }

    void Emit(Args... args)
    {
        std::vector<Entry> snapshot;
        {
            std::lock_guard lock(m_mutex);
            snapshot = m_listeners;
        }
        for (auto& entry : snapshot)
            entry.Function(args...);
    }

private:
    struct Entry {
        int Id;
        Listener Function;
    };
    std::mutex m_mutex;
    std::vector<Entry> m_listeners;
    int m_nextId = 0;
};

} // namespace TekkenOverlayCommon
