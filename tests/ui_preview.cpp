// Renders the Settings window offscreen (no game, no GPU) to check the UI layout:
// builds the real mods with stub hook targets, loads a settings file, draws each page with the
// real page code and rasterises ImGui's draw data in software. Run under Wine:
//   ui_preview.exe <settings.yaml> <out-prefix>   ->  <out-prefix>-<page>.rgba (+ .txt size)
#include <imgui.h>
#include <imgui_internal.h>

#include <algorithm>
#include <cmath>
#include <cfloat>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <windows.h>
#include <vector>

#include "core/Paths.h"
#include "core/SettingsFile.h"
#include "game/Gameplay.h"
#include "game/GameThread.h"
#include "menu/Menu.h"
#include "menu/Pages.h"
#include "menu/Widgets.h"
#include "mods/Updater.h"
#include "mods/Watermark.h"

using namespace overlay;

// The preview has no DX12 backend; the font changer only calls this to rebuild the GPU font texture.
void ImGui_ImplDX12_InvalidateDeviceObjects() {}

static void StubGameModeTick(void*, float) {}
static void StubTekkenTick(double) {}

struct Canvas {
    int W, H;
    std::vector<float> rgb;
    const unsigned char* tex; int tw, th;
    void Clear(float r, float g, float b) { rgb.assign(size_t(W) * H * 3, 0); for (int i = 0; i < W * H; ++i) { rgb[i*3] = r; rgb[i*3+1] = g; rgb[i*3+2] = b; } }
    void Triangle(const ImDrawVert& a, const ImDrawVert& b, const ImDrawVert& c, const ImVec4& clip) {
        const float minx = std::max({ clip.x, 0.f, std::min({ a.pos.x, b.pos.x, c.pos.x }) });
        const float maxx = std::min({ clip.z, float(W), std::max({ a.pos.x, b.pos.x, c.pos.x }) });
        const float miny = std::max({ clip.y, 0.f, std::min({ a.pos.y, b.pos.y, c.pos.y }) });
        const float maxy = std::min({ clip.w, float(H), std::max({ a.pos.y, b.pos.y, c.pos.y }) });
        const float area = (b.pos.x - a.pos.x) * (c.pos.y - a.pos.y) - (b.pos.y - a.pos.y) * (c.pos.x - a.pos.x);
        if (std::fabs(area) < 1e-6f) return;
        for (int y = int(miny); y < int(std::ceil(maxy)); ++y)
            for (int x = int(minx); x < int(std::ceil(maxx)); ++x) {
                const float px = x + 0.5f, py = y + 0.5f;
                float w0 = ((b.pos.x - px) * (c.pos.y - py) - (b.pos.y - py) * (c.pos.x - px)) / area;
                float w1 = ((c.pos.x - px) * (a.pos.y - py) - (c.pos.y - py) * (a.pos.x - px)) / area;
                float w2 = 1 - w0 - w1;
                if (w0 < -1e-4f || w1 < -1e-4f || w2 < -1e-4f) continue;
                auto ch = [&](ImU32 col, int s) { return ((col >> s) & 0xFF) / 255.f; };
                float col[4];
                for (int k = 0; k < 4; ++k) col[k] = w0 * ch(a.col, k * 8) + w1 * ch(b.col, k * 8) + w2 * ch(c.col, k * 8);
                const float u = w0 * a.uv.x + w1 * b.uv.x + w2 * c.uv.x, v = w0 * a.uv.y + w1 * b.uv.y + w2 * c.uv.y;
                const int tx = std::clamp(int(u * tw), 0, tw - 1), ty = std::clamp(int(v * th), 0, th - 1);
                const unsigned char* t = tex + (size_t(ty) * tw + tx) * 4;
                const float alpha = col[3] * t[3] / 255.f;
                float* d = &rgb[(size_t(y) * W + x) * 3];
                for (int k = 0; k < 3; ++k) d[k] = d[k] * (1 - alpha) + col[k] * (t[k] / 255.f) * alpha;
            }
    }
    void Render(ImDrawData* data) {
        for (int n = 0; n < data->CmdListsCount; ++n) {
            const ImDrawList* list = data->CmdLists[n];
            for (const ImDrawCmd& cmd : list->CmdBuffer) {
                if (cmd.UserCallback) continue;
                for (unsigned i = 0; i < cmd.ElemCount; i += 3) {
                    const ImDrawIdx* idx = list->IdxBuffer.Data + cmd.IdxOffset + i;
                    const ImDrawVert* v = list->VtxBuffer.Data + cmd.VtxOffset;
                    Triangle(v[idx[0]], v[idx[1]], v[idx[2]], cmd.ClipRect);
                }
            }
        }
    }
    void Save(const std::string& path) {
        std::ofstream out(path, std::ios::binary);
        for (float f : rgb) { const unsigned char c = (unsigned char)std::clamp(int(f * 255 + 0.5f), 0, 255); out.write((const char*)&c, 1); }
        std::ofstream(path + ".txt") << W << " " << H;
    }
};

int main(int argc, char** argv)
{
    if (argc < 3) { std::puts("usage: ui_preview <settings.yaml> <out-prefix>"); return 1; }
    overlay::Paths::Initialize(GetModuleHandleA(nullptr));

    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.DisplaySize = ImVec2(960, 1500);
    io.DeltaTime = 1.0f / 60.0f;
    io.Fonts->AddFontDefault();
    unsigned char* pixels; int tw, th;
    io.Fonts->GetTexDataAsRGBA32(&pixels, &tw, &th);
    io.Fonts->SetTexID((ImTextureID)1);

    GameThread engine((void*)&StubGameModeTick);
    Gameplay tekken((void*)&StubTekkenTick, nullptr, nullptr);
    overlay::SettingsFile settings(std::filesystem::path(argv[1]).wstring());

    auto upscaler = std::make_shared<FsrUpscaler>();
    auto upscaling = std::make_shared<Upscaling>(engine, tekken, upscaler);
    auto display = std::make_shared<GraphicsSettings>(engine, tekken, *upscaling);
    auto fps = std::make_shared<FpsUnlocker>(tekken, nullptr);
    auto font = std::make_shared<MenuFont>();
    auto flags = std::make_shared<ShowFlags>(engine, nullptr, 0, 0);
    auto perf = std::make_shared<PerformanceTweaks>(engine, tekken, *flags, nullptr);
    auto fov = std::make_shared<FovChanger>(engine, nullptr);
    auto lag = std::make_shared<NetworkLag>(nullptr);
    auto console = std::make_shared<Console>(engine);
    auto interp = std::make_shared<Interpolation>(engine, tekken, nullptr, nullptr, nullptr);
    auto credits = std::make_shared<Watermark>(*display);
    auto updater = std::make_shared<Updater>(L"C:\\preview"); // never started: no network
    std::vector<std::shared_ptr<overlay::Mod>> mods { upscaling, display, fps, font, perf, flags, fov, lag, console, interp, credits, updater };
    for (auto& mod : mods) mod->Load(settings.Section(mod->SettingsKey()));

    Pages pages { fps.get(), interp.get(), fov.get(), font.get(), display.get(), perf.get(), flags.get(), lag.get(), console.get(), updater.get() };
    overlay::Menu window;
    window.AddSection("Display Settings", [pages] { DrawDisplaySettingsPage(pages); });
    window.AddSection("Misc", [pages] { DrawMiscPage(pages); });
    window.SetVisible(true);

    const char* names[] = { "display-settings", "misc", "engine-show-flags", "update-notice" };
    for (int page = 0; page < 4; ++page) {
        window.Select(page == 2 ? 0 : page);
        window.SetVisible(page < 2);
        updater->PreviewAvailable("1.3");
        for (int frame = 0; frame < 3; ++frame) {
            ImGui::NewFrame();
            if (frame > 0) { // after the window exists, make it tall enough to show the whole page
                ImGui::SetWindowPos("Settings", ImVec2(10, 10));
                ImGui::SetWindowSize("Settings", ImVec2(940, 1440));
            }
            //credits->DrawWatermark();
            window.Draw();
            if (page == 3)
                updater->DrawNotice(false);
            if (page == 2) { // the Engine Show Flags panel on its own (it sits below the fold in the page)
                ImGui::SetNextWindowPos(ImVec2(10, 10));
                ImGui::SetNextWindowSize(ImVec2(940, 1440));
                ImGui::Begin("Engine Show Flags preview");
                overlay::BeginGroupPanel("Engine Show Flags", "tooltip");
                flags->DrawSettings();
                overlay::EndGroupPanel();
                ImGui::End();
            }
            ImGui::Render();
        }
        Canvas canvas { int(io.DisplaySize.x), int(io.DisplaySize.y), {}, pixels, tw, th };
        canvas.Clear(0.22f, 0.24f, 0.28f);
        canvas.Render(ImGui::GetDrawData());
        canvas.Save(std::string(argv[2]) + "-" + names[page] + ".rgba");
        std::printf("rendered %s\n", names[page]);
    }
    return 0;
}
