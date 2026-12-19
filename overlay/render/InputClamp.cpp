#include "render/InputClamp.h"

#include <d3d12.h>
#include <d3dcompiler.h>

#include <cstring>

#include "core/Log.h"

namespace overlay {

namespace {

constexpr uint64_t FramesBeforeRelease = 16;
constexpr uint32_t Slots = 16; // descriptor pairs, so a frame in flight never sees its pair rewritten

constexpr const char* Shader = R"(
Texture2D<float4> Input : register(t0);
RWTexture2D<float4> Output : register(u0);
cbuffer Constants : register(b0) { uint2 Size; };

[numthreads(8, 8, 1)]
void main(uint3 id : SV_DispatchThreadID)
{
    if (id.x >= Size.x || id.y >= Size.y)
        return;
    // D3D's max and min return the operand that isn't NaN, so NaN becomes 0 here.
    Output[id.xy] = min(max(Input[id.xy], 0.0), 65504.0);
}
)";

// Views can't use typeless formats; these are the ones a color target may have.
DXGI_FORMAT ViewFormat(DXGI_FORMAT format)
{
    switch (format) {
    case DXGI_FORMAT_R16G16B16A16_TYPELESS:
        return DXGI_FORMAT_R16G16B16A16_FLOAT;
    case DXGI_FORMAT_R32G32B32A32_TYPELESS:
        return DXGI_FORMAT_R32G32B32A32_FLOAT;
    case DXGI_FORMAT_R10G10B10A2_TYPELESS:
        return DXGI_FORMAT_R10G10B10A2_UNORM;
    case DXGI_FORMAT_R8G8B8A8_TYPELESS:
        return DXGI_FORMAT_R8G8B8A8_UNORM;
    default:
        return format;
    }
}

template <typename T>
void Release(T*& object)
{
    if (object)
        object->Release();
    object = nullptr;
}

} // namespace

InputClamp::~InputClamp()
{
    for (Replaced& r : m_replaced)
        Release(r.Texture);
    Release(m_output);
    Release(m_heap);
    Release(m_pipeline);
    Release(m_rootSignature);
}

bool InputClamp::Initialize(ID3D12Device* device)
{
    HMODULE compiler = LoadLibraryW(L"d3dcompiler_47.dll");
    auto compile = compiler ? reinterpret_cast<pD3DCompile>(GetProcAddress(compiler, "D3DCompile")) : nullptr;
    auto serialize = reinterpret_cast<PFN_D3D12_SERIALIZE_ROOT_SIGNATURE>(
        GetProcAddress(GetModuleHandleW(L"d3d12.dll"), "D3D12SerializeRootSignature"));
    if (!compile || !serialize) {
        LOG_F(ERROR, "FSR: input clamp: D3DCompile or D3D12SerializeRootSignature is missing");
        return false;
    }

    ID3DBlob* code = nullptr;
    ID3DBlob* errors = nullptr;
    HRESULT hr = compile(Shader, std::strlen(Shader), "InputClamp", nullptr, nullptr, "main", "cs_5_0",
                         D3DCOMPILE_OPTIMIZATION_LEVEL3 | D3DCOMPILE_IEEE_STRICTNESS, 0, &code, &errors);
    if (FAILED(hr)) {
        LOG_F(ERROR, "FSR: input clamp shader: %s", errors ? static_cast<const char*>(errors->GetBufferPointer()) : "error");
        Release(errors);
        return false;
    }
    Release(errors);

    D3D12_DESCRIPTOR_RANGE ranges[2] {
        { D3D12_DESCRIPTOR_RANGE_TYPE_SRV, 1, 0, 0, 0 },
        { D3D12_DESCRIPTOR_RANGE_TYPE_UAV, 1, 0, 0, 1 },
    };
    D3D12_ROOT_PARAMETER parameters[2] {};
    parameters[0].ParameterType = D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS;
    parameters[0].Constants = { 0, 0, 2 };
    parameters[1].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
    parameters[1].DescriptorTable = { 2, ranges };
    const D3D12_ROOT_SIGNATURE_DESC rootDesc { 2, parameters, 0, nullptr, D3D12_ROOT_SIGNATURE_FLAG_NONE };
    ID3DBlob* rootBlob = nullptr;
    hr = serialize(&rootDesc, D3D_ROOT_SIGNATURE_VERSION_1, &rootBlob, &errors);
    Release(errors);
    if (SUCCEEDED(hr))
        hr = device->CreateRootSignature(0, rootBlob->GetBufferPointer(), rootBlob->GetBufferSize(),
                                         IID_PPV_ARGS(&m_rootSignature));
    Release(rootBlob);

    if (SUCCEEDED(hr)) {
        D3D12_COMPUTE_PIPELINE_STATE_DESC pipeline {};
        pipeline.pRootSignature = m_rootSignature;
        pipeline.CS = { code->GetBufferPointer(), code->GetBufferSize() };
        hr = device->CreateComputePipelineState(&pipeline, IID_PPV_ARGS(&m_pipeline));
    }
    Release(code);

    if (SUCCEEDED(hr)) {
        const D3D12_DESCRIPTOR_HEAP_DESC heap { D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV, Slots * 2,
                                                D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE, 0 };
        hr = device->CreateDescriptorHeap(&heap, IID_PPV_ARGS(&m_heap));
    }
    if (FAILED(hr)) {
        LOG_F(ERROR, "FSR: input clamp: creating the pipeline failed (0x%08lX)", static_cast<unsigned long>(hr));
        return false;
    }
    m_descriptorSize = device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
    LOG_F(INFO, "FSR: input clamp ready");
    return true;
}

ID3D12Resource* InputClamp::Record(ID3D12GraphicsCommandList* list, ID3D12Resource* color, uint32_t width, uint32_t height)
{
    if (m_failed || !list || !color)
        return nullptr;
    ID3D12Device* device = nullptr;
    if (FAILED(list->GetDevice(IID_PPV_ARGS(&device))))
        return nullptr;
    if (!m_pipeline && !Initialize(device)) {
        m_failed = true;
        device->Release();
        return nullptr;
    }

    const D3D12_RESOURCE_DESC source = color->GetDesc();
    const DXGI_FORMAT format = ViewFormat(source.Format);
    if (m_output) {
        const D3D12_RESOURCE_DESC current = m_output->GetDesc();
        if (current.Width != source.Width || current.Height != source.Height || current.Format != format) {
            m_replaced.push_back({ m_output, m_frame });
            m_output = nullptr;
        }
    }
    if (!m_output) {
        D3D12_RESOURCE_DESC desc {};
        desc.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
        desc.Width = source.Width;
        desc.Height = source.Height;
        desc.DepthOrArraySize = 1;
        desc.MipLevels = 1;
        desc.Format = format;
        desc.SampleDesc = { 1, 0 };
        desc.Flags = D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS;
        const D3D12_HEAP_PROPERTIES heap { D3D12_HEAP_TYPE_DEFAULT };
        const HRESULT hr = device->CreateCommittedResource(&heap, D3D12_HEAP_FLAG_NONE, &desc,
                                                           D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE, nullptr,
                                                           IID_PPV_ARGS(&m_output));
        if (FAILED(hr)) {
            LOG_F(ERROR, "FSR: input clamp: creating a %llux%u texture of format %d failed (0x%08lX)",
                  static_cast<unsigned long long>(source.Width), source.Height, format, static_cast<unsigned long>(hr));
            m_failed = true;
            device->Release();
            return nullptr;
        }
        LOG_F(INFO, "FSR: input clamp texture %llux%u, format %d", static_cast<unsigned long long>(source.Width),
              source.Height, format);
    }

    const uint32_t slot = m_slot++ % Slots;
    D3D12_CPU_DESCRIPTOR_HANDLE cpu = m_heap->GetCPUDescriptorHandleForHeapStart();
    cpu.ptr += static_cast<SIZE_T>(slot) * 2 * m_descriptorSize;
    D3D12_SHADER_RESOURCE_VIEW_DESC srv {};
    srv.Format = format;
    srv.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
    srv.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
    srv.Texture2D.MipLevels = 1;
    device->CreateShaderResourceView(color, &srv, cpu);
    cpu.ptr += m_descriptorSize;
    D3D12_UNORDERED_ACCESS_VIEW_DESC uav {};
    uav.Format = format;
    uav.ViewDimension = D3D12_UAV_DIMENSION_TEXTURE2D;
    device->CreateUnorderedAccessView(m_output, nullptr, &uav, cpu);
    device->Release();

    D3D12_RESOURCE_BARRIER barrier {};
    barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
    barrier.Transition = { m_output, D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES,
                           D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE, D3D12_RESOURCE_STATE_UNORDERED_ACCESS };
    list->ResourceBarrier(1, &barrier);

    D3D12_GPU_DESCRIPTOR_HANDLE gpu = m_heap->GetGPUDescriptorHandleForHeapStart();
    gpu.ptr += static_cast<UINT64>(slot) * 2 * m_descriptorSize;
    const uint32_t size[2] { width, height };
    list->SetDescriptorHeaps(1, &m_heap);
    list->SetComputeRootSignature(m_rootSignature);
    list->SetPipelineState(m_pipeline);
    list->SetComputeRoot32BitConstants(0, 2, size, 0);
    list->SetComputeRootDescriptorTable(1, gpu);
    list->Dispatch((width + 7) / 8, (height + 7) / 8, 1);

    std::swap(barrier.Transition.StateBefore, barrier.Transition.StateAfter);
    list->ResourceBarrier(1, &barrier);
    return m_output;
}

void InputClamp::EndFrame(uint64_t frame)
{
    m_frame = frame;
    std::erase_if(m_replaced, [frame](Replaced& r) {
        if (frame - r.Frame < FramesBeforeRelease)
            return false;
        Release(r.Texture);
        return true;
    });
}

} // namespace overlay
