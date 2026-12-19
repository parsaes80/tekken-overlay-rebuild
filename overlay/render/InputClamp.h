#pragma once
// Before FSR 4: copies the game's color into a texture of our own with NaN made 0 and values limited to 0..65504, as
// FSR 2 does with its input. Some stage materials write infinity, which FSR 4 would otherwise keep in its history.
// Off unless the settings file's upscaling section has ClampInput: true (GlassFix handles the stage we know of).

#include <cstdint>
#include <vector>

struct ID3D12DescriptorHeap;
struct ID3D12Device;
struct ID3D12GraphicsCommandList;
struct ID3D12PipelineState;
struct ID3D12Resource;
struct ID3D12RootSignature;

namespace overlay {

class InputClamp {
public:
    InputClamp() = default;
    ~InputClamp();
    InputClamp(const InputClamp&) = delete;
    InputClamp& operator=(const InputClamp&) = delete;

    // Records the pass over width x height texels of color, which must be in the compute-read state. Returns the copy,
    // left in the compute-read state, or nullptr when the pass can't run.
    ID3D12Resource* Record(ID3D12GraphicsCommandList* list, ID3D12Resource* color, uint32_t width, uint32_t height);
    void EndFrame(uint64_t frame); // releases replaced copies once the GPU can't be using them

private:
    bool Initialize(ID3D12Device* device);

    bool m_failed = false;
    ID3D12RootSignature* m_rootSignature = nullptr;
    ID3D12PipelineState* m_pipeline = nullptr;
    ID3D12DescriptorHeap* m_heap = nullptr;
    uint32_t m_descriptorSize = 0, m_slot = 0;
    ID3D12Resource* m_output = nullptr;
    struct Replaced {
        ID3D12Resource* Texture;
        uint64_t Frame;
    };
    std::vector<Replaced> m_replaced;
    uint64_t m_frame = 0;
};

} // namespace overlay
