#include "DataAccess/Memory.h"

#include <yaml-cpp/yaml.h>

#include <filesystem>
#include <fstream>
#include <sstream>

#include "Common/Log.h"
#include "Common/Paths.h"

namespace TekkenOverlayCommon::DataAccess {

ModuleRange GetMainModule()
{
    auto base = reinterpret_cast<uintptr_t>(GetModuleHandleA(nullptr));
    auto dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
    auto nt = reinterpret_cast<const IMAGE_NT_HEADERS64*>(base + dos->e_lfanew);
    return { base, nt->OptionalHeader.SizeOfImage };
}

uint32_t GetMainModuleTimeDateStamp()
{
    auto base = reinterpret_cast<uintptr_t>(GetModuleHandleA(nullptr));
    auto dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
    return reinterpret_cast<const IMAGE_NT_HEADERS64*>(base + dos->e_lfanew)->FileHeader.TimeDateStamp;
}

bool IsReadable(const void* address, size_t size)
{
    if (!address)
        return false;
    MEMORY_BASIC_INFORMATION mbi;
    auto p = reinterpret_cast<uintptr_t>(address);
    const uintptr_t end = p + (size ? size : 1);
    while (p < end) {
        if (!VirtualQuery(reinterpret_cast<void*>(p), &mbi, sizeof(mbi)) || mbi.State != MEM_COMMIT
            || (mbi.Protect & (PAGE_NOACCESS | PAGE_GUARD)))
            return false;
        p = reinterpret_cast<uintptr_t>(mbi.BaseAddress) + mbi.RegionSize;
    }
    return true;
}

namespace {

struct CompiledPattern {
    std::vector<int> bytes; // -1 = wildcard
};

// 0x18010c450 / 0x180116570 / 0x180116a40
CompiledPattern Compile(const std::string& pattern)
{
    CompiledPattern compiled;
    std::istringstream stream(pattern);
    std::string token;
    while (stream >> token) {
        if (token == "??") {
            compiled.bytes.push_back(-1);
            continue;
        }
        if (token.size() > 2)
            throw std::invalid_argument("Pattern member: " + token + " has more than 2 characters in it.");
        compiled.bytes.push_back(std::stoi(token, nullptr, 16));
    }
    return compiled;
}

// Boyer-Moore-Horspool with wildcards (0x18010b280): the shift table only considers
// bytes after the last wildcard so a wildcard never causes a skip past a valid match.
void SearchRegion(const uint8_t* begin, size_t size, const CompiledPattern& p, std::vector<uintptr_t>& hits)
{
    const size_t n = p.bytes.size();
    if (!n || size < n)
        return;

    size_t lastWildcard = 0;
    bool hasWildcard = false;
    for (size_t i = 0; i < n; ++i)
        if (p.bytes[i] < 0) {
            lastWildcard = i;
            hasWildcard = true;
        }
    const size_t maxShift = hasWildcard ? (n - 1 - lastWildcard ? n - 1 - lastWildcard : 1) : n;

    size_t shift[256];
    for (size_t& s : shift)
        s = maxShift;
    for (size_t i = hasWildcard ? lastWildcard + 1 : 0; i + 1 < n; ++i)
        shift[p.bytes[i]] = n - 1 - i;

    for (size_t pos = 0; pos + n <= size;) {
        size_t i = n;
        while (i > 0 && (p.bytes[i - 1] < 0 || p.bytes[i - 1] == begin[pos + i - 1]))
            --i;
        if (i == 0)
            hits.push_back(reinterpret_cast<uintptr_t>(begin + pos));
        size_t s = shift[begin[pos + n - 1]];
        pos += s ? s : 1;
    }
}

} // namespace

std::vector<uintptr_t> ScanModule(const ModuleRange& module, const std::string& pattern)
{
    const CompiledPattern compiled = Compile(pattern);
    std::vector<uintptr_t> hits;

    const uintptr_t end = module.Base + module.Size;
    MEMORY_BASIC_INFORMATION mbi;
    for (uintptr_t p = module.Base; p < end && VirtualQuery(reinterpret_cast<void*>(p), &mbi, sizeof(mbi));
         p = reinterpret_cast<uintptr_t>(mbi.BaseAddress) + mbi.RegionSize) {
        if (mbi.State != MEM_COMMIT || (mbi.Protect & (PAGE_NOACCESS | PAGE_GUARD)))
            continue;
        uintptr_t lo = std::max(reinterpret_cast<uintptr_t>(mbi.BaseAddress), module.Base);
        uintptr_t hi = std::min(reinterpret_cast<uintptr_t>(mbi.BaseAddress) + mbi.RegionSize, end);
        SearchRegion(reinterpret_cast<const uint8_t*>(lo), hi - lo, compiled, hits);
    }
    return hits;
}

uintptr_t FindUniquePattern(const ModuleRange& module, const std::string& pattern)
{
    std::vector<uintptr_t> hits = ScanModule(module, pattern);
    if (hits.empty())
        throw ScanMemoryError("Couldn't find byte pattern", pattern);
    if (hits.size() > 1)
        throw ScanMemoryError("Found more than 1 address for pattern", pattern);
    return hits.front();
}

BytePatternsCache& BytePatternsCache::Instance()
{
    static BytePatternsCache instance;
    return instance;
}

BytePatternsCache::BytePatternsCache()
    : m_path(Paths::Assets() + L"\\PatternsCache.yaml"), m_timestamp(GetMainModuleTimeDateStamp())
{
    std::ifstream file{ std::filesystem::path(m_path) };
    std::stringstream contents;
    contents << file.rdbuf();
    m_fileContents = contents.str();

    try {
        YAML::Node root = YAML::Load(m_fileContents);
        if (YAML::Node section = root[std::to_string(m_timestamp)])
            for (const auto& entry : section)
                m_entries[entry.first.as<std::string>()] = entry.second.as<uint64_t>();
    } catch (const std::exception& e) {
        LOG_F(WARNING, "Failed to parse PatternsCache.yaml: %s", e.what());
    }
}

std::optional<uint64_t> BytePatternsCache::Find(const std::string& pattern) const
{
    auto it = m_entries.find(pattern);
    if (it == m_entries.end())
        return std::nullopt;
    return it->second;
}

void BytePatternsCache::Store(const std::string& pattern, uint64_t rva)
{
    m_entries[pattern] = rva;
}

// Rewrites the file, keeping the sections of other game builds.
void BytePatternsCache::Save()
{
    YAML::Node root;
    try {
        root = YAML::Load(m_fileContents);
    } catch (...) {
    }
    if (!root.IsMap())
        root = YAML::Node(YAML::NodeType::Map);

    YAML::Node section = root[std::to_string(m_timestamp)];
    for (const auto& [pattern, rva] : m_entries)
        section[pattern] = rva;

    YAML::Emitter out;
    out << root;
    std::ofstream(std::filesystem::path(m_path), std::ios::trunc) << out.c_str();
    m_fileContents = out.c_str();
}

uintptr_t ResolvePattern(const std::string& pattern)
{
    const ModuleRange module = GetMainModule();
    BytePatternsCache& cache = BytePatternsCache::Instance();

    uintptr_t match;
    if (auto rva = cache.Find(pattern))
        match = module.Base + *rva;
    else
        match = FindUniquePattern(module, pattern);

    cache.Store(pattern, match - module.Base);
    return match;
}

uintptr_t ResolveAddress(const std::string& pattern, const std::vector<int64_t>& jumps)
{
    uintptr_t p = ResolvePattern(pattern);
    if (jumps.empty())
        return p;
    for (size_t i = 0; i + 1 < jumps.size(); ++i) {
        auto rel = SafeRead<int32_t>(p + jumps[i]);
        if (!rel)
            throw ScanMemoryError("Won't be able to read address", pattern);
        p = p + jumps[i] + 4 + *rel;
    }
    return p + jumps.back();
}

int64_t ResolveStructOffset(const std::string& pattern, const std::vector<int64_t>& jumps)
{
    int64_t v = static_cast<int64_t>(ResolvePattern(pattern));
    if (jumps.empty())
        return v;
    for (size_t i = 0; i + 1 < jumps.size(); ++i) {
        auto disp = SafeRead<int32_t>(static_cast<uintptr_t>(v + jumps[i]));
        if (!disp)
            return 0;
        v = *disp;
    }
    return v + jumps.back();
}

std::optional<uintptr_t> FollowPointerChain(uintptr_t base, const std::vector<int64_t>& offsets)
{
    uintptr_t address = base;
    for (size_t i = 0; i + 1 < offsets.size(); ++i) {
        auto next = SafeRead<uintptr_t>(address + offsets[i]);
        if (!next || !*next)
            return std::nullopt;
        address = *next;
    }
    return offsets.empty() ? address : address + offsets.back();
}

} // namespace TekkenOverlayCommon::DataAccess
