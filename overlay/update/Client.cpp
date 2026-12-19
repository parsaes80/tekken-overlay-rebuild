#include "update/Client.h"

#include "core/Paths.h"

#include <windows.h>

#include <filesystem>
#include <fstream>

namespace overlay::update {

namespace fs = std::filesystem;

namespace {

constexpr size_t MaxManifestSize = 64 * 1024;

std::wstring Widen(const std::string& text)
{
    std::wstring result(text.size(), L'\0');
    result.resize(MultiByteToWideChar(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), result.data(),
                                      static_cast<int>(result.size())));
    return result;
}

std::wstring Native(const std::wstring& directory, const std::string& path)
{
    std::wstring result = directory + L"\\" + Widen(path);
    for (wchar_t& c : result)
        if (c == L'/')
            c = L'\\';
    return result;
}

std::optional<std::string> ReadSmallFile(const std::wstring& path)
{
    std::ifstream file { fs::path(path), std::ios::binary };
    if (!file)
        return std::nullopt;
    std::string text(256, '\0');
    file.read(text.data(), static_cast<std::streamsize>(text.size()));
    text.resize(static_cast<size_t>(file.gcount()));
    while (!text.empty() && (text.back() == '\n' || text.back() == '\r'))
        text.pop_back();
    return text;
}

} // namespace

Client::Client(std::wstring gameDirectory, std::string currentVersion, std::string releasesUrl, PublicKey key, Fetch fetch)
    : m_game(std::move(gameDirectory))
    , m_staging(m_game + L"\\TekkenOverlay\\update")
    , m_currentVersion(std::move(currentVersion))
    , m_releasesUrl(std::move(releasesUrl))
    , m_key(key)
    , m_fetch(std::move(fetch))
{
}

CheckResult Client::Check() const
{
    CheckResult result;
    std::string text;
    const FetchResult fetched = m_fetch(m_releasesUrl + "/latest/download/update.txt", [&](const char* data, size_t size) {
        text.append(data, size);
        return text.size() <= MaxManifestSize;
    }, result.Error);
    if (fetched == FetchResult::NotFound) {
        result.Kind = CheckResult::NoUpdateInfo;
        return result;
    }
    if (fetched != FetchResult::Ok)
        return result;
    std::optional<Manifest> release = ParseManifest(text, m_key, result.Error);
    if (!release)
        return result;
    result.Kind = CompareVersions(release->Version, m_currentVersion) > 0 ? CheckResult::Available : CheckResult::UpToDate;
    result.Release = std::move(*release);
    return result;
}

bool Client::Download(const Manifest& release, const Progress& progress, std::string& error) const
{
    std::vector<const File*> needed;
    uint64_t total = 0;
    for (const File& file : release.Files)
        if (HashFile(Native(m_game, file.Path)) != file.Sha256) {
            needed.push_back(&file);
            total += file.Size;
        }
    if (needed.empty()) {
        error = "the files of version " + release.Version + " are already installed";
        return false;
    }

    std::error_code ec;
    fs::remove_all(fs::path(m_staging), ec);
    const std::wstring files = m_staging + L"\\files";
    uint64_t done = 0;
    for (const File* file : needed) {
        const fs::path target = Native(files, file->Path);
        fs::path partial = target;
        partial += L".part";
        fs::create_directories(target.parent_path(), ec);
        std::ofstream out(partial, std::ios::binary | std::ios::trunc);
        if (!out) {
            error = "cannot write " + Paths::Narrow(partial.wstring());
            return false;
        }
        Sha256 hash;
        uint64_t received = 0;
        bool cancelled = false;
        const FetchResult fetched = m_fetch(m_releasesUrl + "/download/" + release.Tag + "/" + file->Asset,
                                            [&](const char* data, size_t size) {
            received += size;
            if (received > file->Size)
                return false;
            hash.Update(data, size);
            out.write(data, static_cast<std::streamsize>(size));
            done += size;
            cancelled = progress && !progress(done, total);
            return out.good() && !cancelled;
        }, error);
        out.close();
        if (fetched != FetchResult::Ok || received != file->Size || hash.Finish() != file->Sha256 || !out) {
            if (cancelled)
                error = "cancelled";
            else if (fetched == FetchResult::NotFound)
                error = file->Asset + " is missing from release " + release.Tag;
            else if (fetched == FetchResult::Ok)
                error = file->Asset + " does not match update.txt";
            fs::remove_all(fs::path(m_staging), ec);
            return false;
        }
        fs::rename(partial, target, ec);
        if (ec) {
            error = "cannot rename " + Paths::Narrow(partial.wstring()) + ": " + ec.message();
            fs::remove_all(fs::path(m_staging), ec);
            return false;
        }
    }
    const fs::path ready = fs::path(m_staging) / L"ready";
    std::ofstream(fs::path(m_staging) / L"ready.part", std::ios::binary) << release.Version << '\n';
    fs::rename(fs::path(m_staging) / L"ready.part", ready, ec);
    if (ec) {
        error = "cannot mark the update ready: " + ec.message();
        return false;
    }
    return true;
}

std::optional<std::string> Client::StagedVersion() const
{
    return ReadSmallFile(m_staging + L"\\ready");
}

void Client::DiscardStaged() const
{
    std::error_code ec;
    fs::remove_all(fs::path(m_staging), ec);
}

std::optional<std::string> Client::TakeFailedVersion() const
{
    const std::wstring note = m_game + L"\\TekkenOverlay\\update-failed.txt";
    std::optional<std::string> version = ReadSmallFile(note);
    if (version)
        DeleteFileW(note.c_str());
    return version;
}

} // namespace overlay::update
