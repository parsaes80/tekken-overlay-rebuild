#include "Common/Paths.h"

#include <windows.h>

#include <filesystem>

#include "Common/Log.h"

namespace TekkenOverlayCommon::Paths {

namespace {
std::wstring g_directory;
}

void Initialize(void* dllModule)
{
    wchar_t path[MAX_PATH];
    DWORD length = GetModuleFileNameW(static_cast<HMODULE>(dllModule), path, MAX_PATH);
    g_directory.assign(path, length);
    g_directory.resize(g_directory.find_last_of(L"\\/"));
}

const std::wstring& OverlayDirectory()
{
    return g_directory;
}

// FUN_18007f4a0: walk up from the DLL directory until a folder contains "Assets"
// (Windows paths are case-insensitive, so this finds "assets").
std::wstring Assets()
{
    std::filesystem::path directory(g_directory);
    while (directory != directory.root_path()) {
        std::filesystem::path candidate = directory / L"Assets";
        std::error_code error;
        if (std::filesystem::exists(candidate, error))
            return candidate.wstring();
        directory = directory.parent_path();
    }
    // None found: create one next to the DLL so the pattern cache can still be saved.
    const std::filesystem::path created = std::filesystem::path(g_directory) / L"assets";
    std::error_code error;
    std::filesystem::create_directories(created, error);
    if (error) {
        LOG_F(ERROR, "Failed to find or create the assets folder.");
        return L"";
    }
    LOG_F(WARNING, "No assets folder found; created %s", created.string().c_str());
    return created.wstring();
}

std::wstring Settings()
{
    return g_directory + L"\\Tekken8OverlaySettings.yaml";
}

std::string Narrow(const std::wstring& wide)
{
    int size = WideCharToMultiByte(CP_UTF8, 0, wide.c_str(), static_cast<int>(wide.size()), nullptr, 0, nullptr, nullptr);
    std::string result(size, '\0');
    WideCharToMultiByte(CP_UTF8, 0, wide.c_str(), static_cast<int>(wide.size()), result.data(), size, nullptr, nullptr);
    return result;
}

} // namespace TekkenOverlayCommon::Paths
