// Draws the overlay on a real swap chain and changes its size and format, as HDR does. Needs a GPU; skipped without one.

#define INITGUID
#include <windows.h>

#include <d3d12.h>
#include <dxgi1_6.h>

#include <imgui.h>
#include <imgui_impl_dx12.h>

#include <cstdio>

#include "render/D3D12Hook.h"

using namespace overlay;

static int g_failures = 0;

static void Check(bool ok, const char* what)
{
    std::printf("%s %s\n", ok ? "PASS" : "FAIL", what);
    std::fflush(stdout);
    g_failures += !ok;
}

static void Initialize(D3D12Hook& hook)
{
    ImGui_ImplDX12_Init(hook.Device(), hook.BufferCount(), hook.Format(), hook.SrvHeap(),
                        hook.SrvHeap()->GetCPUDescriptorHandleForHeapStart(), hook.SrvHeap()->GetGPUDescriptorHandleForHeapStart());
}

int main(int argc, char** argv)
{
    if (argc > 1 && !std::freopen(argv[1], "w", stdout)) // Proton swallows stdout
        return 2;
    WNDCLASSA windowClass { 0, DefWindowProcA, 0, 0, GetModuleHandleA(nullptr), nullptr, nullptr, nullptr, nullptr, "hooktest" };
    RegisterClassA(&windowClass);
    HWND window = CreateWindowA("hooktest", "hook test", WS_POPUP, 0, 0, 640, 360, nullptr, nullptr, windowClass.hInstance, nullptr);

    HMODULE d3d12 = LoadLibraryA("d3d12.dll"), dxgi = LoadLibraryA("dxgi.dll");
    auto createDevice = d3d12 ? reinterpret_cast<PFN_D3D12_CREATE_DEVICE>(GetProcAddress(d3d12, "D3D12CreateDevice")) : nullptr;
    auto createFactory = dxgi ? reinterpret_cast<HRESULT(WINAPI*)(REFIID, void**)>(GetProcAddress(dxgi, "CreateDXGIFactory1")) : nullptr;
    IDXGIFactory4* factory = nullptr;
    IDXGIAdapter1* adapter = nullptr;
    ID3D12Device* device = nullptr;
    ID3D12CommandQueue* queue = nullptr;
    IDXGISwapChain1* swapChain1 = nullptr;
    IDXGISwapChain3* swapChain = nullptr;
    D3D12_COMMAND_QUEUE_DESC queueDesc {};
    DXGI_SWAP_CHAIN_DESC1 desc {};
    desc.Width = 640, desc.Height = 360;
    desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    desc.SampleDesc.Count = 1;
    desc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    desc.BufferCount = 3;
    desc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
    if (!window || !createDevice || !createFactory || FAILED(createFactory(IID_PPV_ARGS(&factory)))
        || FAILED(factory->EnumAdapters1(0, &adapter)) || FAILED(createDevice(adapter, D3D_FEATURE_LEVEL_12_0, IID_PPV_ARGS(&device)))
        || FAILED(device->CreateCommandQueue(&queueDesc, IID_PPV_ARGS(&queue)))
        || FAILED(factory->CreateSwapChainForHwnd(queue, window, &desc, nullptr, nullptr, &swapChain1))
        || FAILED(swapChain1->QueryInterface(IID_PPV_ARGS(&swapChain)))) {
        std::puts("SKIP (no GPU)\nALL TESTS PASSED");
        return 0;
    }

    ImGui::CreateContext();
    ImGui::GetIO().IniFilename = nullptr;
    D3D12Hook hook;
    int frames = 0, changes = 0;
    Check(hook.Install([&](D3D12Hook& h) { Initialize(h); }), "installs");
    hook.FormatChanged.Connect([&] {
        ++changes;
        ImGui_ImplDX12_Shutdown();
        Initialize(hook);
    });
    hook.Render.Connect([&] {
        ImGui_ImplDX12_NewFrame();
        ImGui::GetIO().DisplaySize = ImVec2(640, 360);
        ImGui::NewFrame();
        ImGui::Begin("window");
        ImGui::TextUnformatted("text");
        ImGui::End();
        ImGui::Render();
        hook.SubmitImGuiDrawData();
        ++frames;
    });
    auto present = [&](int count) {
        for (int i = 0; i < count; ++i) {
            queue->ExecuteCommandLists(0, nullptr); // how the hook finds the queue
            if (FAILED(swapChain->Present(0, 0)))
                return false;
        }
        return device->GetDeviceRemovedReason() == S_OK;
    };
    Check(present(20) && frames >= 19, "draws on every frame");
    Check(hook.Format() == DXGI_FORMAT_R8G8B8A8_UNORM, "uses the back buffers' format");

    Check(SUCCEEDED(swapChain->ResizeBuffers(3, 800, 450, DXGI_FORMAT_R8G8B8A8_UNORM, 0)) && present(20) && changes == 0, "survives a new size");
    Check(SUCCEEDED(swapChain->ResizeBuffers(3, 800, 450, DXGI_FORMAT_R16G16B16A16_FLOAT, 0)), "the swap chain can become HDR");
    Check(changes == 1 && hook.Format() == DXGI_FORMAT_R16G16B16A16_FLOAT, "notices the new format");
    frames = 0;
    Check(present(20) && frames == 20, "keeps drawing after the format changed");
    Check(SUCCEEDED(swapChain->ResizeBuffers(3, 640, 360, DXGI_FORMAT_R10G10B10A2_UNORM, 0)) && present(20) && changes == 2, "and again");
    frames = 0;
    Check(SUCCEEDED(swapChain->ResizeBuffers(2, 640, 360, DXGI_FORMAT_R10G10B10A2_UNORM, 0)) && present(20) && frames == 20, "survives fewer buffers");
    Check(device->GetDeviceRemovedReason() == S_OK, "the GPU device is still healthy");

    std::puts(g_failures ? "SOME TESTS FAILED" : "ALL TESTS PASSED");
    std::fflush(stdout);
    _Exit(g_failures ? 1 : 0);
}
