#pragma once
// TekkenOverlayCommon::DataAccess memory layer + MemoryCommando scanner, reconstructed.
//
//   FindUniquePattern       0x180010800  (0 hits / >1 hits -> ScanMemoryError)
//   MemoryScanner (BMH)     0x1800f87d0 / 0x18010b280, regions via VirtualQuery (0x1800fab70)
//   BytePatternsCache       0x180010ce0 ctor, 0x1800413b0 Save
//   WithOffsetJumps decode  0x18007eb80   p = p + off + 4 + rel32(p + off) ... + extra
//   Direct4ByteJumps decode 0x180042750   v = *(int32*)(v + off) ... + extra

#include <windows.h>

#include <cstdint>
#include <map>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

namespace TekkenOverlayCommon::DataAccess {

struct ScanMemoryError : std::runtime_error {
    ScanMemoryError(const std::string& what, const std::string& pattern)
        : std::runtime_error(what + ": " + pattern), Pattern(pattern) {}
    std::string Pattern;
};

struct ModuleRange {
    uintptr_t Base = 0;
    size_t Size = 0;
};

ModuleRange GetMainModule();
uint32_t GetMainModuleTimeDateStamp();

// Every hit of a "48 8B ?? ..." pattern in all committed, readable regions of the module.
std::vector<uintptr_t> ScanModule(const ModuleRange& module, const std::string& pattern);
uintptr_t FindUniquePattern(const ModuleRange& module, const std::string& pattern);

// Read-guard for game memory (the original uses IsBadReadPtr).
bool IsReadable(const void* address, size_t size);

template <typename T>
std::optional<T> SafeRead(uintptr_t address)
{
    if (!IsReadable(reinterpret_cast<const void*>(address), sizeof(T)))
        return std::nullopt;
    return *reinterpret_cast<const T*>(address);
}

// assets/PatternsCache.yaml: { <exe TimeDateStamp>: { "<pattern>": <RVA of match start> } }
class BytePatternsCache {
public:
    static BytePatternsCache& Instance();

    std::optional<uint64_t> Find(const std::string& pattern) const;
    void Store(const std::string& pattern, uint64_t rva);
    void Save();

private:
    BytePatternsCache();

    std::wstring m_path;
    std::string m_fileContents;
    std::map<std::string, uint64_t> m_entries;
    uint32_t m_timestamp;
};

// Scan (or take from cache) and return the match start.
uintptr_t ResolvePattern(const std::string& pattern);

// Addresses section: [[pattern, off..., extra], ptrOffsets...]
uintptr_t ResolveAddress(const std::string& pattern, const std::vector<int64_t>& jumps);
// StructOffsets section: [pattern, off..., extra]
int64_t ResolveStructOffset(const std::string& pattern, const std::vector<int64_t>& jumps);
// Classic multi-level pointer: deref after every add except the last.
std::optional<uintptr_t> FollowPointerChain(uintptr_t base, const std::vector<int64_t>& offsets);

// A resolved-once descriptor. "Resolved" mirrors the original {bool resolved; int64 value}
// globals that StructWithDynamicOffsetsNew/PointerDescriptors.h warn about.
struct Descriptor {
    bool Resolved = false;
    uintptr_t Value = 0;
};

} // namespace TekkenOverlayCommon::DataAccess
