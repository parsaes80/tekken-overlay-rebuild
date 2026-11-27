# assets

Installed as `TekkenOverlay/assets/`. The overlay writes `PatternsCache.yaml` here (found game
addresses per game build) and works without anything else.

Optional: `fonts/ui.ttf` sets the font used by the "Font Size" option. Without it the overlay uses
Windows' Segoe UI (`C:\Windows\Fonts\segoeui.ttf`), or ImGui's built-in font when that is missing
(e.g. under Proton). No fonts are shipped here because Segoe UI is not redistributable.
