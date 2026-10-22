#pragma once
// The two pages of the original Settings window (FinishInitializingOverlay lambda_5 / lambda_6).

#include "BusinessLayer/Mods.h"

namespace Tekken8Overlay::View {

struct Pages {
    BusinessLayer::FPSUnlocker* Fps;
    BusinessLayer::Interpolation* Interpolation;
    BusinessLayer::FOVChanger* Fov;
    BusinessLayer::DefaultFontChanger* Font;
    BusinessLayer::DisplaySettings* Display;
    BusinessLayer::PerformanceStages* Performance;
    BusinessLayer::EngineFlags* EngineFlags;
    BusinessLayer::NetworkLag* NetworkLag;
    BusinessLayer::AddConsoleMod* Console;
};

void DrawDisplaySettingsPage(const Pages& pages); // DisplaySettingsView 0x18006c8f0
void DrawMiscPage(const Pages& pages);            // MiscMenuView 0x1800581a0

} // namespace Tekken8Overlay::View
