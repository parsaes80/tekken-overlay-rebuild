#pragma once
// The two pages of the menu.

#include <functional>

#include "mods/Console.h"
#include "mods/FovChanger.h"
#include "mods/FpsUnlocker.h"
#include "mods/GraphicsSettings.h"
#include "mods/Interpolation.h"
#include "mods/MatchmakingRecovery.h"
#include "mods/MenuFont.h"
#include "mods/NetworkLag.h"
#include "mods/PerformanceTweaks.h"
#include "mods/ShowFlags.h"

namespace overlay {

struct Pages {
    FpsUnlocker* fpsUnlocker;
    Interpolation* interpolation;
    FovChanger* fovChanger;
    MenuFont* menuFont;
    GraphicsSettings* graphics;
    PerformanceTweaks* performance;
    ShowFlags* showFlags;
    NetworkLag* networkLag;
    Console* console;
    MatchmakingRecovery* matchmaking;
    std::function<void()> drawDiagnostics; // empty unless diagnostics are on
};

void DrawDisplaySettingsPage(const Pages& pages);
void DrawMiscPage(const Pages& pages);

} // namespace overlay
