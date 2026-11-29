#pragma once
// Files next to Tekken8Overlay.dll.

#include <string>

namespace overlay::Paths {

void Initialize(void* dllModule);
const std::wstring& OverlayDirectory();
std::wstring Settings();
std::wstring PatternsCache();
std::wstring FsrDll(); // optional, supplied by the user
std::wstring Font(); // optional, supplied by the user
std::string Narrow(const std::wstring& wide);

} // namespace overlay::Paths
