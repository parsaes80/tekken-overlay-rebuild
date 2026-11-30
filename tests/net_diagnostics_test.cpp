// What NetDiagnostics writes: no public addresses or secrets, and only state changes.

#include <windows.h>

#include <algorithm>
#include <cstdio>
#include <cstring>

#include "game/NetDiagnostics.h"

using namespace overlay;

static int g_failures = 0;

static void Check(bool ok, const char* what)
{
    std::printf("%s %s\n", ok ? "PASS" : "FAIL", what);
    g_failures += !ok;
}

static volatile int g_waits, g_ticks;

__attribute__((noinline)) static void Wait(void* task, int ticks)
{
    g_waits = g_waits + 1;
    g_ticks = ticks;
    if (!task)
        throw 7; // how the game cancels a task
}

__attribute__((noinline)) static int Inner(void* task, int ticks)
{
    void (*volatile wait)(void*, int) = &Wait;
    wait(task, ticks);
    return g_ticks + 1;
}

__attribute__((noinline)) static int Outer(void* task, int ticks)
{
    return Inner(task, ticks) * 2;
}

int main()
{
    Check(RedactAddresses("Hole-punching to 7 203.0.113.9:4500 finished") == "Hole-punching to 7 <public>:4500 finished", "removes public IPv4");
    Check(RedactAddresses("from=192.168.122.1:7777") == "from=192.168.122.*:7777", "keeps which private network it was");
    Check(RedactAddresses("peer 172.20.1.2, 172.40.1.2") == "peer 172.20.1.*, <public>", "tells private ranges apart");
    Check(RedactAddresses("at [2001:db8:85a3::8a2e:370:7334]:80") == "at [<ipv6>]:80", "removes IPv6");
    Check(RedactAddresses("fe80::1 and ::1") == "<ipv6> and <ipv6>", "removes short IPv6");
    Check(RedactAddresses("12:34:56 Diarkis::P2P failed after 5000 ms, code 4") == "12:34:56 Diarkis::P2P failed after 5000 ms, code 4", "leaves times, names and numbers");
    Check(RedactAddresses("").empty() && RedactAddresses("abc") == "abc", "leaves plain text");
    Check(IsSecret("SetEncryptionKeys(key: 00)") && IsSecret("SetSessionID(sid: abc...)") && !IsSecret("Hole-punch thread started"), "recognises secrets");

    alignas(8) uint32_t block[8] = { 1, 2, 0x0101, 0x12345678, 0, 0, 0, 0 };
    FieldWatcher watcher("block", sizeof block);
    const auto address = reinterpret_cast<uintptr_t>(block);
    Check(watcher.Poll(address).empty(), "the first look reports nothing");
    block[1] = 8;
    block[2] = 0x0001;
    block[3] = 0x87654321;
    const auto lines = watcher.Poll(address);
    Check(lines.size() == 2 && lines[0] == "block+4: 2 -> 8" && lines[1] == "block+8: 00000101 -> 00000001", "reports states and flags, not pointers");
    Check(watcher.Poll(address).empty(), "nothing while nothing changes");
    size_t reported = 0;
    for (uint32_t i = 0; i < 500; ++i) {
        block[5] = 100 + i;
        reported += watcher.Poll(address).size();
    }
    Check(reported > 10 && reported < 100, "stops reporting a counter that never stops");
    Check(watcher.Poll(0).empty() && watcher.Poll(address).empty(), "survives a block that goes away");

    {
        TaskWatcher tasks;
        Check(tasks.Install(reinterpret_cast<void*>(&Wait)), "hooks the wait function");
        int task = 0;
        Check(tasks.Poll().empty(), "starts sampling");
        Check(Outer(&task, 20) == 42 && g_waits == 1 && g_ticks == 20, "the game's function still gets its arguments");
        bool cancelled = false;
        try {
            Outer(nullptr, 1);
        } catch (int value) {
            cancelled = value == 7;
        }
        Check(cancelled, "an exception passes through");
        Sleep(600);
        const auto lines = tasks.Poll();
        Check(lines.size() >= 2 && lines[0].rfind("place ", 0) == 0 && lines.back().rfind("waiting at +", 0) == 0, "reports where tasks wait");
        Check(!lines.empty() && std::count(lines[0].begin(), lines[0].end(), ' ') >= 4, "with the functions that led there");
    }
    Check(Outer(reinterpret_cast<void*>(1), 5) == 12, "unhooked afterwards");

    std::puts(g_failures ? "SOME TESTS FAILED" : "ALL TESTS PASSED");
    return g_failures ? 1 : 0;
}
