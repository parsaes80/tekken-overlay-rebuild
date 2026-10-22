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
    LOG_F(ERROR, "Failed to find assets folder.");
    return L"";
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
