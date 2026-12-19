#include "menu/Pages.h"

#include "menu/Widgets.h"

namespace overlay {

void DrawDisplaySettingsPage(const Pages& pages)
{
    BeginGroupPanel("Display Settings");
    BeginGroupPanel("FPS Unlocker");
    pages.fpsUnlocker->DrawSettings();
    pages.interpolation->DrawSettings();
    EndGroupPanel();
    BeginGroupPanel("FOV Changer", "Locks FOV to the specified value");
    pages.fovChanger->DrawSettings();
    EndGroupPanel();
    BeginGroupPanel("Font Size", "Allows to change font size of Tekken Overlay UI");
    pages.menuFont->DrawSettings();
    EndGroupPanel();
    pages.graphics->DrawSettings();
    pages.glassFix->DrawSettings();
    EndGroupPanel();

    BeginGroupPanel("Performance Tweaks");
    pages.performance->DrawSettings();
    EndGroupPanel();
    pages.graphics->DrawCustomConfig();
    BeginGroupPanel("Engine Show Flags",
                    "Engine flags that allow to further control different engine rendering features.\nChoose Unlit "
                    "Mode and disable all checkboxes, except for Static and Skeletal Meshes for best performance.");
    pages.showFlags->DrawSettings();
    EndGroupPanel();
}

void DrawMiscPage(const Pages& pages)
{
    BeginGroupPanel("Network Lag",
                    "Allows user to lock input lag to any number at any connection.\nIntended usage:\n1. Play with "
                    "offline input lag at up to 200 ping.\n2. Increase input lag to 1 or 2 in offline games and at 5 "
                    "bar connections(0-100 ping)\nto better match input lag on PS5.");
    pages.networkLag->DrawSettings();
    EndGroupPanel();
    BeginGroupPanel("Console", "Adds default UE console to Tekken.\nKey to open the console: ~");
    pages.console->DrawSettings();
    EndGroupPanel();
    if (pages.updater) {
        BeginGroupPanel("Updates", "Updates are downloaded from GitHub and installed the next time the game starts.");
        pages.updater->DrawSettings();
        EndGroupPanel();
    }
    if (pages.drawDiagnostics) {
        BeginGroupPanel("Diagnostics", "Shown while a file named fps-diag is in the TekkenOverlay folder.");
        pages.drawDiagnostics();
        EndGroupPanel();
    }
}

} // namespace overlay
