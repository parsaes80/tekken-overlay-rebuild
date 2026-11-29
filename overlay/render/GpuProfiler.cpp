#include "render/GpuProfiler.h"

#include <windows.h>

#include <d3d12.h>

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <map>

#include "core/Hook.h"
#include "core/Log.h"
#include "core/Memory.h"
#include "core/Paths.h"

namespace overlay {

static thread_local const GpuProfiler::Breadcrumb* t_breadcrumb = nullptr;
static std::atomic<bool> g_trackBreadcrumbs { false };

// FRHICommandSetBreadcrumbStackTop: vtable, next command, breadcrumb.
struct BreadcrumbCommand {
    void** VTable;
    void* Next;
    const GpuProfiler::Breadcrumb* Crumb;
};
using ExecuteCommandFn = void (*)(BreadcrumbCommand*, void*, void*);
static ExecuteCommandFn g_executeBreadcrumb;

static void ExecuteBreadcrumb(BreadcrumbCommand* command, void* commandList, void* debugContext)
{
    if (g_trackBreadcrumbs.load(std::memory_order_relaxed))
        t_breadcrumb = command->Crumb;
    g_executeBreadcrumb(command, commandList, debugContext);
}

// Finds a class's vtable from its C++ type information, which is stored under its name in the exe.
static void** FindVTable(const char* typeName)
{
    const ModuleRange game = GetMainModule();
    auto* base = reinterpret_cast<const uint8_t*>(game.Base);
    const size_t length = std::strlen(typeName) + 1;
    auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
    auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS64*>(base + dos->e_lfanew);
    auto* sections = IMAGE_FIRST_SECTION(nt);
    const auto forEachData = [&](auto visit) -> const uint8_t* {
        for (int i = 0; i < nt->FileHeader.NumberOfSections; ++i) {
            if (sections[i].Characteristics & IMAGE_SCN_MEM_EXECUTE)
                continue;
            const uint8_t* begin = base + sections[i].VirtualAddress;
            if (!IsReadable(begin, sections[i].Misc.VirtualSize))
                continue;
            for (const uint8_t* p = begin; p + 64 < begin + sections[i].Misc.VirtualSize; p += 4)
                if (visit(p))
                    return p;
        }
        return nullptr;
    };
    const uint8_t* locator = nullptr;
    forEachData([&](const uint8_t* name) { // the name can also occur elsewhere, so try every match
        if (*name != '.' || std::memcmp(name, typeName, length) != 0)
            return false;
        const auto typeRva = static_cast<uint32_t>(name - 0x10 - base);
        locator = forEachData([&](const uint8_t* p) {
            auto* v = reinterpret_cast<const uint32_t*>(p);
            return v[0] == 1 && v[3] == typeRva && v[5] == static_cast<uint32_t>(p - base);
        });
        return locator != nullptr;
    });
    if (!locator)
        return nullptr;
    const uint8_t* slot = forEachData([&](const uint8_t* p) {
        return reinterpret_cast<uintptr_t>(p) % 8 == 0 && *reinterpret_cast<const uint64_t*>(p) == reinterpret_cast<uint64_t>(locator);
    });
    return slot ? reinterpret_cast<void**>(const_cast<uint8_t*>(slot + 8)) : nullptr;
}

static bool PatchSlot(void** slot, void* function)
{
    DWORD old;
    if (!VirtualProtect(slot, sizeof(void*), PAGE_READWRITE, &old))
        return false;
    *slot = function;
    VirtualProtect(slot, sizeof(void*), old, &old);
    return true;
}

static void** g_breadcrumbSlot;

using CloseHook = Hook<HRESULT(ID3D12GraphicsCommandList*), 30>;
using DrawHook = Hook<void(ID3D12GraphicsCommandList*, UINT, UINT, UINT, UINT), 31>;
using DrawIndexedHook = Hook<void(ID3D12GraphicsCommandList*, UINT, UINT, UINT, INT, UINT), 32>;
using DispatchHook = Hook<void(ID3D12GraphicsCommandList*, UINT, UINT, UINT), 33>;
using CopyTextureHook = Hook<void(ID3D12GraphicsCommandList*, const D3D12_TEXTURE_COPY_LOCATION*, UINT, UINT, UINT,
                                  const D3D12_TEXTURE_COPY_LOCATION*, const D3D12_BOX*), 34>;
using CopyResourceHook = Hook<void(ID3D12GraphicsCommandList*, ID3D12Resource*, ID3D12Resource*), 35>;
using ExecuteIndirectHook = Hook<void(ID3D12GraphicsCommandList*, ID3D12CommandSignature*, UINT, ID3D12Resource*, UINT64,
                                      ID3D12Resource*, UINT64), 36>;

GpuProfiler::~GpuProfiler()
{
    m_capturing = false;
    g_trackBreadcrumbs = false;
    m_hooks.clear();
    if (g_breadcrumbSlot)
        PatchSlot(g_breadcrumbSlot, reinterpret_cast<void*>(g_executeBreadcrumb));
}

bool GpuProfiler::InstallHooks(ID3D12Device* device)
{
    if (m_hooked)
        return true;
    if (!g_breadcrumbSlot) {
        void** vtable = FindVTable(".?AUFRHICommandSetBreadcrumbStackTop@@");
        if (!vtable) {
            SetStatus("GPU profile: the game's pass names were not found.");
            return false;
        }
        g_executeBreadcrumb = reinterpret_cast<ExecuteCommandFn>(vtable[0]);
        if (!PatchSlot(vtable, reinterpret_cast<void*>(&ExecuteBreadcrumb)))
            return false;
        g_breadcrumbSlot = vtable;
    }
    ID3D12CommandAllocator* allocator = nullptr;
    ID3D12GraphicsCommandList* list = nullptr;
    if (FAILED(device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&allocator)))
        || FAILED(device->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, allocator, nullptr, IID_PPV_ARGS(&list))))
        return false;
    list->Close();
    void** v = *reinterpret_cast<void***>(list);
    m_hooks.push_back(std::make_shared<CloseHook>(v[9], [this](CloseHook::Function original, ID3D12GraphicsCommandList* l) {
        OnClose(l);
        return original(l);
    }));
    m_hooks.push_back(std::make_shared<DrawHook>(v[12], [this](DrawHook::Function original, ID3D12GraphicsCommandList* l, UINT a, UINT b, UINT c, UINT d) {
        OnWork(l);
        original(l, a, b, c, d);
    }));
    m_hooks.push_back(std::make_shared<DrawIndexedHook>(v[13], [this](DrawIndexedHook::Function original, ID3D12GraphicsCommandList* l, UINT a, UINT b, UINT c, INT d, UINT e) {
        OnWork(l);
        original(l, a, b, c, d, e);
    }));
    m_hooks.push_back(std::make_shared<DispatchHook>(v[14], [this](DispatchHook::Function original, ID3D12GraphicsCommandList* l, UINT x, UINT y, UINT z) {
        OnWork(l);
        original(l, x, y, z);
    }));
    m_hooks.push_back(std::make_shared<CopyTextureHook>(
        v[16], [this](CopyTextureHook::Function original, ID3D12GraphicsCommandList* l, const D3D12_TEXTURE_COPY_LOCATION* a, UINT x, UINT y, UINT z,
                      const D3D12_TEXTURE_COPY_LOCATION* b, const D3D12_BOX* box) {
            OnWork(l);
            original(l, a, x, y, z, b, box);
        }));
    m_hooks.push_back(std::make_shared<CopyResourceHook>(v[17], [this](CopyResourceHook::Function original, ID3D12GraphicsCommandList* l, ID3D12Resource* a, ID3D12Resource* b) {
        OnWork(l);
        original(l, a, b);
    }));
    m_hooks.push_back(std::make_shared<ExecuteIndirectHook>(
        v[59], [this](ExecuteIndirectHook::Function original, ID3D12GraphicsCommandList* l, ID3D12CommandSignature* s, UINT n, ID3D12Resource* a,
                      UINT64 ao, ID3D12Resource* c, UINT64 co) {
            OnWork(l);
            original(l, s, n, a, ao, c, co);
        }));
    list->Release();
    allocator->Release();
    m_hooked = true;
    return true;
}

uint32_t GpuProfiler::PassIndex(const Breadcrumb* crumb)
{
    std::string path;
    for (int depth = 0; crumb && depth < 8; crumb = crumb->Parent, ++depth) {
        if (!IsReadable(crumb, sizeof *crumb) || !IsReadable(crumb->Name, 2))
            break;
        std::string name;
        for (const wchar_t* c = crumb->Name; *c && name.size() < 90; ++c)
            name.push_back(*c < 128 ? static_cast<char>(*c) : '?');
        path = path.empty() ? name : name + " / " + path;
    }
    // The game never closes this decal scope, so everything after it would be listed inside it.
    for (const char* noise : { "CompositionBeforeBasePass / DeferredDecals %s / Decals (Visible %d, Total: %d) / ", "Scene / Scene / " })
        if (const size_t at = path.find(noise); at != std::string::npos)
            path.erase(at, std::strlen(noise));
    if (path.empty())
        path = "(no name)";
    auto [it, isNew] = m_nameIndex.try_emplace(path, static_cast<uint32_t>(m_names.size()));
    if (isNew)
        m_names.push_back(path);
    return it->second;
}

void GpuProfiler::Stamp(ID3D12GraphicsCommandList* list, ListState& state, uint32_t pass)
{
    if (m_marks.size() >= MaxTimestamps)
        return;
    list->EndQuery(m_heap, D3D12_QUERY_TYPE_TIMESTAMP, static_cast<UINT>(m_marks.size()));
    m_marks.push_back({ list, state.Recording, pass });
    state.Pass = pass;
}

void GpuProfiler::OnWork(ID3D12GraphicsCommandList* list)
{
    if (!m_capturing.load(std::memory_order_acquire))
        return;
    std::lock_guard lock(m_mutex);
    if (!m_capturing || !m_heap || list->GetType() != D3D12_COMMAND_LIST_TYPE_DIRECT)
        return;
    ListState& state = m_lists[list];
    if (state.Recording == 0)
        state.Recording = ++m_recordings;
    else if (state.Crumb == t_breadcrumb)
        return;
    state.Crumb = t_breadcrumb;
    if (const uint32_t pass = PassIndex(t_breadcrumb); pass != state.Pass)
        Stamp(list, state, pass);
}

void GpuProfiler::OnClose(ID3D12GraphicsCommandList* list)
{
    if (!m_capturing.load(std::memory_order_acquire))
        return;
    std::lock_guard lock(m_mutex);
    auto it = m_lists.find(list);
    if (it == m_lists.end() || !m_heap)
        return;
    Stamp(list, it->second, EndOfList);
    m_lists.erase(it);
}

void GpuProfiler::Start(std::string title)
{
    std::lock_guard lock(m_mutex);
    if (m_requested || m_capturing || m_settle > 0)
        return;
    m_title = std::move(title);
    m_status = "GPU profile: capturing...";
    m_requested = true;
}

std::string GpuProfiler::Status()
{
    std::lock_guard lock(m_mutex);
    return m_status;
}

void GpuProfiler::SetStatus(std::string status)
{
    LOG_F(INFO, "%s", status.c_str());
    std::lock_guard lock(m_mutex);
    m_status = std::move(status);
}

static double NowMs()
{
    return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now().time_since_epoch()).count();
}

void GpuProfiler::OnPresent(ID3D12Device* device, ID3D12CommandQueue* queue)
{
    if (!device || !queue)
        return;
    if (m_requested) {
        if (!InstallHooks(device)) {
            m_requested = false;
            return;
        }
        std::lock_guard lock(m_mutex);
        if (!m_heap) {
            D3D12_QUERY_HEAP_DESC heap { D3D12_QUERY_HEAP_TYPE_TIMESTAMP, MaxTimestamps, 0 };
            device->CreateQueryHeap(&heap, IID_PPV_ARGS(&m_heap));
        }
        m_marks.clear();
        m_lists.clear();
        m_names.clear();
        m_nameIndex.clear();
        m_frames = 0;
        m_startMs = NowMs();
        g_trackBreadcrumbs = true;
        m_capturing = m_heap != nullptr;
        m_requested = false;
        return;
    }
    if (m_capturing && ++m_frames >= FramesToCapture) {
        std::lock_guard lock(m_mutex);
        m_frameMs = (NowMs() - m_startMs) / m_frames;
        m_capturing = false;
        g_trackBreadcrumbs = false;
        m_settle = FramesToSettle;
        return;
    }
    if (m_settle > 0 && --m_settle == 0)
        Finish(device, queue);
}

void GpuProfiler::Finish(ID3D12Device* device, ID3D12CommandQueue* queue)
{
    const auto count = static_cast<UINT>(m_marks.size());
    UINT64 frequency = 0;
    queue->GetTimestampFrequency(&frequency);
    if (count < 2 || frequency == 0)
        return SetStatus("GPU profile: nothing was captured.");

    ID3D12CommandAllocator* allocator = nullptr;
    ID3D12GraphicsCommandList* list = nullptr;
    ID3D12Fence* fence = nullptr;
    ID3D12Resource* readback = nullptr;
    D3D12_HEAP_PROPERTIES properties { D3D12_HEAP_TYPE_READBACK };
    D3D12_RESOURCE_DESC buffer { D3D12_RESOURCE_DIMENSION_BUFFER, 0, UINT64(count) * 8, 1, 1, 1, DXGI_FORMAT_UNKNOWN, { 1, 0 },
                                 D3D12_TEXTURE_LAYOUT_ROW_MAJOR, D3D12_RESOURCE_FLAG_NONE };
    const bool ok = SUCCEEDED(device->CreateCommittedResource(&properties, D3D12_HEAP_FLAG_NONE, &buffer, D3D12_RESOURCE_STATE_COPY_DEST,
                                                              nullptr, IID_PPV_ARGS(&readback)))
                    && SUCCEEDED(device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&allocator)))
                    && SUCCEEDED(device->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, allocator, nullptr, IID_PPV_ARGS(&list)))
                    && SUCCEEDED(device->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&fence)));
    std::vector<uint64_t> ticks(count);
    if (ok) {
        list->ResolveQueryData(m_heap, D3D12_QUERY_TYPE_TIMESTAMP, 0, count, readback, 0);
        list->Close();
        ID3D12CommandList* lists[] = { list };
        queue->ExecuteCommandLists(1, lists);
        queue->Signal(fence, 1);
        HANDLE event = CreateEventA(nullptr, FALSE, FALSE, nullptr);
        fence->SetEventOnCompletion(1, event);
        WaitForSingleObject(event, 2000);
        CloseHandle(event);
        uint64_t* data = nullptr;
        if (fence->GetCompletedValue() >= 1 && SUCCEEDED(readback->Map(0, nullptr, reinterpret_cast<void**>(&data)))) {
            std::copy(data, data + count, ticks.begin());
            readback->Unmap(0, nullptr);
        }
    }
    for (IUnknown* object : { static_cast<IUnknown*>(list), static_cast<IUnknown*>(allocator), static_cast<IUnknown*>(fence), static_cast<IUnknown*>(readback) })
        if (object)
            object->Release();

    std::map<uint32_t, std::vector<uint32_t>> recordings; // list recording -> its timestamps in order
    for (uint32_t i = 0; i < count; ++i)
        recordings[m_marks[i].Recording].push_back(i);
    std::vector<double> passMs(m_names.size());
    uint64_t first = ~0ull, last = 0;
    for (const auto& [id, marks] : recordings)
        for (size_t k = 0; k + 1 < marks.size(); ++k) {
            const uint64_t a = ticks[marks[k]], b = ticks[marks[k + 1]];
            if (m_marks[marks[k]].Pass >= passMs.size() || b <= a)
                continue;
            passMs[m_marks[marks[k]].Pass] += static_cast<double>(b - a) * 1000.0 / static_cast<double>(frequency);
            first = std::min(first, a);
            last = std::max(last, b);
        }
    const double frames = m_frames;
    std::map<std::string, double> groups;
    std::vector<std::pair<double, std::string>> rows;
    double total = 0;
    for (size_t i = 0; i < m_names.size(); ++i) {
        const double ms = passMs[i] / frames;
        rows.push_back({ ms, m_names[i] });
        const std::string& path = m_names[i];
        groups[path.substr(0, path.find(" / "))] += ms;
        total += ms;
    }
    std::sort(rows.rbegin(), rows.rend());
    std::vector<std::pair<double, std::string>> sortedGroups;
    for (const auto& [name, ms] : groups)
        sortedGroups.push_back({ ms, name });
    std::sort(sortedGroups.rbegin(), sortedGroups.rend());

    std::ofstream out(std::filesystem::path(Paths::OverlayDirectory()) / L"gpu-profile.txt", std::ios::app);
    char line[256];
    const auto write = [&](double ms, const std::string& name) {
        std::snprintf(line, sizeof line, "  %7.3f ms  ", ms);
        out << line << name << "\n";
    };
    std::snprintf(line, sizeof line, "=== %s | frame %.2f ms, measured GPU passes %.2f ms, GPU span %.2f ms per frame (%d frames, %u marks)\n",
                  m_title.c_str(), m_frameMs, total, last > first ? static_cast<double>(last - first) * 1000.0 / static_cast<double>(frequency) / frames : 0.0,
                  m_frames, count);
    out << line << "By group:\n";
    for (const auto& [ms, name] : sortedGroups)
        if (ms >= 0.01)
            write(ms, name);
    const double span = last > first ? static_cast<double>(last - first) * 1000.0 / static_cast<double>(frequency) / frames : 0.0;
    write(span - total, "(gaps: other programs, waiting, work without a pass)");
    out << "By pass:\n";
    for (const auto& [ms, name] : rows)
        if (ms >= 0.005)
            write(ms, name);
    out << "\n";
    out.close();
    std::snprintf(line, sizeof line, "GPU profile: saved to gpu-profile.txt (frame %.2f ms, passes %.2f ms).", m_frameMs, total);
    SetStatus(line);
}

} // namespace overlay
