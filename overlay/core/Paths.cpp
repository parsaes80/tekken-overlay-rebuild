#include "core/Paths.h"

#include <windows.h>

namespace overlay::Paths {

static std::wstring g_directory;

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

std::wstring Settings()
{
    return g_directory + L"\\Tekken8OverlaySettings.yaml";
}

std::wstring PatternsCache()
{
    return g_directory + L"\\PatternsCache.yaml";
}

std::wstring FsrDll()
{
    return g_directory + L"\\amd_fidelityfx_upscaler_dx12.dll";
}

std::wstring Font()
{
    return g_directory + L"\\ui.ttf";
}

std::string Narrow(const std::wstring& wide)
{
    int size = WideCharToMultiByte(CP_UTF8, 0, wide.c_str(), static_cast<int>(wide.size()), nullptr, 0, nullptr, nullptr);
    std::string result(size, '\0');
    WideCharToMultiByte(CP_UTF8, 0, wide.c_str(), static_cast<int>(wide.size()), result.data(), size, nullptr, nullptr);
    return result;
}

} // namespace overlay::Paths
