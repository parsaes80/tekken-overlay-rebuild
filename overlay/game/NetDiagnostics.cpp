#include "game/NetDiagnostics.h"

#include <windows.h>

#include <atomic>
#include <cctype>
#include <cstdio>
#include <cstring>
#include <mutex>
#include <unordered_map>

#include "core/Hook.h"
#include "core/Log.h"
#include "core/Memory.h"

namespace overlay {

// ---- the netcode's (Diarkis) own log -----------------------------------------------------------------------------

struct MsvcString {
    union {
        char Buffer[16];
        const char* Pointer;
    };
    size_t Size, Capacity;
    std::string Copy() const { return { Capacity > 15 ? Pointer : Buffer, Size < 2048 ? Size : 2048 }; }
};

struct DelegateLogger {
    void** VTable;
    MsvcString Name;
    uint8_t Level;
};

constexpr uint8_t LevelDebug = 1, LevelInfo = 2, LevelWarn = 3;
constexpr size_t SlotGetLevel = 1, SlotLog = 2;
using GetLevelFn = uint8_t (*)(DelegateLogger*);
using LogFn = void (*)(DelegateLogger*, uint8_t level, const MsvcString* message, uint8_t flag);
static GetLevelFn g_getLevel;
static LogFn g_log;
static void** g_loggerVTable;

// The lowest level to capture, or -1 for nothing: the DUMP loggers write whole packets.
static int WantedLevel(const DelegateLogger* logger)
{
    const std::string name = logger->Name.Copy();
    if (name.find("DUMP") != std::string::npos)
        return -1;
    return name.find("Match") != std::string::npos ? LevelDebug : LevelInfo;
}

// Callers skip building messages below this level.
static uint8_t GetLevel(DelegateLogger* logger)
{
    const uint8_t own = g_getLevel(logger);
    const int wanted = WantedLevel(logger);
    return wanted < 0 || own < wanted ? own : static_cast<uint8_t>(wanted);
}

// At most this many lines a second, except for warnings and errors.
static bool WithinBudget()
{
    constexpr int LinesPerSecond = 25;
    static std::atomic<uint64_t> second { 0 };
    static std::atomic<int> lines { 0 }, dropped { 0 };
    const uint64_t now = GetTickCount64() / 1000;
    if (second.exchange(now) != now) {
        lines = 0;
        if (const int count = dropped.exchange(0))
            LOG_F(INFO, "[net] (%d more lines not logged)", count);
    }
    if (++lines <= LinesPerSecond)
        return true;
    ++dropped;
    return false;
}

static void Log(DelegateLogger* logger, uint8_t level, const MsvcString* message, uint8_t flag)
{
    static const char* const names[] = { "VERB", "DBUG", "INFO", "WARN", "FAIL", "CRIT" };
    const int wanted = WantedLevel(logger);
    if (wanted >= 0 && level >= wanted && message) {
        const std::string text = message->Copy();
        if (!IsSecret(text) && (level >= LevelWarn || WithinBudget()))
            LOG_F(INFO, "[net] %s %s: %s", level < 6 ? names[level] : "?", logger->Name.Copy().c_str(), RedactAddresses(text).c_str());
    }
    g_log(logger, level, message, flag);
}

bool IsSecret(const std::string& text)
{
    for (const char* word : { "key:", "Keys", "iv:", "sid:", "SessionID", "span:", "payload:", "token", "Token" })
        if (text.find(word) != std::string::npos)
            return true;
    return false;
}

std::string RedactAddresses(const std::string& text)
{
    std::string result;
    for (size_t i = 0; i < text.size();) {
        const bool start = std::isxdigit(static_cast<unsigned char>(text[i])) || text[i] == ':';
        if (!start || (i > 0 && std::isalnum(static_cast<unsigned char>(text[i - 1])))) {
            result += text[i++];
            continue;
        }
        unsigned a, b, c, d;
        int length = 0;
        if (std::sscanf(text.c_str() + i, "%3u.%3u.%3u.%3u%n", &a, &b, &c, &d, &length) == 4 && length > 0 && a < 256 && b < 256
            && c < 256 && d < 256) {
            const bool isPrivate = a == 10 || a == 127 || (a == 192 && b == 168) || (a == 172 && b >= 16 && b < 32)
                                   || (a == 169 && b == 254) || (a == 100 && b >= 64 && b < 128);
            char replacement[32];
            std::snprintf(replacement, sizeof replacement, "%u.%u.%u.*", a, b, c);
            result += isPrivate ? replacement : "<public>";
            i += static_cast<size_t>(length);
            continue;
        }
        size_t end = i;
        int colons = 0;
        while (end < text.size() && (std::isxdigit(static_cast<unsigned char>(text[end])) || text[end] == ':'))
            colons += text[end++] == ':';
        const std::string word = text.substr(i, end - i);
        const bool isIpv6 = colons >= 3 || (colons == 2 && word.find("::") != std::string::npos && word.size() > 2);
        result += isIpv6 ? "<ipv6>" : word;
        i = end;
    }
    return result;
}

// ---- where the game's paused tasks are waiting -------------------------------------------------------------------

static std::atomic<bool> g_capturing { false };
static std::mutex g_waitsMutex;
static std::unordered_map<const void*, std::vector<uintptr_t>> g_waits; // task -> return addresses, innermost first
static uintptr_t g_textBegin, g_textEnd;
static void* g_waitTarget;

std::vector<uintptr_t> FindReturnAddresses(const uintptr_t* stack, const uintptr_t* end, uintptr_t textBegin, uintptr_t textEnd)
{
    constexpr size_t MaxFrames = 14;
    std::vector<uintptr_t> frames;
    for (; stack < end && frames.size() < MaxFrames; ++stack) {
        const uintptr_t address = *stack;
        if (address < textBegin + 8 || address >= textEnd)
            continue;
        const auto* code = reinterpret_cast<const uint8_t*>(address);
        const auto indirect = [&](int length) { return code[-length] == 0xFF && (code[-length + 1] & 0x38) == 0x10; };
        if (code[-5] == 0xE8 || indirect(2) || indirect(3) || indirect(6) || indirect(7))
            frames.push_back(address);
    }
    return frames;
}

extern "C" {
__attribute__((used)) void* g_overlayWaitOriginal = nullptr;
__attribute__((used)) void OverlayRecordWait(const void* task, const uintptr_t* stack);
}

void OverlayRecordWait(const void* task, const uintptr_t* stack)
{
    if (!g_capturing.load(std::memory_order_relaxed))
        return;
    constexpr size_t MaxScan = 0x400;
    const auto* base = reinterpret_cast<const uintptr_t*>(reinterpret_cast<const NT_TIB*>(NtCurrentTeb())->StackBase);
    auto frames = FindReturnAddresses(stack, stack + MaxScan < base ? stack + MaxScan : base, g_textBegin, g_textEnd);
    std::lock_guard lock(g_waitsMutex);
    g_waits[task] = std::move(frames);
}

// Jumps to the game's function instead of calling it: the game cancels tasks by throwing through it, so no frame may remain.
__attribute__((naked)) static void WaitStub()
{
    __asm__ volatile("pushq %rcx\n"
                     "pushq %rdx\n"
                     "pushq %r8\n"
                     "pushq %r9\n"
                     "subq $0x28, %rsp\n"
                     "leaq 0x48(%rsp), %rdx\n"
                     "callq OverlayRecordWait\n"
                     "addq $0x28, %rsp\n"
                     "popq %r9\n"
                     "popq %r8\n"
                     "popq %rdx\n"
                     "popq %rcx\n"
                     "jmpq *g_overlayWaitOriginal(%rip)\n");
}

bool TaskWatcher::Install(void* waitFunction)
{
    const ModuleRange game = GetMainModule();
    auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS64*>(game.Base + reinterpret_cast<const IMAGE_DOS_HEADER*>(game.Base)->e_lfanew);
    auto* section = IMAGE_FIRST_SECTION(nt);
    for (int i = 0; i < nt->FileHeader.NumberOfSections; ++i)
        if (section[i].Characteristics & IMAGE_SCN_MEM_EXECUTE) {
            g_textBegin = game.Base + section[i].VirtualAddress;
            g_textEnd = g_textBegin + section[i].Misc.VirtualSize;
            break;
        }
    EnsureMinHookInitialized();
    if (MH_CreateHook(waitFunction, reinterpret_cast<void*>(&WaitStub), &g_overlayWaitOriginal) != MH_OK
        || MH_EnableHook(waitFunction) != MH_OK)
        return false;
    g_waitTarget = waitFunction;
    return true;
}

TaskWatcher::~TaskWatcher()
{
    g_capturing = false;
    if (g_waitTarget) {
        MH_DisableHook(g_waitTarget);
        MH_RemoveHook(g_waitTarget);
        g_waitTarget = nullptr;
    }
}

std::vector<std::string> TaskWatcher::Poll()
{
    const auto now = std::chrono::steady_clock::now();
    std::vector<std::string> lines;
    if (!g_waitTarget || now < m_next)
        return lines;
    m_next = now + std::chrono::milliseconds(500);
    g_capturing = !g_capturing;
    if (g_capturing)
        return lines;

    std::unordered_map<const void*, std::vector<uintptr_t>> waits;
    {
        std::lock_guard lock(g_waitsMutex);
        waits.swap(g_waits);
    }
    std::set<int> active;
    for (const auto& [task, frames] : waits) {
        const auto [it, isNew] = m_places.try_emplace(frames, static_cast<int>(m_places.size()));
        active.insert(it->second);
        if (!isNew)
            continue;
        std::string line = "place " + std::to_string(it->second) + " =";
        for (uintptr_t frame : frames) {
            char text[24];
            std::snprintf(text, sizeof text, " %llX", static_cast<unsigned long long>(frame - GetMainModule().Base));
            line += text;
        }
        lines.push_back(line);
    }
    if (active != m_active) {
        std::string line = "waiting at";
        for (int place : active)
            line += (m_active.count(place) ? " " : " +") + std::to_string(place);
        for (int place : m_active)
            if (!active.count(place))
                line += " -" + std::to_string(place);
        lines.push_back(line);
        m_active = std::move(active);
    }
    return lines;
}

// ---- the game's matchmaking state --------------------------------------------------------------------------------

std::vector<std::string> FieldWatcher::Poll(uintptr_t address)
{
    constexpr int MaxChanges = 60;         // after that it is a timer or a pointer
    constexpr uint32_t SmallValue = 0x10000;
    std::vector<std::string> lines;
    if (!address || !IsReadable(reinterpret_cast<void*>(address), m_bytes)) {
        m_address = 0;
        return lines;
    }
    const size_t count = m_bytes / 4;
    std::vector<uint32_t> values(count);
    std::memcpy(values.data(), reinterpret_cast<void*>(address), m_bytes);
    if (address == m_address)
        for (size_t i = 0; i < count; ++i) {
            const uint32_t was = m_values[i], now = values[i];
            const auto small = [](uint32_t v) { return v < SmallValue || v == 0xFFFFFFFF; };
            // Bytes next to each other make larger numbers: show those in hex.
            const auto flags = [](uint32_t v) { return (v & 0xFEFEFEFE) == 0; };
            if (was == now || m_changes[i] >= MaxChanges || !((small(was) && small(now)) || (flags(was) && flags(now))))
                continue;
            ++m_changes[i];
            char line[96];
            std::snprintf(line, sizeof line, flags(was) && flags(now) ? "%s+%zX: %08X -> %08X" : "%s+%zX: %d -> %d", m_name, i * 4, was, now);
            lines.push_back(line);
        }
    else
        m_changes.assign(count, 0);
    m_address = address;
    m_values = std::move(values);
    return lines;
}

static uintptr_t CallTarget(uintptr_t instruction)
{
    const auto bytes = SafeRead<uint64_t>(instruction);
    return bytes && (*bytes & 0xFF) == 0xE8 ? instruction + 5 + static_cast<int32_t>(*bytes >> 8) : 0;
}

// The variable read by `opcode disp32` at this address.
static uintptr_t Operand(uintptr_t instruction, uint32_t opcode)
{
    const auto bytes = SafeRead<uint64_t>(instruction);
    return bytes && (*bytes & 0xFFFFFF) == opcode ? instruction + 7 + static_cast<int32_t>(*bytes >> 24) : 0;
}

void NetDiagnostics::Resolve()
{
    constexpr uint32_t MovRax = 0x058B48, MovRsi = 0x358B48, MovzxEax = 0x05B60F;
    uintptr_t at = 0;
    try {
        at = ResolvePattern("E8 ?? ?? ?? ?? 48 8B 35 ?? ?? ?? ?? 0F B6 E8 48 8B 8E 60 03 00 00 E8 ?? ?? ?? ?? E8 ?? ?? ?? ?? "
                            "48 8B F8 48 85 C0 74");
    } catch (const std::exception& e) {
        LOG_F(WARNING, "[net] matchmaking state: %s", e.what());
        return;
    }
    m_searching = Operand(CallTarget(at), MovzxEax);
    m_manager = Operand(at + 5, MovRsi);
    m_scene = Operand(CallTarget(at + 0x1B), MovRax);
    m_sequence = Operand(CallTarget(CallTarget(at + 0x54) + 0xD) + 0xF, MovRax);
    LOG_F(INFO, "[net] matchmaking state: manager %d scene %d searching %d sequence %d", m_manager != 0, m_scene != 0,
          m_searching != 0, m_sequence != 0);
}

NetDiagnostics::NetDiagnostics(Gameplay& gameplay)
{
    Resolve();
    if (void** vtable = FindVTable(".?AVDelegateLogger@@")) {
        g_loggerVTable = vtable;
        g_getLevel = reinterpret_cast<GetLevelFn>(vtable[SlotGetLevel]);
        g_log = reinterpret_cast<LogFn>(vtable[SlotLog]);
        PatchSlot(&vtable[SlotLog], reinterpret_cast<void*>(&Log));
        PatchSlot(&vtable[SlotGetLevel], reinterpret_cast<void*>(&GetLevel));
        LOG_F(INFO, "[net] capturing the netcode's messages");
    } else {
        LOG_F(WARNING, "[net] the netcode's logger was not found");
    }
    try {
        void* wait = reinterpret_cast<void*>(ResolvePattern("40 53 48 83 EC 20 48 8B D9 48 8B 49 20 89 51 18 48 8B 49 08 FF 15"));
        LOG_F(INFO, "[net] task watcher %s", m_tasks.Install(wait) ? "on" : "failed");
    } catch (const std::exception& e) {
        LOG_F(WARNING, "[net] task watcher: %s", e.what());
    }
    gameplay.Frame.Connect([this](double) { Update(); });
    gameplay.FightStart.Connect([] { LOG_F(INFO, "[net] fight start"); });
}

NetDiagnostics::~NetDiagnostics()
{
    if (!g_loggerVTable)
        return;
    PatchSlot(&g_loggerVTable[SlotGetLevel], reinterpret_cast<void*>(g_getLevel));
    PatchSlot(&g_loggerVTable[SlotLog], reinterpret_cast<void*>(g_log));
    g_loggerVTable = nullptr;
}

void NetDiagnostics::Update()
{
    using std::chrono::milliseconds;
    const auto now = std::chrono::steady_clock::now();
    constexpr auto Hitch = milliseconds(100);
    if (m_lastFrame.time_since_epoch().count() != 0 && now - m_lastFrame > Hitch)
        LOG_F(INFO, "[net] hitch: %lld ms without a game tick",
              static_cast<long long>(std::chrono::duration_cast<milliseconds>(now - m_lastFrame).count()));
    m_lastFrame = now;
    for (const std::string& line : m_tasks.Poll())
        LOG_F(INFO, "[net] task %s", line.c_str());

    const auto pointer = [](uintptr_t address) { return address ? SafeRead<uintptr_t>(address).value_or(0) : 0; };
    const uintptr_t manager = pointer(m_manager), scene = pointer(m_scene), sequence = pointer(m_sequence);
    const int searching = m_searching ? SafeRead<uint8_t>(m_searching).value_or(0xFF) : -1;
    if (searching != m_lastSearching || (scene != 0) != (m_lastScene != 0)) {
        LOG_F(INFO, "[net] searching %d, matchmaking scene %s", searching, scene ? "exists" : "none");
        m_lastSearching = searching;
        m_lastScene = scene != 0;
    }
    if (sequence != m_lastSequence) {
        LOG_F(INFO, "[net] matchmaking sequence %s", !sequence ? "ended" : m_lastSequence ? "replaced" : "started");
        m_lastSequence = sequence;
    }
    const auto report = [](FieldWatcher& watcher, uintptr_t address) {
        for (const std::string& line : watcher.Poll(address))
            if (WithinBudget())
                LOG_F(INFO, "[net] state %s", line.c_str());
    };
    report(m_managerFields, manager ? pointer(manager + 0x360) : 0);
    report(m_sceneFields, scene);
    report(m_sceneState, scene ? pointer(scene + 0x120) : 0);
    report(m_sequenceFields, sequence);
}

} // namespace overlay
