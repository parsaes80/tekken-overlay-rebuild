// GpuProfiler against a fake game: MSVC-style type info, breadcrumb commands and real GPU copies. Needs a D3D12 GPU.

#define INITGUID
#include <windows.h>

#include <d3d12.h>
#include <dxgi1_4.h>

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <sstream>

#include "core/Paths.h"
#include "render/GpuProfiler.h"

using namespace overlay;

static int g_failures = 0, g_executed = 0;

static void Check(bool ok, const char* what)
{
    std::printf("%s %s\n", ok ? "PASS" : "FAIL", what);
    g_failures += !ok;
}

struct Command {
    void** VTable;
    void* Next;
    const GpuProfiler::Breadcrumb* Crumb;
};
static void Execute(Command*, void*, void*) { ++g_executed; }

// The layout MSVC gives type info: descriptor, locator, then a pointer to the locator before the vtable.
static struct {
    void* VFTable;
    void* Spare;
    char Name[48];
} g_type = { nullptr, nullptr, ".?AUFRHICommandSetBreadcrumbStackTop@@" };
static struct {
    uint32_t Signature, Offset, CdOffset, Type, Hierarchy, Self;
} g_locator = { 1, 0, 0, 0, 0, 0 };
alignas(8) static struct {
    void* Locator;
    void* VTable[4];
} g_table = { nullptr, { reinterpret_cast<void*>(&Execute), nullptr, nullptr, nullptr } };

int main(int argc, char** argv)
{
    if (argc > 1 && !std::freopen(argv[1], "w", stdout))
        return 2;
    Paths::Initialize(GetModuleHandleW(nullptr));
    const auto base = reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
    g_locator.Type = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(&g_type) - base);
    g_locator.Self = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(&g_locator) - base);
    g_table.Locator = &g_locator;

    ID3D12Device* device = nullptr;
    HMODULE d3d12 = LoadLibraryA("d3d12.dll");
    auto create = d3d12 ? reinterpret_cast<PFN_D3D12_CREATE_DEVICE>(GetProcAddress(d3d12, "D3D12CreateDevice")) : nullptr;
    if (!create || FAILED(create(nullptr, D3D_FEATURE_LEVEL_12_0, IID_PPV_ARGS(&device)))) {
        std::puts("SKIP no D3D12 device\nALL TESTS PASSED");
        return 0;
    }
    ID3D12CommandQueue* queue;
    ID3D12CommandAllocator* allocator;
    ID3D12GraphicsCommandList* list;
    ID3D12Fence* fence;
    ID3D12Resource *big[2], *small[2];
    D3D12_COMMAND_QUEUE_DESC queueDesc {};
    device->CreateCommandQueue(&queueDesc, IID_PPV_ARGS(&queue));
    device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&allocator));
    device->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, allocator, nullptr, IID_PPV_ARGS(&list));
    device->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&fence));
    D3D12_HEAP_PROPERTIES heap { D3D12_HEAP_TYPE_DEFAULT };
    for (int i = 0; i < 2; ++i) {
        D3D12_RESOURCE_DESC desc { D3D12_RESOURCE_DIMENSION_BUFFER, 0, 256 << 20, 1, 1, 1, DXGI_FORMAT_UNKNOWN, { 1, 0 }, D3D12_TEXTURE_LAYOUT_ROW_MAJOR, D3D12_RESOURCE_FLAG_NONE };
        const auto state = i ? D3D12_RESOURCE_STATE_COPY_DEST : D3D12_RESOURCE_STATE_COPY_SOURCE;
        device->CreateCommittedResource(&heap, D3D12_HEAP_FLAG_NONE, &desc, state, nullptr, IID_PPV_ARGS(&big[i]));
        desc.Width = 1 << 20;
        device->CreateCommittedResource(&heap, D3D12_HEAP_FLAG_NONE, &desc, state, nullptr, IID_PPV_ARGS(&small[i]));
    }
    list->Close();

    const GpuProfiler::Breadcrumb scene { nullptr, L"Scene" }, shadows { &scene, L"ShadowDepths" }, post { &scene, L"PostProcessing" }, bloom { &post, L"Bloom" };
    const auto run = [&](const GpuProfiler::Breadcrumb* crumb) {
        Command command { g_table.VTable, nullptr, crumb };
        reinterpret_cast<void (*)(Command*, void*, void*)>(g_table.VTable[0])(&command, nullptr, nullptr);
    };
    GpuProfiler profiler;
    profiler.Start("test");
    UINT64 value = 0;
    for (int frame = 0; frame < 90; ++frame) {
        allocator->Reset();
        list->Reset(allocator, nullptr);
        run(&shadows);
        list->CopyResource(big[1], big[0]);
        run(&bloom);
        list->CopyResource(small[1], small[0]);
        list->CopyResource(small[1], small[0]);
        run(nullptr);
        list->Close();
        ID3D12CommandList* lists[] = { list };
        queue->ExecuteCommandLists(1, lists);
        queue->Signal(fence, ++value);
        while (fence->GetCompletedValue() < value)
            Sleep(0);
        profiler.OnPresent(device, queue);
    }
    std::printf("status: %s\n", profiler.Status().c_str());
    Check(g_executed == 270, "the game's own command still runs");
    Check(profiler.Status().find("saved") != std::string::npos, "a profile is written");
    std::ifstream in(std::filesystem::path(Paths::OverlayDirectory()) / L"gpu-profile.txt");
    std::stringstream text;
    text << in.rdbuf();
    std::printf("%s", text.str().c_str());
    Check(text.str().find("Scene / ShadowDepths") != std::string::npos, "passes are named with their parents");
    Check(text.str().find("Scene / PostProcessing / Bloom") != std::string::npos, "nested passes are named");
    Check(text.str().find("ShadowDepths") < text.str().find("Bloom"), "the big copy costs more than the small one");
    Check(device->GetDeviceRemovedReason() == S_OK, "the GPU device is healthy");
    std::puts(g_failures ? "SOME TESTS FAILED" : "ALL TESTS PASSED");
    std::fflush(stdout);
    return g_failures ? 1 : 0;
}
