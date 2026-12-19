#include "update.h"

#include <windows.h>

#include <vector>

namespace {

// The overlay writes "ready" once every file is staged; it becomes "applying" while files move, so an
// interrupted install resumes at the next start instead of being half done.
struct Paths {
    explicit Paths(const std::wstring& game)
        : Game(game)
        , Staging(game + L"\\TekkenOverlay\\update")
        , Files(Staging + L"\\files")
        , Ready(Staging + L"\\ready")
        , Applying(Staging + L"\\applying")
        , Previous(game + L"\\TekkenOverlay\\update-previous")
    {
    }
    std::wstring Game, Staging, Files, Ready, Applying, Previous;
};

bool Exists(const std::wstring& path)
{
    return GetFileAttributesW(path.c_str()) != INVALID_FILE_ATTRIBUTES;
}

void CreateParentDirectories(const std::wstring& path)
{
    for (size_t slash = path.find(L'\\', 3); slash != std::wstring::npos; slash = path.find(L'\\', slash + 1))
        CreateDirectoryW(path.substr(0, slash).c_str(), nullptr);
}

// Paths of every file under root, relative to it.
void ListFiles(const std::wstring& root, const std::wstring& relative, std::vector<std::wstring>& files)
{
    WIN32_FIND_DATAW entry;
    const HANDLE find = FindFirstFileW((root + relative + L"\\*").c_str(), &entry);
    if (find == INVALID_HANDLE_VALUE)
        return;
    do {
        const std::wstring name = entry.cFileName;
        if (name == L"." || name == L"..")
            continue;
        if (entry.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
            ListFiles(root, relative + L"\\" + name, files);
        else
            files.push_back(relative + L"\\" + name);
    } while (FindNextFileW(find, &entry));
    FindClose(find);
}

// True if nothing is left.
bool RemoveTree(const std::wstring& path)
{
    WIN32_FIND_DATAW entry;
    const HANDLE find = FindFirstFileW((path + L"\\*").c_str(), &entry);
    if (find != INVALID_HANDLE_VALUE) {
        do {
            const std::wstring name = entry.cFileName, child = path + L"\\" + name;
            if (name == L"." || name == L"..")
                continue;
            if (entry.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
                RemoveTree(child);
            else
                DeleteFileW(child.c_str());
        } while (FindNextFileW(find, &entry));
        FindClose(find);
    }
    RemoveDirectoryW(path.c_str());
    return !Exists(path);
}

std::string ReadVersion(const std::wstring& path)
{
    char text[64] {};
    DWORD read = 0;
    const HANDLE file = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
    if (file != INVALID_HANDLE_VALUE) {
        ReadFile(file, text, sizeof text - 1, &read, nullptr);
        CloseHandle(file);
    }
    std::string version(text, read);
    while (!version.empty() && (version.back() == '\n' || version.back() == '\r'))
        version.pop_back();
    return version;
}

void WriteFailedNote(const std::wstring& game, const std::string& version)
{
    const HANDLE file = CreateFileW((game + L"\\TekkenOverlay\\update-failed.txt").c_str(), GENERIC_WRITE, 0, nullptr,
                                    CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE)
        return;
    DWORD written;
    WriteFile(file, version.data(), static_cast<DWORD>(version.size()), &written, nullptr);
    CloseHandle(file);
}

void Restore(const Paths& paths)
{
    std::vector<std::wstring> files;
    ListFiles(paths.Previous, L"", files);
    for (const std::wstring& file : files)
        if (!MoveFileExW((paths.Previous + file).c_str(), (paths.Game + file).c_str(), MOVEFILE_REPLACE_EXISTING))
            Log("update: could not restore %ls (error %lu)", file.c_str(), GetLastError());
    RemoveTree(paths.Previous);
}

} // namespace

bool IsUpdateStaged(const std::wstring& game)
{
    const Paths paths(game);
    return Exists(paths.Ready) || Exists(paths.Applying);
}

std::optional<std::string> InstallStagedUpdate(const std::wstring& game)
{
    const Paths paths(game);
    if (Exists(paths.Ready)) {
        if (!RemoveTree(paths.Previous)) {
            Log("update: could not clear %ls; not installing this time", paths.Previous.c_str());
            return std::nullopt;
        }
        if (!MoveFileExW(paths.Ready.c_str(), paths.Applying.c_str(), MOVEFILE_REPLACE_EXISTING))
            return std::nullopt;
    } else if (!Exists(paths.Applying)) {
        return std::nullopt;
    } else {
        Log("update: resuming an interrupted install");
    }
    const std::string version = ReadVersion(paths.Applying);
    Log("update: installing %s", version.c_str());

    std::vector<std::wstring> files;
    ListFiles(paths.Files, L"", files);
    for (const std::wstring& file : files) {
        const std::wstring target = paths.Game + file, backup = paths.Previous + file;
        CreateParentDirectories(target);
        CreateParentDirectories(backup);
        // A loaded DLL (this proxy) can be renamed, just not overwritten or deleted.
        const bool moved = (!Exists(target) || MoveFileExW(target.c_str(), backup.c_str(), MOVEFILE_REPLACE_EXISTING))
                           && MoveFileExW((paths.Files + file).c_str(), target.c_str(), 0);
        if (!moved) {
            Log("update: could not replace %ls (error %lu); undoing", file.c_str(), GetLastError());
            Restore(paths);
            RemoveTree(paths.Staging);
            WriteFailedNote(game, version);
            return std::nullopt;
        }
        Log("update: replaced %ls", file.c_str());
    }
    RemoveTree(paths.Staging);
    return version;
}

void RestorePreviousVersion(const std::wstring& game, const std::string& version)
{
    Restore(Paths(game));
    WriteFailedNote(game, version);
}
