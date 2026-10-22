#include "View/Pages.h"

#include "View/Widgets.h"

namespace Tekken8Overlay::View {

using TekkenOverlayCommon::View::BeginGroupPanel;
using TekkenOverlayCommon::View::EndGroupPanel;

void DrawDisplaySettingsPage(const Pages& p)
{
    BeginGroupPanel("Display Settings");
    BeginGroupPanel("FPS Unlocker");
    p.Fps->DrawSettings();
    p.Interpolation->DrawSettings();
    EndGroupPanel();
    BeginGroupPanel("FOV Changer", "Locks FOV to the specified value");
    p.Fov->DrawSettings();
    EndGroupPanel();
    BeginGroupPanel("Font Size", "Allows to change font size of Tekken Overlay UI");
    p.Font->DrawSettings();
    EndGroupPanel();
    p.Display->DrawSettings();
    EndGroupPanel();

    BeginGroupPanel("Performance Tweaks");
    p.Performance->DrawSettings();
    EndGroupPanel();
    p.Display->DrawCustomConfig();
    BeginGroupPanel("Engine Show Flags",
                    "Engine flags that allow to further control different engine rendering features.\nChoose Unlit "
                    "Mode and disable all checkboxes, except for Static and Skeletal Meshes for best performance.");
    p.EngineFlags->DrawSettings();
    EndGroupPanel();
}

void DrawMiscPage(const Pages& p)
{
    BeginGroupPanel("Network Lag",
                    "Allows user to lock input lag to any number at any connection.\nIntended usage:\n1. Play with "
                    "offline input lag at up to 200 ping.\n2. Increase input lag to 1 or 2 in offline games and at 5 "
                    "bar connections(0-100 ping)\nto better match input lag on PS5.");
    p.NetworkLag->DrawSettings();
    EndGroupPanel();
    BeginGroupPanel("Console", "Adds default UE console to Tekken.\nKey to open the console: ~");
    p.Console->DrawSettings();
    EndGroupPanel();
}

} // namespace Tekken8Overlay::View
