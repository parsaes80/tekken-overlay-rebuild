#pragma once
// Diagnostics: GPU time per render pass, named by the game's own GPU crash breadcrumbs. Written to gpu-profile.txt.

#include <atomic>
#include <cstdint>
#include <memory>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

struct ID3D12CommandQueue;
struct ID3D12Device;
struct ID3D12GraphicsCommandList;
struct ID3D12QueryHeap;

namespace overlay {

class GpuProfiler {
public:
    ~GpuProfiler();

    void Start(std::string title); // any thread; the next frames are captured
    void OnPresent(ID3D12Device* device, ID3D12CommandQueue* queue); // presenting thread, every frame
    std::string Status();

    // FRHIBreadcrumb; commands on this thread belong to the latest one.
    struct Breadcrumb {
        const Breadcrumb* Parent;
        const wchar_t* Name;
    };

private:
    static constexpr uint32_t MaxTimestamps = 1 << 16;
    static constexpr int FramesToCapture = 60, FramesToSettle = 8;
    struct Mark {
        ID3D12GraphicsCommandList* List;
        uint32_t Recording, Pass; // which recording of the list, and index into m_names (EndOfList = closed)
    };
    struct ListState {
        uint32_t Recording = 0;
        uint32_t Pass = ~0u;
        const Breadcrumb* Crumb = nullptr;
    };
    static constexpr uint32_t EndOfList = ~1u;

    bool InstallHooks(ID3D12Device* device);
    void OnWork(ID3D12GraphicsCommandList* list);
    void OnClose(ID3D12GraphicsCommandList* list);
    void Stamp(ID3D12GraphicsCommandList* list, ListState& state, uint32_t pass);
    uint32_t PassIndex(const Breadcrumb* crumb);
    void Finish(ID3D12Device* device, ID3D12CommandQueue* queue);
    void SetStatus(std::string status);

    std::atomic<bool> m_requested { false }, m_capturing { false };
    std::mutex m_mutex;
    std::string m_title, m_status;
    std::vector<std::string> m_names;
    std::unordered_map<std::string, uint32_t> m_nameIndex;
    std::unordered_map<ID3D12GraphicsCommandList*, ListState> m_lists;
    std::vector<Mark> m_marks; // index = timestamp slot
    uint32_t m_recordings = 0;
    ID3D12QueryHeap* m_heap = nullptr;
    int m_frames = 0, m_settle = 0;
    double m_startMs = 0, m_frameMs = 0;
    bool m_hooked = false;
    std::vector<std::shared_ptr<void>> m_hooks;
};

} // namespace overlay
