#include "render/D3D12Hook.h"

#include <d3d11.h>
#include <imgui.h>
#include <imgui_impl_dx12.h>

#include <chrono>
#include <thread>

#include "core/Diagnostics.h"
#include "core/Hook.h"
#include "core/Log.h"

namespace overlay {

using ExecuteCommandListsFn = void(ID3D12CommandQueue*, UINT, ID3D12CommandList* const*);
using PresentFn = HRESULT(IDXGISwapChain3*, UINT, UINT);
using ResizeBuffersFn = HRESULT(IDXGISwapChain3*, UINT, UINT, UINT, DXGI_FORMAT, UINT);

using ExecuteCommandListsHook = Hook<ExecuteCommandListsFn, 0>;
using PresentHook = Hook<PresentFn, 1>;
using ResizeBuffersHook = Hook<ResizeBuffersFn, 2>;

struct D3D12Methods {
    void* ExecuteCommandLists = nullptr; // ID3D12CommandQueue vtable[10]  (kiero index 54)
    void* Present = nullptr;             // IDXGISwapChain vtable[8]       (kiero index 140)
    void* ResizeBuffers = nullptr;       // IDXGISwapChain vtable[13]      (kiero index 145)
};

template <typename T>
static void SafeRelease(T*& object)
{
    if (object) {
        object->Release();
        object = nullptr;
    }
}

// Creates throwaway objects just to read their vtables (0x1800eacc0).
static bool GetD3D12Methods(D3D12Methods& methods)
{
    WNDCLASSEXA windowClass = { sizeof(windowClass), CS_HREDRAW | CS_VREDRAW, DefWindowProcA, 0, 0,
                                GetModuleHandleA(nullptr), nullptr, nullptr, nullptr, nullptr, "Kiero", nullptr };
    RegisterClassExA(&windowClass);
    HWND window = CreateWindowExA(0, "Kiero", "Kiero DirectX Window", WS_OVERLAPPEDWINDOW, 0, 0, 100, 100, nullptr,
                                  nullptr, windowClass.hInstance, nullptr);

    bool ok = false;
    IDXGIFactory4* factory = nullptr;
    IDXGIAdapter* adapter = nullptr;
    ID3D12Device* device = nullptr;
    ID3D12CommandQueue* queue = nullptr;
    ID3D11Device* device11 = nullptr;
    IDXGISwapChain* swapChain = nullptr;

    do {
        if (FAILED(CreateDXGIFactory1(IID_PPV_ARGS(&factory))) || FAILED(factory->EnumAdapters(0, &adapter)))
            break;
        if (FAILED(D3D12CreateDevice(adapter, D3D_FEATURE_LEVEL_11_0, IID_PPV_ARGS(&device))))
            break;

        D3D12_COMMAND_QUEUE_DESC queueDesc = {};
        if (FAILED(device->CreateCommandQueue(&queueDesc, IID_PPV_ARGS(&queue))))
            break;

        DXGI_SWAP_CHAIN_DESC desc = {};
        desc.BufferDesc = { 100, 100, { 60, 1 }, DXGI_FORMAT_R10G10B10A2_UNORM };
        desc.SampleDesc = { 1, 0 };
        desc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
        desc.BufferCount = 2;
        desc.OutputWindow = window;
        desc.Windowed = TRUE;
        desc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
        desc.Flags = DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH;

        // Swap chains of both APIs share a vtable; RenoDX mixes up the formats of two on one D3D12 device and crashes the GPU.
        D3D11CreateDevice(adapter, D3D_DRIVER_TYPE_UNKNOWN, nullptr, 0, nullptr, 0, D3D11_SDK_VERSION, &device11, nullptr, nullptr);
        if (!device11 || FAILED(factory->CreateSwapChain(device11, &desc, &swapChain))) {
            LOG_F(WARNING, "No D3D11 swap chain; using a D3D12 one to find Present");
            if (FAILED(factory->CreateSwapChain(queue, &desc, &swapChain)))
                break;
        }

        void** queueVtable = *reinterpret_cast<void***>(queue);
        void** swapChainVtable = *reinterpret_cast<void***>(swapChain);
        methods.ExecuteCommandLists = queueVtable[10];
        methods.Present = swapChainVtable[8];
        methods.ResizeBuffers = swapChainVtable[13];
        ok = true;
    } while (false);

    SafeRelease(swapChain);
    SafeRelease(device11);
    SafeRelease(queue);
    SafeRelease(device);
    SafeRelease(adapter);
    SafeRelease(factory);
    DestroyWindow(window);
    UnregisterClassA("Kiero", windowClass.hInstance);
    return ok;
}

D3D12Hook::~D3D12Hook()
{
    Remove();
}

bool D3D12Hook::Install(
    std::function<void(D3D12Hook&)> onInitialized)
{
    D3D12Methods methods;
    if (!GetD3D12Methods(methods)) {
        LOG_F(ERROR, "Couldn't create the dummy D3D12 device to find the swap chain methods.");
        return false;
    }
    m_onInitialized = std::move(onInitialized);

    m_executeCommandListsHook = std::make_shared<ExecuteCommandListsHook>(
        methods.ExecuteCommandLists,
        [this](ExecuteCommandListsHook::Function original, ID3D12CommandQueue* queue, UINT count,
               ID3D12CommandList* const* lists) {
            OnExecuteCommandLists(queue);
            original(queue, count, lists);
        });

    m_presentHook = std::make_shared<PresentHook>(
        methods.Present, [this](PresentHook::Function original, IDXGISwapChain3* swapChain, UINT sync, UINT flags) {
            OnPresent(swapChain);
            return original(swapChain, sync, flags);
        });

    m_resizeBuffersHook = std::make_shared<ResizeBuffersHook>(
        methods.ResizeBuffers,
        [this](ResizeBuffersHook::Function original, IDXGISwapChain3* swapChain, UINT count, UINT width, UINT height,
               DXGI_FORMAT format, UINT flags) {
            return OnResizeBuffers(swapChain, count, width, height, format, flags, original);
        });
    return true;
}

void D3D12Hook::Remove()
{
    if (!m_presentHook || m_uninitialized)
        return;

    m_uninitializeRequested = true;
    auto start = std::chrono::steady_clock::now();
    while (!m_uninitialized && m_initialized
           && std::chrono::steady_clock::now() - start < std::chrono::microseconds(100999))
        std::this_thread::sleep_for(std::chrono::milliseconds(10));

    m_presentHook.reset();
    m_resizeBuffersHook.reset();
    m_executeCommandListsHook.reset();
    m_uninitialized = true;
}

// 0x180082070; only a DIRECT queue can render the overlay.
void D3D12Hook::OnExecuteCommandLists(ID3D12CommandQueue* queue)
{
    if (!m_queue && queue->GetDesc().Type == D3D12_COMMAND_LIST_TYPE_DIRECT)
        m_queue = queue;
}

void D3D12Hook::OnPresent(IDXGISwapChain3* swapChain)
{
    m_lastPresent = GetTickCount64();
    if (m_uninitialized)
        return;

    if (m_uninitializeRequested) { // 0x180082ef0
        if (m_initialized) {
            Uninitialized.Emit();
            ReleaseResources();
            m_initialized = false;
        }
        m_uninitialized = true;
        return;
    }

    if (!m_initialized) { // 0x180082590, first Present after the queue is known
        if (!m_queue)
            return;
        if (!CreateResources(swapChain)) {
            m_uninitialized = true;
            return;
        }
        m_initialized = true;
        if (m_onInitialized)
            m_onInitialized(*this);
    }

    if (swapChain == m_swapChain) {
        Diagnostics::Fps().Presents++;
        Diagnostics::LogIfDue();
        Render.Emit();
        BeforePresent.Emit();
    }
}

bool D3D12Hook::CreateResources(IDXGISwapChain3* swapChain)
{
    auto fail = [](const char* message) {
        MessageBoxA(nullptr, message, nullptr, 0);
        LOG_F(ERROR, "%s", message);
        return false;
    };

    m_swapChain = swapChain;
    if (FAILED(swapChain->GetDesc(&m_desc)))
        return fail("ERROR: swapChain->GetDesc");
    if (FAILED(swapChain->GetDevice(IID_PPV_ARGS(&m_device))))
        return fail("ERROR: swapChain->GetDevice");

    // One allocator per back buffer, its reuse guarded by the fence.
    m_frames.resize(m_desc.BufferCount);
    m_frameFenceValues.assign(m_desc.BufferCount, 0);
    for (FrameContext& frame : m_frames)
        if (FAILED(m_device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&frame.Allocator))))
            return fail("ERROR: D3D12Device->CreateCommandAllocator");

    if (FAILED(m_device->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, m_frames[0].Allocator, nullptr,
                                           IID_PPV_ARGS(&m_commandList))))
        return fail("ERROR: D3D12Device.CreateCommandList");
    if (FAILED(m_commandList->Close()))
        return fail("ERROR: D3D12GraphicsCommandList->Close");
    if (FAILED(m_device->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&m_fence))))
        return fail("ERROR: D3D12Device->CreateFence");

    D3D12_DESCRIPTOR_HEAP_DESC srvDesc = { D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV, m_desc.BufferCount,
                                           D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE, 0 };
    D3D12_DESCRIPTOR_HEAP_DESC rtvDesc = { D3D12_DESCRIPTOR_HEAP_TYPE_RTV, m_desc.BufferCount,
                                           D3D12_DESCRIPTOR_HEAP_FLAG_NONE, 1 };
    if (FAILED(m_device->CreateDescriptorHeap(&srvDesc, IID_PPV_ARGS(&m_srvHeap)))
        || FAILED(m_device->CreateDescriptorHeap(&rtvDesc, IID_PPV_ARGS(&m_rtvHeap))))
        return fail("ERROR: D3D12Device->CreateDescriptorHeap");

    if (!CreateRenderTargets())
        return fail("ERROR: swapChain->GetBuffer");
    return true;
}

bool D3D12Hook::CreateRenderTargets()
{
    const UINT increment = m_device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);
    D3D12_CPU_DESCRIPTOR_HANDLE handle = m_rtvHeap->GetCPUDescriptorHandleForHeapStart();
    for (UINT i = 0; i < m_frames.size(); ++i) {
        ID3D12Resource*& buffer = m_frames[i].BackBuffer;
        if (FAILED(m_swapChain->GetBuffer(i, IID_PPV_ARGS(&buffer))) || !buffer) {
            buffer = nullptr;
            return i > 0; // fewer buffers than before
        }
        m_format = buffer->GetDesc().Format;
        m_device->CreateRenderTargetView(buffer, nullptr, handle);
        m_frames[i].Rtv = handle;
        handle.ptr += increment;
    }
    return true;
}

void D3D12Hook::WaitForGpu()
{
    if (!m_queue || !m_fence)
        return;
    m_queue->Signal(m_fence, ++m_fenceValue);
    if (m_fence->GetCompletedValue() < m_fenceValue) {
        HANDLE event = CreateEventA(nullptr, FALSE, FALSE, nullptr);
        m_fence->SetEventOnCompletion(m_fenceValue, event);
        WaitForSingleObject(event, 1000);
        CloseHandle(event);
    }
}

void D3D12Hook::ReleaseRenderTargets()
{
    WaitForGpu(); // it may still use the back buffers
    for (FrameContext& frame : m_frames)
        SafeRelease(frame.BackBuffer);
}

void D3D12Hook::ReleaseResources()
{
    ReleaseRenderTargets();
    for (FrameContext& frame : m_frames)
        SafeRelease(frame.Allocator);
    m_frames.clear();
    SafeRelease(m_commandList);
    SafeRelease(m_srvHeap);
    SafeRelease(m_rtvHeap);
    SafeRelease(m_fence);
    SafeRelease(m_device);
}

// 0x180082250: the back buffers must be released before the resize.
HRESULT D3D12Hook::OnResizeBuffers(IDXGISwapChain3* swapChain, UINT count, UINT width, UINT height,
                                   DXGI_FORMAT format, UINT flags,
                                   HRESULT (*original)(IDXGISwapChain3*, UINT, UINT, UINT, DXGI_FORMAT, UINT))
{
    const bool ours = m_initialized && swapChain == m_swapChain;
    if (ours)
        ReleaseRenderTargets();

    HRESULT result = original(swapChain, count, width, height, format, flags);

    if (ours && SUCCEEDED(result)) {
        swapChain->GetDesc(&m_desc);
        if (m_desc.BufferCount > m_frames.size()) // the SRV/RTV heaps are sized for the original count
            LOG_F(WARNING, "Swap chain buffer count grew to %u; overlay keeps %zu", m_desc.BufferCount, m_frames.size());
        const DXGI_FORMAT before = m_format;
        if (!CreateRenderTargets())
            LOG_F(WARNING, "The back buffers are unavailable after a resize");
        else if (m_format != before) {
            LOG_F(INFO, "Back buffer format changed from %d to %d", before, m_format);
            FormatChanged.Emit();
        }
    }
    return result;
}

// RenderFrame tail (0x18003e7e0): record ImGui into the current back buffer.
void D3D12Hook::SubmitImGuiDrawData()
{
    const UINT index = m_swapChain->GetCurrentBackBufferIndex();
    if (index >= m_frames.size())
        return;
    FrameContext& frame = m_frames[index];
    if (!frame.BackBuffer)
        return;

    if (m_fence->GetCompletedValue() < m_frameFenceValues[index]) {
        HANDLE event = CreateEventA(nullptr, FALSE, FALSE, nullptr);
        m_fence->SetEventOnCompletion(m_frameFenceValues[index], event);
        WaitForSingleObject(event, 1000);
        CloseHandle(event);
    }
    frame.Allocator->Reset();

    D3D12_RESOURCE_BARRIER barrier = {};
    barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
    barrier.Transition.pResource = frame.BackBuffer;
    barrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
    barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_PRESENT;
    barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_RENDER_TARGET;

    m_commandList->Reset(frame.Allocator, nullptr);
    m_commandList->ResourceBarrier(1, &barrier);
    m_commandList->OMSetRenderTargets(1, &frame.Rtv, FALSE, nullptr);
    m_commandList->SetDescriptorHeaps(1, &m_srvHeap);
    ImGui_ImplDX12_RenderDrawData(ImGui::GetDrawData(), m_commandList);

    std::swap(barrier.Transition.StateBefore, barrier.Transition.StateAfter);
    m_commandList->ResourceBarrier(1, &barrier);
    m_commandList->Close();

    ID3D12CommandList* lists[] = { m_commandList };
    m_queue->ExecuteCommandLists(1, lists);
    m_queue->Signal(m_fence, ++m_fenceValue);
    m_frameFenceValues[index] = m_fenceValue;
}

} // namespace overlay
