// Updater: manifest parsing and signatures (against tools/make_update.py output), version and path rules,
// and update::Client checking and staging downloads in a temporary game folder with a fake HTTP layer.

#include <windows.h>

#include <bcrypt.h>

#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <map>

#include "update/Client.h"
#include "update/Manifest.h"
#include "update/PublicKey.h"

using namespace overlay::update;
namespace fs = std::filesystem;

static int g_failures = 0;

static void Check(bool ok, const char* what)
{
    std::printf("%s %s\n", ok ? "PASS" : "FAIL", what);
    g_failures += !ok;
}

// Made by `make_update.py keygen` and `sign` with a throwaway key; only this test uses it.
static constexpr PublicKey TestKey {
    0x16, 0x7c, 0x05, 0x0e, 0x70, 0x9e, 0x2e, 0x3a, 0xae, 0x81, 0x89, 0xdc, 0x6f, 0x69, 0x00, 0xda,
    0xe9, 0xbf, 0x91, 0xcf, 0x70, 0xb9, 0x42, 0xae, 0x8d, 0x70, 0x5c, 0xfa, 0x8b, 0x16, 0x7f, 0xdb,
    0xd3, 0x64, 0xfa, 0x6e, 0xcc, 0xc5, 0xba, 0x8e, 0x07, 0x08, 0xa6, 0x1e, 0x7f, 0x7c, 0x9e, 0x3b,
    0x99, 0x83, 0x8f, 0x26, 0xaa, 0x95, 0x10, 0x50, 0x86, 0xa7, 0x44, 0x0b, 0x59, 0xef, 0x55, 0x5f
};
static const std::string Golden =
    "tekken-overlay-update 1\n"
    "version 1.3\n"
    "tag v1.3\n"
    "file TekkenOverlay/Tekken8Overlay.dll Tekken8Overlay.dll 40 5482d56f2a74e458ba70cc9ae2908b1aa58ff6f6925ecb86f97fef1d68f9b36d\n"
    "file dwmapi.dll dwmapi.dll 9 17e7f713d5d7c367093d28439555d44d2b7d538efdde73ee8de63bbbb6d319ea\n"
    "signature b43a7503cfb9b9027ee0b24e6c499a7bb96ad929ca1801d94e4499c4023bf2299d3e0747b57199012b0f8549f666c5a34cf70402e7603627d9f2d1c748c5ac34\n";
static const std::string NewOverlay("MZ overlay TekkenOverlayVersion:1.3\0 end", 40);
static const std::string NewProxy = "proxy-new";

// Signs with a key made here, for manifests the golden one cannot cover.
struct Signer {
    BCRYPT_ALG_HANDLE Algorithm = nullptr;
    BCRYPT_KEY_HANDLE Key = nullptr;
    PublicKey Public {};
    bool Ok = false;

    Signer()
    {
        uint8_t blob[sizeof(BCRYPT_ECCKEY_BLOB) + 64];
        ULONG size = 0;
        Ok = BCryptOpenAlgorithmProvider(&Algorithm, BCRYPT_ECDSA_P256_ALGORITHM, nullptr, 0) == 0
             && BCryptGenerateKeyPair(Algorithm, &Key, 256, 0) == 0 && BCryptFinalizeKeyPair(Key, 0) == 0
             && BCryptExportKey(Key, nullptr, BCRYPT_ECCPUBLIC_BLOB, blob, sizeof blob, &size, 0) == 0;
        std::memcpy(Public.data(), blob + sizeof(BCRYPT_ECCKEY_BLOB), Public.size());
    }
    std::string Sign(const std::string& body) const
    {
        Digest digest = HashBytes(body);
        Signature signature {};
        ULONG size = 0;
        BCryptSignHash(Key, nullptr, digest.data(), 32, signature.data(), 64, &size, 0);
        std::string hex;
        char pair[3];
        for (uint8_t b : signature) {
            std::snprintf(pair, sizeof pair, "%02x", b);
            hex += pair;
        }
        return body + "signature " + hex + "\n";
    }
};

static void TestRules()
{
    Check(CompareVersions("1.2", "1.10") < 0 && CompareVersions("1.2", "1.2.0") == 0 && CompareVersions("2", "1.9.9") > 0,
          "versions compare numerically, missing parts are 0");
    Check(IsValidVersion("1") && IsValidVersion("1.2.3.4") && !IsValidVersion("") && !IsValidVersion("1..2")
              && !IsValidVersion("1.2.3.4.5") && !IsValidVersion("v1") && !IsValidVersion("1.-2") && !IsValidVersion("1.2 "),
          "version syntax");
    Check(IsSafePath("dwmapi.dll") && IsSafePath("TekkenOverlay/Tekken8Overlay.dll") && IsSafePath("TekkenOverlay/sub/a.dll"),
          "release paths are allowed");
    const char* unsafe[] = { "../dwmapi.dll", "TekkenOverlay/../dwmapi.dll", "/dwmapi.dll", "C:/x.dll", "TekkenOverlay",
                             "TekkenOverlay/update/x.dll", "tekkenoverlay/Update-Previous/x.dll", "other.dll",
                             "TekkenOverlay\\x.dll", "TekkenOverlay/a b.dll", "TekkenOverlay//x.dll", "TekkenOverlay/." };
    bool rejected = true;
    for (const char* path : unsafe)
        rejected &= !IsSafePath(path);
    Check(rejected, "paths outside the overlay's files are refused");
    Check(CurrentVersion() == std::string(OVERLAY_VERSION) && IsValidVersion(CurrentVersion()), "the build's version is valid");
}

static void TestManifest()
{
    std::string error;
    const auto manifest = ParseManifest(Golden, TestKey, error);
    Check(manifest && manifest->Version == "1.3" && manifest->Tag == "v1.3" && manifest->Files.size() == 2,
          "make_update.py's manifest parses and verifies");
    Check(manifest && manifest->Files[0].Path == "TekkenOverlay/Tekken8Overlay.dll" && manifest->Files[0].Size == 40
              && manifest->Files[0].Sha256 == HashBytes(NewOverlay) && manifest->Files[1].Sha256 == HashBytes(NewProxy),
          "file entries match the published files");

    std::string tampered = Golden;
    tampered.replace(tampered.find("1.3"), 3, "1.4");
    Check(!ParseManifest(tampered, TestKey, error) && error.find("not signed") != std::string::npos, "a changed byte is refused");
    Check(!ParseManifest(Golden, ReleaseKey, error), "another key's signature is refused");
    Check(!ParseManifest(Golden.substr(0, Golden.find("signature")), TestKey, error), "an unsigned manifest is refused");
    std::string flipped = Golden;
    flipped[flipped.size() - 2] = flipped[flipped.size() - 2] == '0' ? '1' : '0';
    Check(!ParseManifest(flipped, TestKey, error), "a changed signature is refused");

    const Signer signer;
    Check(signer.Ok, "BCrypt makes a P-256 key (for the tests below)");
    const std::string head = "tekken-overlay-update 1\nversion 2.0\ntag v2.0\n";
    const std::string file = "file dwmapi.dll dwmapi.dll 9 " + std::string(64, 'a') + "\n";
    Check(ParseManifest(signer.Sign(head + file + "notes later versions may add lines\n"), signer.Public, error).has_value(),
          "unknown lines are skipped");
    const std::string bad[] = {
        head + "file ../dwmapi.dll dwmapi.dll 9 " + std::string(64, 'a') + "\n",
        head + "file dwmapi.dll dw/mapi.dll 9 " + std::string(64, 'a') + "\n",
        head + "file dwmapi.dll dwmapi.dll 9 " + std::string(63, 'a') + "\n",
        head + "file dwmapi.dll dwmapi.dll 999999999999 " + std::string(64, 'a') + "\n",
        head + file + "file DWMAPI.dll other.dll 9 " + std::string(64, 'a') + "\n",
        head,
        "tekken-overlay-update 2\nversion 2.0\ntag v2.0\n" + file,
        "tekken-overlay-update 1\nversion 2.0x\ntag v2.0\n" + file,
        "tekken-overlay-update 1\r\nversion 2.0\ntag v2.0\n" + file,
    };
    bool refused = true;
    for (const std::string& body : bad)
        refused &= !ParseManifest(signer.Sign(body), signer.Public, error);
    Check(refused, "signed but malformed manifests are refused (paths, names, hashes, sizes, duplicates, format)");
}

struct FakeServer {
    std::map<std::string, std::string> Files;
    std::vector<std::string> Requests;

    Fetch AsFetch()
    {
        return [this](const std::string& url, const Sink& sink, std::string& error) {
            Requests.push_back(url);
            const auto it = Files.find(url);
            if (it == Files.end())
                return FetchResult::NotFound;
            for (size_t at = 0; at < it->second.size(); at += 7) // small pieces, like a network
                if (!sink(it->second.data() + at, std::min<size_t>(7, it->second.size() - at)))
                    return FetchResult::Failed;
            (void)error;
            return FetchResult::Ok;
        };
    }
};

static std::string ReadFile(const fs::path& path)
{
    std::ifstream file(path, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(file), {});
}

static void WriteFile(const fs::path& path, const std::string& data)
{
    fs::create_directories(path.parent_path());
    std::ofstream(path, std::ios::binary) << data;
}

static void TestClient()
{
    const fs::path game = fs::temp_directory_path() / ("update_test." + std::to_string(GetCurrentProcessId()));
    fs::remove_all(game);
    WriteFile(game / "dwmapi.dll", NewProxy); // already current: must not be downloaded
    WriteFile(game / "TekkenOverlay" / "Tekken8Overlay.dll", "old overlay");
    const std::string base = "https://example.invalid/releases";
    FakeServer server;
    server.Files[base + "/latest/download/update.txt"] = Golden;
    server.Files[base + "/download/v1.3/Tekken8Overlay.dll"] = NewOverlay;
    server.Files[base + "/download/v1.3/dwmapi.dll"] = NewProxy;
    const auto client = [&](const char* version) { return Client(game.wstring(), version, base, TestKey, server.AsFetch()); };

    CheckResult result = client("1.2").Check();
    Check(result.Kind == CheckResult::Available && result.Release.Version == "1.3", "a newer release is offered");
    Check(client("1.3").Check().Kind == CheckResult::UpToDate && client("1.10").Check().Kind == CheckResult::UpToDate,
          "the same or an older release is not offered");
    Check(Client(game.wstring(), "1.2", base, ReleaseKey, server.AsFetch()).Check().Kind == CheckResult::Failed,
          "a manifest with the wrong signature fails the check");
    Check(Client(game.wstring(), "1.2", base + "/none", TestKey, server.AsFetch()).Check().Kind == CheckResult::NoUpdateInfo,
          "a release without update.txt is reported as such");

    server.Requests.clear();
    std::string error;
    uint64_t lastDone = 0, lastTotal = 0;
    const bool downloaded = client("1.2").Download(result.Release, [&](uint64_t done, uint64_t total) {
        lastDone = done;
        lastTotal = total;
        return true;
    }, error);
    Check(downloaded && error.empty(), "the update downloads");
    Check(server.Requests.size() == 1 && server.Requests[0] == base + "/download/v1.3/Tekken8Overlay.dll",
          "only files that differ are downloaded, from the release's tag");
    Check(lastDone == 40 && lastTotal == 40, "progress counts the bytes to download");
    const fs::path staging = game / "TekkenOverlay" / "update";
    Check(ReadFile(staging / "files" / "TekkenOverlay" / "Tekken8Overlay.dll") == NewOverlay
              && !fs::exists(staging / "files" / "dwmapi.dll"),
          "the new file is staged under update\\files");
    Check(client("1.2").StagedVersion() == "1.3" && ReadFile(game / "TekkenOverlay" / "Tekken8Overlay.dll") == "old overlay",
          "the update is marked ready and nothing installed is touched");

    server.Files[base + "/download/v1.3/Tekken8Overlay.dll"] = std::string(40, 'x');
    Check(!client("1.2").Download(result.Release, nullptr, error) && !fs::exists(staging),
          "a file that does not match update.txt is thrown away");
    server.Files[base + "/download/v1.3/Tekken8Overlay.dll"] = NewOverlay + "more";
    Check(!client("1.2").Download(result.Release, nullptr, error) && !fs::exists(staging), "a file that is too long is refused");
    server.Files.erase(base + "/download/v1.3/Tekken8Overlay.dll");
    Check(!client("1.2").Download(result.Release, nullptr, error) && error.find("missing") != std::string::npos,
          "a missing asset is reported");
    server.Files[base + "/download/v1.3/Tekken8Overlay.dll"] = NewOverlay;
    Check(!client("1.2").Download(result.Release, [](uint64_t, uint64_t) { return false; }, error) && error == "cancelled"
              && !fs::exists(staging),
          "cancelling stops the download and clears it");

    WriteFile(game / "TekkenOverlay" / "Tekken8Overlay.dll", NewOverlay);
    Check(!client("1.2").Download(result.Release, nullptr, error) && error.find("already installed") != std::string::npos,
          "nothing is staged when every file is already current");

    WriteFile(game / "TekkenOverlay" / "Tekken8Overlay.dll", "old overlay");
    Check(client("1.2").Download(result.Release, nullptr, error), "downloading again replaces an earlier staging");
    client("1.2").DiscardStaged();
    Check(!fs::exists(staging) && !client("1.2").StagedVersion(), "a staged update can be discarded");

    WriteFile(game / "TekkenOverlay" / "update-failed.txt", "1.3\n");
    Check(client("1.2").TakeFailedVersion() == "1.3" && !fs::exists(game / "TekkenOverlay" / "update-failed.txt"),
          "the proxy's failure note is read once");
    fs::remove_all(game);
}

int main()
{
    TestRules();
    TestManifest();
    TestClient();
    std::puts(g_failures ? "SOME TESTS FAILED" : "ALL TESTS PASSED");
    return g_failures ? 1 : 0;
}
