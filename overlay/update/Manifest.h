#pragma once
// update.txt, the signed list of files published with each release (written by tools/make_update.py):
//   tekken-overlay-update 1
//   version 1.2
//   tag v1.2
//   file <path in the game folder> <release asset> <size> <sha-256>
//   signature <ECDSA P-256 over SHA-256 of every byte above, r and s in hex>

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace overlay::update {

using Digest = std::array<uint8_t, 32>;
using PublicKey = std::array<uint8_t, 64>; // P-256 X then Y, big-endian
using Signature = std::array<uint8_t, 64>; // r then s, big-endian

constexpr uint64_t MaxFileSize = 256ull << 20;

struct File {
    std::string Path; // '/'-separated, relative to the game folder
    std::string Asset;
    uint64_t Size = 0;
    Digest Sha256 {};
};

struct Manifest {
    std::string Version;
    std::string Tag;
    std::vector<File> Files;
};

// Only returns a manifest whose signature verifies with key and whose every field is well formed.
std::optional<Manifest> ParseManifest(std::string_view text, const PublicKey& key, std::string& error);

bool VerifySignature(std::string_view message, const Signature& signature, const PublicKey& key);

bool IsValidVersion(std::string_view version); // 1 to 4 dot-separated numbers
// Both must be valid; negative, zero or positive like strcmp.
int CompareVersions(std::string_view a, std::string_view b);
bool IsSafeName(std::string_view name); // tags and asset names
// dwmapi.dll or a file under TekkenOverlay/, outside the updater's own folders.
bool IsSafePath(std::string_view path);

class Sha256 {
public:
    Sha256();
    ~Sha256();
    Sha256(const Sha256&) = delete;
    Sha256& operator=(const Sha256&) = delete;
    void Update(const void* data, size_t size);
    Digest Finish();

private:
    void* m_algorithm = nullptr;
    void* m_hash = nullptr;
};

Digest HashBytes(std::string_view data);
std::optional<Digest> HashFile(const std::wstring& path); // nullopt if it cannot be read

} // namespace overlay::update
