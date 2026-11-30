// Every control in the menu must answer to its own clicks: no two widgets may share an ImGui ID.

#include <imgui.h>
#include <imgui_internal.h>

#include <cstdio>
#include <functional>
#include <map>
#include <memory>
#include <set>

#include <windows.h>

#include "core/Paths.h"
#include "game/Gameplay.h"
#include "game/GameThread.h"
#include "menu/Pages.h"
#include "menu/Widgets.h"

using namespace overlay;

void ImGui_ImplDX12_InvalidateDeviceObjects() {}

static int g_failures = 0;

static void Check(bool ok, const char* what)
{
    std::printf("%s %s\n", ok ? "PASS" : "FAIL", what);
    g_failures += !ok;
}

static void StubGameModeTick(void*, float) {}
static void StubTekkenTick(double) {}
static void StubProjection(void*, uint8_t, void*, void*) {}

static void Frame(const std::function<void()>& draw)
{
    ImGui::NewFrame();
    ImGui::SetNextWindowPos(ImVec2(0, 0));
    ImGui::SetNextWindowSize(ImGui::GetIO().DisplaySize);
    ImGui::Begin("test", nullptr, ImGuiWindowFlags_NoDecoration);
    draw();
    ImGui::End();
    ImGui::Render();
}

static void Click(const std::function<void()>& draw, ImVec2 position)
{
    ImGuiIO& io = ImGui::GetIO();
    io.AddMousePosEvent(position.x, position.y);
    Frame(draw);
    for (bool down : { true, false }) {
        io.AddMouseButtonEvent(0, down);
        Frame(draw);
        Frame(draw);
    }
}

// A frame-by-frame sweep of the mouse down a column; one ID hovered in two separate places is a duplicate.
static std::set<ImGuiID> FindDuplicates(const std::function<void()>& draw, float x)
{
    ImGuiIO& io = ImGui::GetIO();
    std::set<ImGuiID> seen, duplicates;
    ImGuiID last = 0;
    Frame(draw);
    for (float y = 1; y < io.DisplaySize.y; y += 2) {
        io.AddMousePosEvent(x, y);
        Frame(draw);
        Frame(draw);
        const ImGuiID id = ImGui::GetCurrentContext()->HoveredIdPreviousFrame;
        if (id == last)
            continue;
        if (id && !seen.insert(id).second)
            duplicates.insert(id);
        last = id;
    }
    return duplicates;
}

int main()
{
    Paths::Initialize(GetModuleHandleA(nullptr));
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.DisplaySize = ImVec2(960, 3000);
    io.DeltaTime = 1.0f / 60.0f;
    io.ConfigInputTrickleEventQueue = false;
    io.Fonts->AddFontDefault();
    unsigned char* pixels;
    int width, height;
    io.Fonts->GetTexDataAsRGBA32(&pixels, &width, &height);
    io.Fonts->SetTexID(reinterpret_cast<ImTextureID>(1));

    {
        bool first = false, second = false;
        ImRect rect;
        auto draw = [&] {
            BeginGroupPanel("First");
            ImGui::Checkbox("Enabled", &first);
            EndGroupPanel();
            BeginGroupPanel("Second");
            ImGui::Checkbox("Enabled", &second);
            rect = ImRect(ImGui::GetItemRectMin(), ImGui::GetItemRectMax());
            EndGroupPanel();
        };
        Frame(draw);
        Frame(draw);
        Click(draw, ImVec2(rect.Min.x + 5, rect.Min.y + 5));
        Check(second && !first, "a checkbox with the same label in another panel can be ticked");
    }

    GameThread gameThread(reinterpret_cast<void*>(&StubGameModeTick));
    Gameplay gameplay(reinterpret_cast<void*>(&StubTekkenTick), nullptr, nullptr);
    auto upscaler = std::make_shared<FsrUpscaler>();
    Upscaling upscaling(gameThread, gameplay, upscaler);
    GraphicsSettings graphics(gameThread, gameplay, upscaling);
    FpsUnlocker fps(gameplay, nullptr);
    MenuFont font;
    ShowFlags flags(gameThread, nullptr, 0, 0);
    PerformanceTweaks performance(gameThread, gameplay, flags, nullptr);
    FovChanger fov(gameThread, reinterpret_cast<void*>(&StubProjection));
    NetworkLag lag(nullptr);
    Console console(gameThread);
    Interpolation interpolation(gameThread, gameplay, nullptr, nullptr, nullptr);
    MatchmakingRecovery matchmaking(nullptr);
    Pages pages { &fps, &interpolation, &fov, &font, &graphics, &performance, &flags, &lag, &console, &matchmaking };

    for (float x : { 30.0f, 60.0f, 120.0f, 250.0f }) {
        Check(FindDuplicates([&] { DrawDisplaySettingsPage(pages); }, x).empty(), "no duplicate IDs on Display Settings");
        Check(FindDuplicates([&] { DrawMiscPage(pages); }, x).empty(), "no duplicate IDs on Misc");
    }
    std::puts(g_failures ? "SOME TESTS FAILED" : "ALL TESTS PASSED");
    return g_failures ? 1 : 0;
}
