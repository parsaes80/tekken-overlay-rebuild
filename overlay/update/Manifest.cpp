#include "update/Manifest.h"
#include "update/PublicKey.h"

#include <windows.h>

#include <bcrypt.h>

#include <algorithm>
#include <cctype>
#include <charconv>
#include <cstring>
#include <set>

namespace overlay::update {

namespace {

constexpr std::string_view Header = "tekken-overlay-update 1";

template <size_t N>
bool ParseHex(std::string_view text, std::array<uint8_t, N>& out)
{
    if (text.size() != N * 2)
        return false;
    for (size_t i = 0; i < N; ++i) {
        const auto [end, ec] = std::from_chars(text.data() + i * 2, text.data() + i * 2 + 2, out[i], 16);
        if (ec != std::errc() || end != text.data() + i * 2 + 2 || !std::isxdigit(static_cast<unsigned char>(text[i * 2])))
            return false;
    }
    return true;
}

std::vector<std::string_view> Split(std::string_view text, char separator)
{
    std::vector<std::string_view> parts;
    size_t start = 0;
    for (size_t i = 0; i <= text.size(); ++i)
        if (i == text.size() || text[i] == separator) {
            parts.push_back(text.substr(start, i - start));
            start = i + 1;
        }
    return parts;
}

std::string Lower(std::string_view text)
{
    std::string result(text);
    std::transform(result.begin(), result.end(), result.begin(), [](unsigned char c) { return std::tolower(c); });
    return result;
}

bool ParseNumber(std::string_view text, uint64_t& value)
{
    const auto [end, ec] = std::from_chars(text.data(), text.data() + text.size(), value);
    return !text.empty() && ec == std::errc() && end == text.data() + text.size();
}

} // namespace

// tools/make_update.py reads the version back from the DLL by this prefix.
extern const char VersionMarker[] = "TekkenOverlayVersion:" OVERLAY_VERSION;

const char* CurrentVersion()
{
    return VersionMarker + 21;
}

bool IsSafeName(std::string_view name)
{
    if (name.empty() || name.size() > 100 || name == "." || name == "..")
        return false;
    return std::all_of(name.begin(), name.end(), [](unsigned char c) {
        return std::isalnum(c) || c == '.' || c == '_' || c == '-';
    });
}

bool IsSafePath(std::string_view path)
{
    if (path.size() > 200)
        return false;
    const auto parts = Split(path, '/');
    if (!std::all_of(parts.begin(), parts.end(), IsSafeName))
        return false;
    if (parts.size() == 1)
        return Lower(parts[0]) == "dwmapi.dll";
    return Lower(parts[0]) == "tekkenoverlay" && Lower(parts[1]) != "update" && Lower(parts[1]) != "update-previous";
}

bool IsValidVersion(std::string_view version)
{
    const auto parts = Split(version, '.');
    if (parts.size() > 4)
        return false;
    return std::all_of(parts.begin(), parts.end(), [](std::string_view part) {
        uint64_t value;
        return part.size() <= 9 && ParseNumber(part, value);
    });
}

int CompareVersions(std::string_view a, std::string_view b)
{
    const auto left = Split(a, '.'), right = Split(b, '.');
    for (size_t i = 0; i < std::max(left.size(), right.size()); ++i) {
        uint64_t x = 0, y = 0;
        if (i < left.size())
            ParseNumber(left[i], x);
        if (i < right.size())
            ParseNumber(right[i], y);
        if (x != y)
            return x < y ? -1 : 1;
    }
    return 0;
}

Sha256::Sha256()
{
    BCRYPT_ALG_HANDLE algorithm = nullptr;
    BCRYPT_HASH_HANDLE hash = nullptr;
    if (BCryptOpenAlgorithmProvider(&algorithm, BCRYPT_SHA256_ALGORITHM, nullptr, 0) == 0
        && BCryptCreateHash(algorithm, &hash, nullptr, 0, nullptr, 0, 0) == 0) {
        m_algorithm = algorithm;
        m_hash = hash;
    } else if (algorithm) {
        BCryptCloseAlgorithmProvider(algorithm, 0);
    }
}

Sha256::~Sha256()
{
    if (m_hash)
        BCryptDestroyHash(m_hash);
    if (m_algorithm)
        BCryptCloseAlgorithmProvider(m_algorithm, 0);
}

void Sha256::Update(const void* data, size_t size)
{
    const auto* bytes = static_cast<const uint8_t*>(data);
    while (m_hash && size > 0) {
        const ULONG chunk = static_cast<ULONG>(std::min<size_t>(size, 1u << 30));
        BCryptHashData(m_hash, const_cast<PUCHAR>(bytes), chunk, 0);
        bytes += chunk;
        size -= chunk;
    }
}

Digest Sha256::Finish()
{
    Digest digest {}; // all zero if BCrypt failed, which no published file hashes to
    if (m_hash)
        BCryptFinishHash(m_hash, digest.data(), static_cast<ULONG>(digest.size()), 0);
    return digest;
}

Digest HashBytes(std::string_view data)
{
    Sha256 hash;
    hash.Update(data.data(), data.size());
    return hash.Finish();
}

std::optional<Digest> HashFile(const std::wstring& path)
{
    const HANDLE file = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_DELETE, nullptr,
                                    OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, nullptr);
    if (file == INVALID_HANDLE_VALUE)
        return std::nullopt;
    Sha256 hash;
    std::vector<char> buffer(1 << 20);
    DWORD read = 0;
    bool ok = true;
    while ((ok = ReadFile(file, buffer.data(), static_cast<DWORD>(buffer.size()), &read, nullptr)) && read > 0)
        hash.Update(buffer.data(), read);
    CloseHandle(file);
    if (!ok)
        return std::nullopt;
    return hash.Finish();
}

bool VerifySignature(std::string_view message, const Signature& signature, const PublicKey& key)
{
    BCRYPT_ALG_HANDLE algorithm = nullptr;
    if (BCryptOpenAlgorithmProvider(&algorithm, BCRYPT_ECDSA_P256_ALGORITHM, nullptr, 0) != 0)
        return false;
    uint8_t blob[sizeof(BCRYPT_ECCKEY_BLOB) + 64];
    const BCRYPT_ECCKEY_BLOB header { BCRYPT_ECDSA_PUBLIC_P256_MAGIC, 32 };
    std::memcpy(blob, &header, sizeof header);
    std::memcpy(blob + sizeof header, key.data(), key.size());
    BCRYPT_KEY_HANDLE handle = nullptr;
    bool valid = false;
    if (BCryptImportKeyPair(algorithm, nullptr, BCRYPT_ECCPUBLIC_BLOB, &handle, blob, sizeof blob, 0) == 0) {
        Digest digest = HashBytes(message);
        valid = BCryptVerifySignature(handle, nullptr, digest.data(), static_cast<ULONG>(digest.size()),
                                      const_cast<PUCHAR>(signature.data()), static_cast<ULONG>(signature.size()), 0)
                == 0;
        BCryptDestroyKey(handle);
    }
    BCryptCloseAlgorithmProvider(algorithm, 0);
    return valid;
}

std::optional<Manifest> ParseManifest(std::string_view text, const PublicKey& key, std::string& error)
{
    constexpr std::string_view SignatureKey = "\nsignature ";
    const size_t at = text.rfind(SignatureKey);
    std::string_view signatureHex = at == std::string_view::npos ? std::string_view() : text.substr(at + SignatureKey.size());
    if (!signatureHex.empty() && signatureHex.back() == '\n')
        signatureHex.remove_suffix(1);
    Signature signature;
    if (at == std::string_view::npos || !ParseHex(signatureHex, signature)) {
        error = "update.txt has no signature";
        return std::nullopt;
    }
    const std::string_view signedPart = text.substr(0, at + 1);
    if (!VerifySignature(signedPart, signature, key)) {
        error = "update.txt is not signed by the overlay's release key";
        return std::nullopt;
    }

    auto lines = Split(signedPart.substr(0, signedPart.size() - 1), '\n');
    if (lines.empty() || lines[0] != Header) {
        error = "update.txt is in a format this version does not read; update manually";
        return std::nullopt;
    }
    Manifest manifest;
    std::set<std::string> paths, assets;
    for (size_t i = 1; i < lines.size(); ++i) {
        const auto fields = Split(lines[i], ' ');
        const auto bad = [&] {
            error = "update.txt line " + std::to_string(i + 1) + " is malformed";
            return std::nullopt;
        };
        if (fields[0] == "version") {
            if (fields.size() != 2 || !IsValidVersion(fields[1]) || !manifest.Version.empty())
                return bad();
            manifest.Version = fields[1];
        } else if (fields[0] == "tag") {
            if (fields.size() != 2 || !IsSafeName(fields[1]) || !manifest.Tag.empty())
                return bad();
            manifest.Tag = fields[1];
        } else if (fields[0] == "file") {
            File file;
            if (fields.size() != 5 || !IsSafePath(fields[1]) || !IsSafeName(fields[2]) || !ParseNumber(fields[3], file.Size)
                || file.Size > MaxFileSize || !ParseHex(fields[4], file.Sha256)
                || !paths.insert(Lower(fields[1])).second || !assets.insert(Lower(fields[2])).second)
                return bad();
            file.Path = fields[1];
            file.Asset = fields[2];
            manifest.Files.push_back(std::move(file));
        } // other keywords are for newer versions
    }
    if (manifest.Version.empty() || manifest.Tag.empty() || manifest.Files.empty() || manifest.Files.size() > 64) {
        error = "update.txt is incomplete";
        return std::nullopt;
    }
    return manifest;
}

} // namespace overlay::update
