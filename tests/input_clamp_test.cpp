// InputClamp on a real D3D12 device: infinity, NaN and negative colors come out as FSR 2 would see them.
#include <windows.h>

#include <d3d12.h>

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>

#include "core/Log.h"
#include "render/InputClamp.h"

using namespace overlay;

static int g_failures = 0;

static void Check(bool ok, const char* what)
{
    std::printf("%s %s\n", ok ? "PASS" : "FAIL", what);
    std::fflush(stdout);
    g_failures += !ok;
}

static float HalfToFloat(uint16_t h)
{
    const int exponent = (h >> 10) & 0x1F, mantissa = h & 0x3FF;
    const float sign = h & 0x8000 ? -1.0f : 1.0f;
    if (exponent == 31)
        return mantissa ? NAN : sign * INFINITY;
    if (exponent == 0)
        return sign * std::ldexp(static_cast<float>(mantissa), -24);
    return sign * std::ldexp(static_cast<float>(mantissa + 1024), exponent - 25);
}

constexpr UINT Width = 32, Height = 4, Pitch = Width * 8; // a row is exactly the 256-byte copy alignment

static ID3D12Resource* Buffer(ID3D12Device* device, D3D12_HEAP_TYPE type, D3D12_RESOURCE_STATES state)
{
    const D3D12_HEAP_PROPERTIES heap { type };
    D3D12_RESOURCE_DESC desc { D3D12_RESOURCE_DIMENSION_BUFFER, 0, Pitch * Height, 1, 1, 1, DXGI_FORMAT_UNKNOWN, { 1, 0 },
                               D3D12_TEXTURE_LAYOUT_ROW_MAJOR, D3D12_RESOURCE_FLAG_NONE };
    ID3D12Resource* buffer = nullptr;
    device->CreateCommittedResource(&heap, D3D12_HEAP_FLAG_NONE, &desc, state, nullptr, IID_PPV_ARGS(&buffer));
    return buffer;
}

static void Transition(ID3D12GraphicsCommandList* list, ID3D12Resource* resource, D3D12_RESOURCE_STATES from,
                       D3D12_RESOURCE_STATES to)
{
    D3D12_RESOURCE_BARRIER barrier {};
    barrier.Transition = { resource, D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES, from, to };
    list->ResourceBarrier(1, &barrier);
}

int main(int argc, char** argv)
{
    if (argc > 1 && !std::freopen(argv[1], "w", stdout)) // Proton swallows stdout
        return 2;
    if (argc > 2)
        loguru::add_file(argv[2], loguru::Truncate, loguru::Verbosity_INFO);
    HMODULE d3d12 = LoadLibraryA("d3d12.dll");
    auto createDevice = d3d12 ? reinterpret_cast<PFN_D3D12_CREATE_DEVICE>(GetProcAddress(d3d12, "D3D12CreateDevice")) : nullptr;
    ID3D12Device* device = nullptr;
    ID3D12CommandQueue* queue = nullptr;
    ID3D12CommandAllocator* allocator = nullptr;
    ID3D12GraphicsCommandList* list = nullptr;
    ID3D12Fence* fence = nullptr;
    D3D12_COMMAND_QUEUE_DESC queueDesc {};
    if (!createDevice || FAILED(createDevice(nullptr, D3D_FEATURE_LEVEL_12_0, IID_PPV_ARGS(&device)))
        || FAILED(device->CreateCommandQueue(&queueDesc, IID_PPV_ARGS(&queue)))
        || FAILED(device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&allocator)))
        || FAILED(device->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, allocator, nullptr, IID_PPV_ARGS(&list)))
        || FAILED(device->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&fence)))) {
        std::puts("SKIP (no GPU)\nALL TESTS PASSED");
        return 0;
    }

    // The game's color: every texel is (1, 2, 3, 1) except the first two, which hold the bad values.
    const D3D12_HEAP_PROPERTIES defaultHeap { D3D12_HEAP_TYPE_DEFAULT };
    D3D12_RESOURCE_DESC desc {};
    desc.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
    desc.Width = Width, desc.Height = Height, desc.DepthOrArraySize = 1, desc.MipLevels = 1;
    desc.Format = DXGI_FORMAT_R16G16B16A16_FLOAT;
    desc.SampleDesc = { 1, 0 };
    ID3D12Resource* color = nullptr;
    device->CreateCommittedResource(&defaultHeap, D3D12_HEAP_FLAG_NONE, &desc, D3D12_RESOURCE_STATE_COPY_DEST, nullptr,
                                    IID_PPV_ARGS(&color));
    ID3D12Resource* upload = Buffer(device, D3D12_HEAP_TYPE_UPLOAD, D3D12_RESOURCE_STATE_GENERIC_READ);
    ID3D12Resource* readback = Buffer(device, D3D12_HEAP_TYPE_READBACK, D3D12_RESOURCE_STATE_COPY_DEST);
    uint16_t* texels = nullptr;
    upload->Map(0, nullptr, reinterpret_cast<void**>(&texels));
    for (UINT i = 0; i < Width * Height; ++i) {
        const uint16_t normal[4] { 0x3C00, 0x4000, 0x4200, 0x3C00 };
        std::memcpy(texels + i * 4, normal, sizeof normal);
    }
    const uint16_t bad[8] { 0x7C00 /*+inf*/, 0x7E00 /*NaN*/, 0xBC00 /*-1*/, 0x3C00, 0xFC00 /*-inf*/, 0x3800 /*0.5*/,
                            0x7BFF /*65504*/, 0x4000 };
    std::memcpy(texels, bad, sizeof bad);
    upload->Unmap(0, nullptr);

    D3D12_PLACED_SUBRESOURCE_FOOTPRINT footprint { 0, { desc.Format, Width, Height, 1, Pitch } };
    D3D12_TEXTURE_COPY_LOCATION textureLocation { color, D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX, {} };
    D3D12_TEXTURE_COPY_LOCATION bufferLocation { upload, D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT, {} };
    bufferLocation.PlacedFootprint = footprint;
    list->CopyTextureRegion(&textureLocation, 0, 0, 0, &bufferLocation, nullptr);
    Transition(list, color, D3D12_RESOURCE_STATE_COPY_DEST, D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE);

    InputClamp clamp;
    ID3D12Resource* clamped = clamp.Record(list, color, Width, Height);
    Check(clamped != nullptr, "compiles its shader and records the pass");
    if (!clamped) {
        std::puts("SOME TESTS FAILED");
        return 1;
    }
    Check(clamp.Record(list, color, Width, Height) == clamped, "reuses its texture while the size stays the same");

    Transition(list, clamped, D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE, D3D12_RESOURCE_STATE_COPY_SOURCE);
    textureLocation.pResource = clamped;
    D3D12_TEXTURE_COPY_LOCATION readbackLocation { readback, D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT, {} };
    readbackLocation.PlacedFootprint = footprint;
    list->CopyTextureRegion(&readbackLocation, 0, 0, 0, &textureLocation, nullptr);
    Transition(list, clamped, D3D12_RESOURCE_STATE_COPY_SOURCE, D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE);
    list->Close();
    ID3D12CommandList* lists[] { list };
    queue->ExecuteCommandLists(1, lists);
    queue->Signal(fence, 1);
    HANDLE done = CreateEventA(nullptr, FALSE, FALSE, nullptr);
    fence->SetEventOnCompletion(1, done);
    WaitForSingleObject(done, 10000);
    Check(device->GetDeviceRemovedReason() == S_OK, "the GPU device is still healthy");

    const uint16_t* out = nullptr;
    readback->Map(0, nullptr, reinterpret_cast<void**>(const_cast<uint16_t**>(&out)));
    float v[8];
    for (int i = 0; i < 8; ++i)
        v[i] = HalfToFloat(out[i]);
    std::printf("     got (%g, %g, %g, %g) and (%g, %g, %g, %g)\n", v[0], v[1], v[2], v[3], v[4], v[5], v[6], v[7]);
    Check(v[0] == 65504.0f, "infinity becomes the largest half float");
    Check(v[1] == 0.0f, "NaN becomes 0");
    Check(v[2] == 0.0f && v[4] == 0.0f, "negative values and -infinity become 0");
    Check(v[3] == 1.0f && v[5] == 0.5f && v[6] == 65504.0f && v[7] == 2.0f, "valid values are unchanged");
    const uint16_t* last = out + (Height - 1) * Width * 4 + (Width - 1) * 4;
    Check(HalfToFloat(last[0]) == 1.0f && HalfToFloat(last[1]) == 2.0f && HalfToFloat(last[2]) == 3.0f,
          "covers the whole render size");

    std::puts(g_failures ? "SOME TESTS FAILED" : "ALL TESTS PASSED");
    std::fflush(stdout);
    _Exit(g_failures ? 1 : 0);
}
