// FsrUpscaler against a fake game that exports ffxFsr2*. The FSR 4 part needs AMD's DLL next to the exe and a GPU.

#define INITGUID
#include <windows.h>

#include <d3d12.h>
#include <dxgi1_6.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>

#include "core/Paths.h"
#include "render/FsrUpscaler.h"

using namespace overlay;

static int g_failures = 0, g_originalDispatches = 0;

static void Check(bool ok, const char* what)
{
    std::printf("%s %s\n", ok ? "PASS" : "FAIL", what);
    std::fflush(stdout);
    g_failures += !ok;
}

#define GAME_EXPORT extern "C" __declspec(dllexport) __attribute__((noinline))
GAME_EXPORT int ffxFsr2ContextCreate(void* context, const fsr2::ContextDescription*) { *static_cast<volatile int*>(context) = 1; return 0; }
GAME_EXPORT int ffxFsr2ContextDestroy(void* context) { *static_cast<volatile int*>(context) = 0; return 0; }
GAME_EXPORT int ffxFsr2ContextDispatch(void* context, const fsr2::DispatchDescription*) { *static_cast<volatile int*>(context) += 1; ++g_originalDispatches; return 0; }
GAME_EXPORT float ffxFsr2GetUpscaleRatioFromQualityMode(int mode) { volatile float ratios[] = { 0.0f, 1.5f, 1.7f, 2.0f, 3.0f }; return ratios[mode]; }

template <typename T>
static T* Export(const char* name) { return reinterpret_cast<T*>(GetProcAddress(GetModuleHandleW(nullptr), name)); }

static ID3D12Device* g_device;
static ID3D12CommandQueue* g_queue;
static ID3D12CommandAllocator* g_allocator;
static ID3D12GraphicsCommandList* g_list;
static ID3D12Fence* g_fence;
static UINT64 g_fenceValue;

static bool CreateDevice()
{
    HMODULE d3d12 = LoadLibraryA("d3d12.dll"), dxgi = LoadLibraryA("dxgi.dll");
    auto createDevice = d3d12 ? reinterpret_cast<PFN_D3D12_CREATE_DEVICE>(GetProcAddress(d3d12, "D3D12CreateDevice")) : nullptr;
    auto createFactory = dxgi ? reinterpret_cast<HRESULT(WINAPI*)(REFIID, void**)>(GetProcAddress(dxgi, "CreateDXGIFactory1")) : nullptr;
    IDXGIFactory1* factory = nullptr;
    IDXGIAdapter1* adapter = nullptr;
    if (!createDevice || !createFactory || FAILED(createFactory(IID_PPV_ARGS(&factory))) || FAILED(factory->EnumAdapters1(0, &adapter))
        || FAILED(createDevice(adapter, D3D_FEATURE_LEVEL_12_0, IID_PPV_ARGS(&g_device))))
        return false;
    D3D12_COMMAND_QUEUE_DESC queue {};
    g_device->CreateCommandQueue(&queue, IID_PPV_ARGS(&g_queue));
    g_device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&g_allocator));
    g_device->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, g_allocator, nullptr, IID_PPV_ARGS(&g_list));
    return SUCCEEDED(g_device->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&g_fence)));
}

static void Flush()
{
    g_list->Close();
    ID3D12CommandList* lists[] = { g_list };
    g_queue->ExecuteCommandLists(1, lists);
    g_queue->Signal(g_fence, ++g_fenceValue);
    while (g_fence->GetCompletedValue() < g_fenceValue)
        Sleep(0);
    g_allocator->Reset();
    g_list->Reset(g_allocator, nullptr);
}

static ID3D12Resource* Texture(UINT w, UINT h, DXGI_FORMAT format, D3D12_RESOURCE_STATES state, D3D12_RESOURCE_FLAGS flags = D3D12_RESOURCE_FLAG_NONE)
{
    D3D12_HEAP_PROPERTIES heap { D3D12_HEAP_TYPE_DEFAULT };
    D3D12_RESOURCE_DESC desc { D3D12_RESOURCE_DIMENSION_TEXTURE2D, 0, w, h, 1, 1, format, { 1, 0 }, D3D12_TEXTURE_LAYOUT_UNKNOWN, flags };
    ID3D12Resource* texture = nullptr;
    g_device->CreateCommittedResource(&heap, D3D12_HEAP_FLAG_NONE, &desc, state, nullptr, IID_PPV_ARGS(&texture));
    return texture;
}

static ID3D12Resource* Buffer(UINT64 size, D3D12_HEAP_TYPE type)
{
    D3D12_HEAP_PROPERTIES heap { type };
    D3D12_RESOURCE_DESC desc { D3D12_RESOURCE_DIMENSION_BUFFER, 0, size, 1, 1, 1, DXGI_FORMAT_UNKNOWN, { 1, 0 }, D3D12_TEXTURE_LAYOUT_ROW_MAJOR, D3D12_RESOURCE_FLAG_NONE };
    ID3D12Resource* buffer = nullptr;
    g_device->CreateCommittedResource(&heap, D3D12_HEAP_FLAG_NONE, &desc,
                                      type == D3D12_HEAP_TYPE_UPLOAD ? D3D12_RESOURCE_STATE_GENERIC_READ : D3D12_RESOURCE_STATE_COPY_DEST,
                                      nullptr, IID_PPV_ARGS(&buffer));
    return buffer;
}

static void Transition(ID3D12Resource* r, D3D12_RESOURCE_STATES before, D3D12_RESOURCE_STATES after)
{
    D3D12_RESOURCE_BARRIER barrier {};
    barrier.Transition = { r, 0, before, after };
    g_list->ResourceBarrier(1, &barrier);
}

static uint16_t ToHalf(float f)
{
    int e;
    const float m = std::frexp(f, &e);
    return f <= 0 ? 0 : static_cast<uint16_t>(((e + 14) << 10) | (static_cast<int>((m * 2 - 1) * 1024) & 1023));
}

static float FromHalf(uint16_t h) { return ((h >> 10) & 31) == 31 ? NAN : std::ldexp(1 + (h & 1023) / 1024.0f, ((h >> 10) & 31) - 15); }
static float Scene(float u, float v) { return 0.1f + 0.5f * u + 0.2f * (0.5f + 0.5f * std::sin(u * 40) * std::cos(v * 30)); }

struct Inputs {
    ID3D12Resource *Color, *Depth, *Motion, *Output;
    fsr2::DispatchDescription Desc {};
};

static Inputs MakeInputs(UINT rw, UINT rh, UINT w, UINT h)
{
    Inputs in;
    in.Color = Texture(rw, rh, DXGI_FORMAT_R16G16B16A16_FLOAT, D3D12_RESOURCE_STATE_COPY_DEST);
    in.Depth = Texture(rw, rh, DXGI_FORMAT_R32_FLOAT, D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE);
    in.Motion = Texture(rw, rh, DXGI_FORMAT_R16G16_FLOAT, D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE);
    in.Output = Texture(w, h, DXGI_FORMAT_R16G16B16A16_FLOAT, D3D12_RESOURCE_STATE_UNORDERED_ACCESS, D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS);
    const UINT pitch = (rw * 8 + 255) & ~255u;
    ID3D12Resource* upload = Buffer(UINT64(pitch) * rh, D3D12_HEAP_TYPE_UPLOAD);
    uint8_t* p;
    upload->Map(0, nullptr, reinterpret_cast<void**>(&p));
    for (UINT y = 0; y < rh; ++y)
        for (UINT x = 0; x < rw; ++x)
            for (int c = 0; c < 4; ++c)
                reinterpret_cast<uint16_t*>(p + size_t(y) * pitch + x * 8)[c] = ToHalf(c == 3 ? 1.0f : Scene((x + .5f) / rw, (y + .5f) / rh));
    upload->Unmap(0, nullptr);
    D3D12_TEXTURE_COPY_LOCATION to { in.Color, D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX }, from { upload, D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT };
    from.PlacedFootprint.Footprint = { DXGI_FORMAT_R16G16B16A16_FLOAT, rw, rh, 1, pitch };
    g_list->CopyTextureRegion(&to, 0, 0, 0, &from, nullptr);
    Transition(in.Color, D3D12_RESOURCE_STATE_COPY_DEST, D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE);
    Flush();
    upload->Release();
    fsr2::DispatchDescription& d = in.Desc;
    d.CommandList = g_list;
    d.Color.Handle = in.Color, d.Depth.Handle = in.Depth, d.MotionVectors.Handle = in.Motion, d.Output.Handle = in.Output;
    d.Color.State = d.Depth.State = d.MotionVectors.State = 2;
    d.Output.State = 1;
    d.MotionVectorScaleX = float(rw), d.MotionVectorScaleY = float(rh);
    d.RenderSize = { rw, rh };
    d.FrameTimeDelta = 7.1f, d.PreExposure = 1.0f, d.CameraNear = 10.0f, d.CameraFar = 3.4e38f, d.CameraFovVertical = 1.0f, d.ViewSpaceToMeters = 0.01f;
    return in;
}

static double MeanError(const Inputs& in, UINT w, UINT h)
{
    const UINT pitch = (w * 8 + 255) & ~255u;
    ID3D12Resource* readback = Buffer(UINT64(pitch) * h, D3D12_HEAP_TYPE_READBACK);
    Transition(in.Output, D3D12_RESOURCE_STATE_UNORDERED_ACCESS, D3D12_RESOURCE_STATE_COPY_SOURCE);
    D3D12_TEXTURE_COPY_LOCATION to { readback, D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT }, from { in.Output, D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX };
    to.PlacedFootprint.Footprint = { DXGI_FORMAT_R16G16B16A16_FLOAT, w, h, 1, pitch };
    g_list->CopyTextureRegion(&to, 0, 0, 0, &from, nullptr);
    Transition(in.Output, D3D12_RESOURCE_STATE_COPY_SOURCE, D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
    Flush();
    uint8_t* p;
    readback->Map(0, nullptr, reinterpret_cast<void**>(&p));
    double error = 0;
    int n = 0;
    for (UINT y = 8; y < h - 8; y += 9)
        for (UINT x = 8; x < w - 8; x += 9, ++n)
            error += std::fabs(FromHalf(*reinterpret_cast<uint16_t*>(p + size_t(y) * pitch + x * 8)) - Scene((x + .5f) / w, (y + .5f) / h));
    readback->Unmap(0, nullptr);
    readback->Release();
    return error / n;
}

int main(int argc, char** argv)
{
    if (argc > 1 && !std::freopen(argv[1], "w", stdout)) // Proton swallows stdout
        return 2;
    Paths::Initialize(GetModuleHandleW(nullptr));
    auto create = Export<int(void*, const fsr2::ContextDescription*)>("ffxFsr2ContextCreate");
    auto destroy = Export<int(void*)>("ffxFsr2ContextDestroy");
    auto dispatch = Export<int(void*, const fsr2::DispatchDescription*)>("ffxFsr2ContextDispatch");
    auto ratio = Export<float(int)>("ffxFsr2GetUpscaleRatioFromQualityMode");

    Check(FsrUpscaler::MajorVersion("4.1.2") == 4 && FsrUpscaler::MajorVersion("FSR 4.2.0 *") == 4
              && FsrUpscaler::MajorVersion("3.1.6") == 3 && FsrUpscaler::MajorVersion("") == 0,
          "reads version names, including the driver's");
    FsrUpscaler upscaler;
    Check(upscaler.GameSupported(), "finds the game's FSR 2 exports");
    Check(ratio(1) == 1.5f, "quality ratios are the game's while FSR 4 is off");
    upscaler.SetRatio(1.0f);
    upscaler.SetEnabled(true);
    Check(ratio(1) == 1.0f && ratio(4) == 3.0f, "mode 1 becomes native AA, the lower limit stays");

    int game = 0;
    fsr2::ContextDescription description {};
    description.Flags = 1 | 8 | 16 | 32; // HDR, inverted and infinite depth, auto exposure
    description.MaxRenderSize = { 1280, 720 };
    description.DisplaySize = { 1280, 720 };
    fsr2::DispatchDescription empty {};
    Check(dispatch(&game, &empty) == 0 && g_originalDispatches == 1, "an unknown context falls back to FSR 2");
    create(&game, &description);

    const bool haveDll = GetFileAttributesW(Paths::FsrDll().c_str()) != INVALID_FILE_ATTRIBUTES;
    if (!haveDll) {
        dispatch(&game, &empty);
        Check(g_originalDispatches == 2, "a missing DLL falls back to FSR 2");
        std::puts("SKIP FSR 4 rendering (no amd_fidelityfx_upscaler_dx12.dll)");
    } else {
        int bad = 0;
        create(&bad, &description);
        static void* fakeObject[] = { reinterpret_cast<void*>(&ffxFsr2ContextCreate) };
        fsr2::DispatchDescription notNative {};
        notNative.CommandList = notNative.Color.Handle = notNative.Depth.Handle = notNative.MotionVectors.Handle = notNative.Output.Handle = fakeObject;
        dispatch(&bad, &notNative);
        Check(g_originalDispatches == 2, "non-D3D12 pointers fall back to FSR 2");
    }
    if (haveDll && CreateDevice()) {
        Inputs native = MakeInputs(1280, 720, 1280, 720);
        for (int i = 0; i < 40; ++i)
            dispatch(&game, &native.Desc), Flush();
        std::printf("status: %s\n", upscaler.Status().c_str());
        Check(g_originalDispatches == 2, "FSR 4 replaces the game's dispatch");
        Check(upscaler.Status().rfind("Running FSR ", 0) == 0, "reports the running version");
        std::printf("major version %d\n", upscaler.RunningMajorVersion());
        Check(upscaler.RunningMajorVersion() >= 2, "knows the major version");
        const double nativeError = MeanError(native, 1280, 720);
        std::printf("native AA mean error %.4f\n", nativeError);
        Check(nativeError < 0.01, "native AA output matches the scene");

        Inputs almost = MakeInputs(1279, 720, 1280, 720); // how native AA really renders
        for (int i = 0; i < 40; ++i)
            dispatch(&game, &almost.Desc), Flush();
        Check(MeanError(almost, 1280, 720) < 0.01 && g_originalDispatches == 2, "one pixel below native works");
        Sleep(700);
        Check(upscaler.Status().rfind("Not running", 0) == 0, "reports when the game stops using FSR 2");

        Inputs low = MakeInputs(852, 480, 1280, 720);
        for (int i = 0; i < 40; ++i)
            dispatch(&game, &low.Desc), Flush();
        const double lowError = MeanError(low, 1280, 720);
        std::printf("1.5x mean error %.4f\n", lowError);
        Check(lowError < 0.02 && g_originalDispatches == 2, "a lower render resolution works on the same context");

        int small = 0;
        fsr2::ContextDescription smaller = description;
        smaller.MaxRenderSize = { 640, 360 };
        create(&small, &smaller);
        for (int i = 0; i < 40; ++i)
            dispatch(&small, &native.Desc), Flush();
        Check(MeanError(native, 1280, 720) < 0.01 && g_originalDispatches == 2, "a render size above the game's limit works");

        upscaler.SetSharpness(0.5f);
        for (int i = 0; i < 5; ++i)
            dispatch(&game, &native.Desc), Flush();
        Check(g_originalDispatches == 2 && MeanError(native, 1280, 720) < 0.05, "sharpening works");

        destroy(&small);
        create(&game, &description); // re-created at the same address: the old FSR context is retired, then freed
        for (int i = 0; i < 40; ++i)
            dispatch(&game, &native.Desc), Flush();
        Check(MeanError(native, 1280, 720) < 0.05 && g_originalDispatches == 2, "re-created contexts work and old ones are freed");
        // The game's case: R11G11B10 color near native size, 2560x1440 output.
        int big = 0;
        fsr2::ContextDescription bigDescription = description;
        bigDescription.MaxRenderSize = bigDescription.DisplaySize = { 2560, 1440 };
        create(&big, &bigDescription);
        Inputs game = MakeInputs(2548, 1433, 2560, 1440);
        game.Color = Texture(2548, 1433, DXGI_FORMAT_R11G11B10_FLOAT, D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE);
        game.Desc.Color.Handle = game.Color;
        game.Output = Texture(2560, 1440, DXGI_FORMAT_R11G11B10_FLOAT, D3D12_RESOURCE_STATE_UNORDERED_ACCESS, D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS);
        game.Desc.Output.Handle = game.Output;
        auto msPerFrame = [&](bool clamp) {
            upscaler.SetClampInput(clamp);
            for (int i = 0; i < 5; ++i)
                dispatch(&big, &game.Desc), Flush();
            const ULONGLONG start = GetTickCount64();
            for (int i = 0; i < 30; ++i)
                dispatch(&big, &game.Desc), Flush();
            return double(GetTickCount64() - start) / 30;
        };
        const double without = msPerFrame(false), with = msPerFrame(true);
        std::printf("2548x1433 R11G11B10 -> 2560x1440: %.1f ms a frame without the clamp, %.1f ms with it\n", without, with);
        Check(g_originalDispatches == 2 && with < without + 3, "the input clamp costs little");
        destroy(&big);

        Check(g_device->GetDeviceRemovedReason() == S_OK, "the GPU device is still healthy");
        upscaler.SetEnabled(false);
        dispatch(&game, &native.Desc);
        Check(g_originalDispatches == 3, "turning it off goes back to FSR 2");
    }
    std::puts(g_failures ? "SOME TESTS FAILED" : "ALL TESTS PASSED");
    std::fflush(stdout);
    return g_failures ? 1 : 0;
}
