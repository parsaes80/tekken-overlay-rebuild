#pragma once
// An event: listeners are called in connection order and may disconnect while it is emitted.

#include <functional>
#include <mutex>
#include <vector>

namespace overlay {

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

} // namespace overlay
