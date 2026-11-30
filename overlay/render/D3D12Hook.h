#pragma once
// Hooks Present, ResizeBuffers and ExecuteCommandLists to draw on top of the game.

#include <d3d12.h>
#include <dxgi1_4.h>

#include <atomic>
#include <functional>
#include <memory>
#include <vector>

#include "core/Signal.h"

namespace overlay {

class D3D12Hook {
public:
    D3D12Hook() = default;
    ~D3D12Hook();

    // 0x180081b90. onInitialized runs on the render thread inside the first usable Present.
    bool Install(std::function<void(D3D12Hook&)> onInitialized);
    // 0x1800829c0. Tears everything down on the next Present; waits up to ~101 ms.
    void Remove();

    Signal<> Render;        // before the game's Present (overlay draws here)
    Signal<> BeforePresent; // after Render, immediately before the game's Present (frame limiter)
    Signal<> FormatChanged; // the back buffers changed format (HDR switched, or an HDR add-on); the GPU is idle
    Signal<> Uninitialized; // render thread, right before resources are released

    void WaitForGpu(); // everything drawn so far, up to 1 s

    // Records the ImGui draw data into the current back buffer and submits it.
    void SubmitImGuiDrawData();

    ID3D12Device* Device() const { return m_device; }
    ID3D12CommandQueue* Queue() const { return m_queue; }
    uint64_t LastPresent() const { return m_lastPresent; } // GetTickCount64()
    ID3D12DescriptorHeap* SrvHeap() const { return m_srvHeap; }
    HWND Window() const { return m_desc.OutputWindow; }
    UINT BufferCount() const { return m_desc.BufferCount; }
    DXGI_FORMAT Format() const { return m_format; } // of the back buffers; the swap chain's own description can differ

private:
    struct FrameContext {
        ID3D12CommandAllocator* Allocator = nullptr;
        ID3D12Resource* BackBuffer = nullptr;
        D3D12_CPU_DESCRIPTOR_HANDLE Rtv {};
    };

    bool CreateResources(IDXGISwapChain3* swapChain);
    bool CreateRenderTargets(); // false: nothing can be drawn until the next resize
    void ReleaseRenderTargets();
    void ReleaseResources();

    void OnExecuteCommandLists(ID3D12CommandQueue* queue);
    void OnPresent(IDXGISwapChain3* swapChain);
    HRESULT OnResizeBuffers(IDXGISwapChain3* swapChain, UINT count, UINT width, UINT height, DXGI_FORMAT format,
                            UINT flags, HRESULT (*original)(IDXGISwapChain3*, UINT, UINT, UINT, DXGI_FORMAT, UINT));

    std::function<void(D3D12Hook&)> m_onInitialized;
    IDXGISwapChain3* m_swapChain = nullptr;
    DXGI_SWAP_CHAIN_DESC m_desc {};
    DXGI_FORMAT m_format = DXGI_FORMAT_UNKNOWN;
    ID3D12Device* m_device = nullptr;
    ID3D12CommandQueue* m_queue = nullptr;
    ID3D12GraphicsCommandList* m_commandList = nullptr;
    ID3D12DescriptorHeap* m_srvHeap = nullptr;
    ID3D12DescriptorHeap* m_rtvHeap = nullptr;
    ID3D12Fence* m_fence = nullptr;
    UINT64 m_fenceValue = 0;
    std::vector<FrameContext> m_frames;
    std::vector<UINT64> m_frameFenceValues;

    std::atomic<uint64_t> m_lastPresent { 0 };
    std::atomic<bool> m_initialized { false };
    std::atomic<bool> m_uninitializeRequested { false };
    std::atomic<bool> m_uninitialized { false };

    std::shared_ptr<void> m_executeCommandListsHook;
    std::shared_ptr<void> m_presentHook;
    std::shared_ptr<void> m_resizeBuffersHook;
};

} // namespace overlay
