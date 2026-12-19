#pragma once
// Finds and downloads updates. Files are staged in TekkenOverlay\update\files and marked complete with
// TekkenOverlay\update\ready; the dwmapi.dll proxy moves them into place at the next game start, before
// it loads the overlay (proxy/update.cpp), and writes TekkenOverlay\update-failed.txt if it had to undo one.

#include <cstdint>
#include <functional>
#include <optional>
#include <string>

#include "update/Manifest.h"

namespace overlay::update {

#ifdef OVERLAY_UPDATE_URL
inline constexpr const char* ReleasesUrl = OVERLAY_UPDATE_URL; // zig build -Dupdate-url, for testing
#else
inline constexpr const char* ReleasesUrl = "https://github.com/parsaes80/tekken-overlay-rebuild/releases";
#endif

enum class FetchResult { Ok, NotFound, Failed };
// Hands the body to sink in pieces; a false from sink stops the transfer as Failed.
using Sink = std::function<bool(const char* data, size_t size)>;
using Fetch = std::function<FetchResult(const std::string& url, const Sink& sink, std::string& error)>;
// Bytes done and in total; false cancels.
using Progress = std::function<bool(uint64_t done, uint64_t total)>;

struct CheckResult {
    enum Kind { UpToDate, Available, NoUpdateInfo, Failed } Kind = Failed;
    Manifest Release; // when Available
    std::string Error;
};

class Client {
public:
    Client(std::wstring gameDirectory, std::string currentVersion, std::string releasesUrl, PublicKey key, Fetch fetch);

    CheckResult Check() const;
    // Downloads the files that differ from the installed ones and marks the update ready.
    bool Download(const Manifest& release, const Progress& progress, std::string& error) const;
    std::optional<std::string> StagedVersion() const;
    void DiscardStaged() const;
    std::optional<std::string> TakeFailedVersion() const; // deletes the proxy's note

    const std::string& CurrentVersion() const { return m_currentVersion; }
    std::string ReleasePage(const std::string& tag) const { return m_releasesUrl + "/tag/" + tag; }

private:
    std::wstring m_game;
    std::wstring m_staging;
    std::string m_currentVersion;
    std::string m_releasesUrl;
    PublicKey m_key;
    Fetch m_fetch;
};

} // namespace overlay::update
