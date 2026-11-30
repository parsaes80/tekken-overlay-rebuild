// Matchmaking recovery against a copy of the game's state machine, including the event that gets lost.

#include <windows.h>

#include <cstdio>
#include <cstring>

#include "mods/MatchmakingRecovery.h"

using namespace overlay;
using std::chrono::milliseconds;
using std::chrono::seconds;

static int g_failures = 0;

static void Check(bool ok, const char* what)
{
    std::printf("%s %s\n", ok ? "PASS" : "FAIL", what);
    g_failures += !ok;
}

// The first bytes of the game's update function for state 10, and of another state's.
static const uint8_t TearDownCode[] = { 0x40, 0x53, 0x48, 0x83, 0xEC, 0x20, 0x80, 0x79, 0x08, 0x00, 0x48, 0x8B, 0xDA, 0x74, 0x21, 0xC6, 0x41, 0x08, 0x00, 0x48 };
static const uint8_t OtherCode[32] = { 0x48, 0x89 };
static const uint8_t* const TearDownVTable[] = { OtherCode, OtherCode, TearDownCode, OtherCode };
static const uint8_t* const OtherVTable[] = { OtherCode, OtherCode, OtherCode, OtherCode };

struct Game {
    MatchmakingState TearDown { TearDownVTable, false }, Other { OtherVTable, false };
    MatchmakingNode Head {}, Nodes[11] {};
    MatchmakingMachine Machine {};
    int State = 3;
    int Destroyed = 0; // DestroySession calls

    Game()
    {
        Head = { &Head, &Head, &Head, true, true, 0, nullptr };
        for (int i = 0; i < 11; ++i)
            Nodes[i] = { &Head, &Head, &Head, true, false, i, i == 10 ? &TearDown : &Other };
        // A tree with root 5.
        Head.Parent = &Nodes[5];
        Nodes[5].Left = &Nodes[2], Nodes[5].Right = &Nodes[8];
        Nodes[2].Left = &Nodes[1], Nodes[2].Right = &Nodes[3];
        Nodes[8].Left = &Nodes[6], Nodes[8].Right = &Nodes[9];
        Nodes[9].Right = &Nodes[10];
        Machine = { &Head, 11, 0, false };
    }

    // What the game does every step.
    void Run()
    {
        if (!Machine.HasCurrent || Machine.Current != State)
            if (State == 10) {
                TearDown.Done = false;
                ++Destroyed;
            }
        Machine.Current = State;
        Machine.HasCurrent = true;
        if (State == 10 && TearDown.Done) {
            TearDown.Done = false;
            State = 3;
        }
    }
};

static volatile int g_runs;
static void* volatile g_arguments[4];

__attribute__((noinline)) static void RunState(MatchmakingMachine* machine, void* result, int state, void* task)
{
    g_runs = g_runs + 1;
    g_arguments[0] = machine, g_arguments[1] = result, g_arguments[2] = reinterpret_cast<void*>(static_cast<intptr_t>(state)), g_arguments[3] = task;
    if (state == 99)
        throw 5;
}

int main()
{
    const auto start = MatchmakingRecovery::Clock::now();
    auto play = [&](MatchmakingRecovery& recovery, Game& game, milliseconds from, milliseconds to, auto event) {
        for (auto t = from; t < to; t += milliseconds(16)) {
            event(t);
            recovery.OnState(game.Machine, game.State, start + t);
            game.Run();
        }
    };
    auto nothing = [](milliseconds) {};

    {
        MatchmakingRecovery recovery(nullptr);
        Game game;
        play(recovery, game, milliseconds(0), seconds(1), nothing);
        game.State = 10;
        play(recovery, game, seconds(1), seconds(4), [&](milliseconds t) { if (t >= seconds(3) && game.State == 10) game.TearDown.Done = true; });
        Check(game.State == 3 && game.Destroyed == 1, "a tear-down that works is left alone");
    }
    {
        MatchmakingRecovery recovery(nullptr);
        Game game;
        play(recovery, game, milliseconds(0), seconds(1), nothing);
        game.State = 10;
        game.TearDown.Done = true; // the event comes before the state is entered, which wipes it
        play(recovery, game, seconds(1), seconds(1) + milliseconds(100), nothing);
        Check(game.State == 3 && game.Destroyed == 1, "an event that came too early is recovered at once");
    }
    {
        MatchmakingRecovery recovery(nullptr);
        Game game;
        play(recovery, game, milliseconds(0), seconds(1), nothing);
        game.State = 10;
        play(recovery, game, seconds(1), seconds(8), nothing);
        Check(game.State == 10, "waits 8 seconds for the event");
        play(recovery, game, seconds(8), seconds(10), nothing);
        Check(game.State == 3, "an event that never comes is recovered after that");
        game.State = 10;
        play(recovery, game, seconds(10), seconds(17), nothing);
        Check(game.State == 10, "the next tear-down gets its full time");
        play(recovery, game, seconds(17), seconds(19), nothing);
        Check(game.State == 3 && game.Destroyed == 2, "and is recovered too");
    }
    {
        MatchmakingRecovery recovery(nullptr);
        Game game;
        game.State = 6;
        play(recovery, game, milliseconds(0), seconds(60), nothing);
        Check(game.State == 6 && !game.Other.Done && !game.TearDown.Done, "other states are never touched");
    }
    {
        MatchmakingRecovery recovery(nullptr);
        recovery.Load(YAML::Load("{Enabled: false}"));
        Game game;
        game.State = 10;
        play(recovery, game, milliseconds(0), seconds(30), nothing);
        Check(game.State == 10, "does nothing when turned off");
    }
    {
        MatchmakingRecovery recovery(nullptr);
        Game game;
        game.TearDown.VTable = OtherVTable; // the game was updated
        game.State = 10;
        play(recovery, game, milliseconds(0), seconds(30), nothing);
        Check(game.State == 10 && !game.TearDown.Done, "does nothing if the game's code is different");
    }
    {
        MatchmakingRecovery recovery(reinterpret_cast<void*>(&RunState));
        Game game;
        void (*volatile run)(MatchmakingMachine*, void*, int, void*) = &RunState;
        int result = 0, task = 0;
        run(&game.Machine, &result, 10, &task);
        Check(g_runs == 1 && g_arguments[0] == &game.Machine && g_arguments[1] == &result
                  && g_arguments[2] == reinterpret_cast<void*>(intptr_t(10)) && g_arguments[3] == &task,
              "the hooked function gets its arguments");
        bool thrown = false;
        try {
            run(&game.Machine, &result, 99, &task);
        } catch (int value) {
            thrown = value == 5;
        }
        Check(thrown, "an exception passes through the hook");
        game.Machine.Current = 10;
        game.Machine.HasCurrent = true;
        game.TearDown.Done = false;
        run(&game.Machine, &result, 10, &task);
        Check(!game.TearDown.Done, "and it doesn't recover too soon");
    }
    std::puts(g_failures ? "SOME TESTS FAILED" : "ALL TESTS PASSED");
    return g_failures ? 1 : 0;
}
