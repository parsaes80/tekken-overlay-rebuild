#pragma once
#include <string>

// Directory layout next to the DLL (the original searches for the "assets" folder and
// fails with "Failed to find assets folder." when it is missing).
namespace TekkenOverlayCommon::Paths {

void Initialize(void* dllModule);
const std::wstring& OverlayDirectory(); // folder containing Tekken8Overlay.dll
std::wstring Assets();                  // first "<dir>\Assets" walking up from OverlayDirectory
std::wstring Settings();                // <OverlayDirectory>\Tekken8OverlaySettings.yaml
std::string Narrow(const std::wstring& wide);

} // namespace TekkenOverlayCommon::Paths
