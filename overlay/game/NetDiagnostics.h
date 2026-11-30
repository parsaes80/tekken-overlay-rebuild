#pragma once
// Logs what online matchmaking is doing: the netcode's own messages and changes in the game's matchmaking state.
// Read only. Runs only while a file named "fps-diag" is next to the DLL.

#include <chrono>
#include <cstdint>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "game/Gameplay.h"

namespace overlay {

// Public addresses are removed and private ones lose their last part, since logs get shared.
std::string RedactAddresses(const std::string& text);
bool IsSecret(const std::string& text); // session IDs and encryption keys

// Reports small integers (states, flags, counters) that change in a block of memory, but not ones that never stop.
class FieldWatcher {
public:
    FieldWatcher(const char* name, size_t bytes) : m_name(name), m_bytes(bytes) {}
    std::vector<std::string> Poll(uintptr_t address); // one line per change; empty after the block moved

private:
    const char* m_name;
    size_t m_bytes;
    uintptr_t m_address = 0;
    std::vector<uint32_t> m_values;
    std::vector<int> m_changes;
};

// Code addresses on a stack, innermost first.
std::vector<uintptr_t> FindReturnAddresses(const uintptr_t* stack, const uintptr_t* end, uintptr_t textBegin, uintptr_t textEnd);

// Samples where the game's tasks (fibers that pause until a later tick) are waiting.
class TaskWatcher {
public:
    ~TaskWatcher();
    bool Install(void* waitFunction); // void wait(task, ticks)
    std::vector<std::string> Poll();  // new places, and changes in which are in use; samples every other half second

private:
    std::map<std::vector<uintptr_t>, int> m_places;
    std::set<int> m_active;
    std::chrono::steady_clock::time_point m_next;
};

class NetDiagnostics {
public:
    explicit NetDiagnostics(Gameplay& gameplay);
    ~NetDiagnostics();

private:
    void Resolve();
    void Update(); // game thread, every rendered frame

    uintptr_t m_manager = 0;   // address of the pointer to the game's scene manager
    uintptr_t m_scene = 0;     // address of the pointer to the running matchmaking scene
    uintptr_t m_searching = 0; // address of the "searching" flag
    uintptr_t m_sequence = 0;  // address of the pointer to the matchmaking sequence
    FieldWatcher m_managerFields { "manager", 0x100 }, m_sceneFields { "scene", 0x200 }, m_sceneState { "scene+120", 0x100 },
        m_sequenceFields { "sequence", 0x58 };
    int m_lastSearching = -1, m_lastScene = -1;
    uintptr_t m_lastSequence = 0;
    std::chrono::steady_clock::time_point m_lastFrame;
    TaskWatcher m_tasks;
};

} // namespace overlay
