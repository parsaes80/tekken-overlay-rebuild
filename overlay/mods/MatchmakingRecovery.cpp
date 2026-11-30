#include "mods/MatchmakingRecovery.h"

#include <imgui.h>

#include <cstddef>
#include <cstring>

#include "core/Diagnostics.h"
#include "core/Hook.h"
#include "core/Log.h"
#include "core/Memory.h"
#include "core/SettingsFile.h"
#include "menu/Widgets.h"

namespace overlay {

static_assert(offsetof(MatchmakingState, Done) == 0x8 && offsetof(MatchmakingNode, IsNil) == 0x19
              && offsetof(MatchmakingNode, Id) == 0x20 && offsetof(MatchmakingNode, State) == 0x28
              && offsetof(MatchmakingMachine, Current) == 0x10 && offsetof(MatchmakingMachine, HasCurrent) == 0x14);

constexpr auto TearDownTimeout = std::chrono::seconds(8); // it takes well under 3 s when it works
constexpr size_t UpdateSlot = 2;
// if (Done) { Done = false; ... return event 21; }
constexpr uint8_t TearDownUpdate[] = { 0x40, 0x53, 0x48, 0x83, 0xEC, 0x20, 0x80, 0x79, 0x08, 0x00,
                                       0x48, 0x8B, 0xDA, 0x74, 0x21, 0xC6, 0x41, 0x08, 0x00 };

static MatchmakingRecovery* g_instance;
static void* g_target;

extern "C" {
__attribute__((used)) void* g_overlayRunStateOriginal = nullptr;
__attribute__((used)) void OverlayBeforeState(MatchmakingMachine* machine, void* result, int state);
}

void OverlayBeforeState(MatchmakingMachine* machine, void*, int state)
{
    if (g_instance && machine)
        g_instance->OnState(*machine, state, MatchmakingRecovery::Clock::now());
}

// Jumps to the game's function instead of calling it: the game cancels tasks by throwing through it, so no frame may remain.
__attribute__((naked)) static void RunStateStub()
{
    __asm__ volatile("pushq %rcx\n"
                     "pushq %rdx\n"
                     "pushq %r8\n"
                     "pushq %r9\n"
                     "subq $0x28, %rsp\n"
                     "callq OverlayBeforeState\n"
                     "addq $0x28, %rsp\n"
                     "popq %r9\n"
                     "popq %r8\n"
                     "popq %rdx\n"
                     "popq %rcx\n"
                     "jmpq *g_overlayRunStateOriginal(%rip)\n");
}

static MatchmakingState* FindState(const MatchmakingMachine& machine, int id)
{
    constexpr int MaxDepth = 16;
    if (!machine.Head)
        return nullptr;
    const MatchmakingNode* node = machine.Head->Parent; // the root
    for (int depth = 0; node && !node->IsNil && depth < MaxDepth; ++depth) {
        if (node->Id == id)
            return node->State;
        node = node->Id < id ? node->Right : node->Left;
    }
    return nullptr;
}

static bool IsTearDown(const MatchmakingState* state)
{
    return state && std::memcmp(state->VTable[UpdateSlot], TearDownUpdate, sizeof TearDownUpdate) == 0;
}

MatchmakingRecovery::MatchmakingRecovery(void* runState)
{
    if (!runState)
        return;
    EnsureMinHookInitialized();
    g_instance = this;
    m_hooked = MH_CreateHook(runState, reinterpret_cast<void*>(&RunStateStub), &g_overlayRunStateOriginal) == MH_OK
               && MH_EnableHook(runState) == MH_OK;
    if (m_hooked)
        g_target = runState;
    else
        LOG_F(WARNING, "Matchmaking recovery could not be installed");
}

MatchmakingRecovery::~MatchmakingRecovery()
{
    if (m_hooked) {
        MH_DisableHook(g_target);
        MH_RemoveHook(g_target);
    }
    if (g_instance == this)
        g_instance = nullptr;
}

void MatchmakingRecovery::OnState(MatchmakingMachine& machine, int state, Clock::time_point now)
{
    const bool entering = !machine.HasCurrent || machine.Current != state;
    if (state != m_state && Diagnostics::IsEnabled())
        LOG_F(INFO, "[net] matchmaking state %d -> %d", m_state, state);
    m_state = state;
    if (state != TearingDown)
        return;

    MatchmakingState* tearDown = FindState(machine, TearingDown);
    if (!IsTearDown(tearDown))
        return;
    if (entering) {
        m_finishedEarly = tearDown->Done; // the state is about to forget this
        m_entered = now;
        return;
    }
    if (tearDown->Done || !m_enabled || !(m_finishedEarly || now - m_entered > TearDownTimeout))
        return;
    LOG_F(INFO, "Matchmaking was stuck after a failed connection (%s); searching again",
          m_finishedEarly ? "the session ended before the game waited for it" : "the session never reported its end");
    tearDown->Done = true; // what the missing event would have done
    m_finishedEarly = false;
    m_entered = now;
    ++m_recoveries;
}

void MatchmakingRecovery::Load(const YAML::Node& section)
{
    m_enabled = Get(section, "Enabled", true);
}

void MatchmakingRecovery::Save(YAML::Node section) const
{
    section["Enabled"] = m_enabled.load();
}

void MatchmakingRecovery::DrawSettings()
{
    DisabledScope unavailable(!m_hooked);
    bool enabled = m_enabled;
    if (ImGui::Checkbox("Recover Stuck Matchmaking", &enabled))
        m_enabled = enabled;
    HelpMarker("When connecting to an opponent fails, the game can wait forever (\"Connecting to opponent\") and ignore changes of "
               "stage or mode. This makes it search again after 8 seconds.");
    if (m_recoveries > 0) {
        ImGui::SameLine();
        ImGui::Text("(%d times)", m_recoveries.load());
    }
}

} // namespace overlay
