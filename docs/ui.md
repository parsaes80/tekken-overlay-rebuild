# UI of the original overlay (recovered 2026-10-17 with REA) and how the rebuild reproduces it

- Rebuild code: `overlay/src/View/{MainWindow,Widgets,Pages}.*` and each mod's `DrawSettings()` in
  `overlay/src/BusinessLayer/*.cpp`.
- Raw pseudocode: `docs/decompiled/<address>.c`.
- Helper scripts: `tools/re/ui_calls.py` (renames the ImGui calls) and `tools/re/decode_inline_strings.py`.
- Visual check without the game: `zig build preview` renders `zig-out/preview/preview-*.png` under Wine
  (`tests/ui_preview.cpp`, software rasteriser).

## 1. Main window `MainWindow::Draw` (0x18003ea70)
- `Begin("Settings", nullptr, 0)`: **no close button, no flags**. F1 toggles it via `GetAsyncKeyState(0x70) & 1`
  in the WndProc listener `0x18003e730`.
- First-use position and size: centred, `FontSize * (64, 36)`.
- Left: child "navigation" (width `FontSize*16`, border). The selected entry gets Header/HeaderHovered/
  HeaderActive = (0, 0.4, 0, 1) green.
- Splitter: `InvisibleButton("splitter", (8, h))`, dragged with MouseDelta.x.
- Right: child "details" (border).
- Below: Separator + `Button("Save")`, which emits the save signal → SaveAllSettings (0x18003e080).
- **Exactly two pages** are registered in FinishInitializingOverlay (0x18003bd80):
  - lambda_5 = **"Display Settings"**
  - lambda_6 = **"Misc"** (built from the immediate `0x6373694d`)
- There is no Credits page, no per-mod pages, and no Interpolation page.

## 2. Group panel = thedmd's ImGui "BeginGroupPanel" (ImGui issue #1496) + a title tooltip
`BeginGroupPanel(name, tooltip, size=(-1,0))` (0x180058480) and `EndGroupPanel()` (0x180058810):
- `BeginGroup`.
- `PushStyleVar(FramePadding, 0)`, `PushStyleVar(ItemSpacing, 0)`.
- `size.x < 0` → width = `GetContentRegionAvail().x`.
- Nested groups with `Dummy(frameH*0.5, 0)` indents, then `TextUnformatted(name)`.
- **If tooltip != null:** `SameLine(0, 4.0)` + `Text("(?)")`, with the hover tooltip wrapped at `FontSize*35`.
- Shrinks `ContentRegionRect`/`WorkRect`/`InnerRect.Max.x` by `frameH*0.5` and `Size.x` by `frameH`
  (window offsets 0x260/0x230/0x210/0x30); `PushItemWidth(max(0, CalcItemWidth() - frameH))`.
- The label rect is kept in a stack (0x18016e950..58).
- **End:**
  - Draws `AddRect(ImGuiCol_Border, rounding = frameH*0.125)` four times, clipped to the left, right, above
    and below the title, so the title sits in a gap in the border.
  - Restores the window rects.
  - `Dummy(0,0)`, `EndGroup`.
- Constants: 0.5 @0x180120838, 4.0 @0x18011fcfc, 35.0 @0x18012083c; "(?)" @0x180138d1e.
- Rebuild: `TekkenOverlayCommon::View::BeginGroupPanel/EndGroupPanel` in `View/Widgets.cpp`.

## 3. Common idioms (all views)
- **Help marker:** `SameLine(0,-1); Text("(?)"); if IsItemHovered: BeginTooltip; PushTextWrapPos(FontSize*35);
  TextUnformatted(tip); PopTextWrapPos; EndTooltip`.
  - The "(?)" is **normal-colour `Text`**, not `TextDisabled`.
  - Rebuild: `HelpMarker()` / `HelpText()`.
- **Disabled look:** `PushItemFlag(ImGuiItemFlags_Disabled=4, true)` + `PushStyleVar(Alpha, style.Alpha*0.5)`.
  - Used when a feature is unavailable or switched off.
  - Rebuild: `DisabledScope`.
- **Number inputs:** `InputInt(label, v, 0, 0)` (step 0 = **no +/- buttons**), except the font size, which uses
  `(1, 100)`. Widths come from `PushItemWidth(FontSize * N)`.
- **DropDownMenu** (`TekkenOverlayCommon::View::GUI::DropDownMenu`, draw 0x180079770):
  - Optional `Text(label)+SameLine`.
  - `PushID(this)`; `PushItemWidth(width)` if set; `BeginCombo(id, options[sel].name)`.
  - Each option is `Selectable(name, i==sel)`. If the option has a description: `SameLine` + "(?)" + tooltip
    **inside the open list**.
  - `EndCombo`, `PopID`, `PopItemWidth`. Selecting emits a signal with the option.
  - The option struct is 0x48 bytes `{int value; std::string name; std::string tooltip}`.
  - Width for the Display Settings dropdowns: global `0x180171878 = ImFont::FontSize * 16` (const 16 @0x180121870).

## 4. Identified ImGui 1.90.1 functions in the original DLL
| addr | function | addr | function |
|---|---|---|---|
| 1800b9f80 | Begin | 1800cee10 | Text |
| 1800cee00 | TextUnformatted | 1800d0760 | Checkbox |
| 1800c6050 | SameLine | 1800b1720 | IsItemHovered |
| 1800c6490 | BeginTooltip | 1800c66d0 / 1800bfaa0(thunk) | EndTooltip |
| 1800c4070 | GetFontSize | 1800c3ef0 / 1800c3f40 | Push/PopTextWrapPos |
| 1800c6180 / 1800c61e0 | Push/PopItemWidth | 1800a8490 | SetNextItemWidth |
| 1800a8940 | GetStyle | 1800a8e40 / 1800a90b0 | PushStyleVar(float / ImVec2) |
| 1800a9150 | PopStyleVar | 1800c3d80 / 1800c3e00 | Push/PopItemFlag |
| 1800da360 | InputInt | 1800da2d0 | InputFloat |
| 1800cfa40 | Button | 1800e5f20 | InputTextMultiline |
| 1800e02d0 | ColorEdit4 | 1800d1300 / 1800c6e10 | BeginCombo / EndCombo |
| 1800d1bf0 | Selectable | 1800c4820 / 1800c4a00 | PushID / PopID |
| 1800c6330 / 1800c5d70 | BeginGroup / EndGroup | 1800d0fb0 | Dummy |
| 1800c62b0 | GetFrameHeight | 1800c1120 | GetContentRegionAvail |
| 1800a9b60 | CalcTextSize | 1800c4040 | GetWindowDrawList |
| 1800b1e20 | GetMainViewport | 1800b1cd0 | GetForegroundDrawList |
| 18008b170 | ImDrawList::AddText(font,…) | 1800a1740 | ImFont::CalcTextSizeA |
| 18007d0c0 / 18007d3f0 | vdk signal connect / emit | `DAT_18018bc60` | GImGui |

## 5. Page "Display Settings" (DisplaySettingsView 0x18006c8f0, ctor 0x180069270 / options 0x180069d80)
```
BeginGroupPanel("Display Settings")
  BeginGroupPanel("FPS Unlocker")
     FPSUnlockerView 0x18007a890:
       [disabled if gateway unavailable] Checkbox("Enable custom FPS")
       [disabled if !enabled] PushItemWidth(FS*6) InputInt("##maxFPSInputInt",0,0) PopItemWidth; SameLine; Button("Set FPS")
     ModBaseView 0x18006ee10 (Interpolation): Checkbox("Enable Interpolation") + (?) "Enables interpolation of actors …"
  EndGroupPanel
  BeginGroupPanel("FOV Changer", tip="Locks FOV to the specified value")          ; tip global 0x180171818
     FOVChangerView 0x180021d60:
       Checkbox("Enabled")            ; label = tail of "IsEnabled" (0x180135e88)
       PushItemWidth(FS*4); [disabled if !enabled]
       Checkbox("Black bars fix") + (?) "Don't constraint aspect ratio to 16:9 and 21:9. …"
       Checkbox("Preserve Y FOV") + (?) "Preserves vertical FOV. …"
       InputFloat("FOV", 0,0,"%.3f")                       ; no (?)
       InputFloat("Camera Aspect Ratio", 0,0,"%.3f") + (?) "Set aspect ratio for the camera / Set to -1 to not apply it."
       PopItemWidth
  EndGroupPanel
  BeginGroupPanel("Font Size", tip="Allows to change font size of Tekken Overlay UI")   ; 0x180135706, tip 0x1801717f8
     DefaultFontChangerView 0x18006d8c0:
       Checkbox("Enabled")            ; label from a member (+0x28); assumed "Enabled"
       [disabled if !enabled] Text("Tekken Overlay UI Font Size") + (?) …
       PushItemWidth(FS*6) InputInt("##DefaultFontSizeInputInt", 1, 100) PopItemWidth; SameLine; PushID; Button("Apply"); PopID
  EndGroupPanel
  Checkbox("Credits OLED Fix") + (?) "Starts to shift credits colors, …"           ; tip 0x180171838
  Text("Global Illumination Quality"); DropDown(Low|Medium|High|Epic|Cinematic) + (?) tip 0x180171678
  Text("Reflection Quality");          DropDown(Low…Cinematic) + (?) tip 0x180171698
  Text("Global Illumination Method");  DropDown(None|Lumen|SSGI, per-option tips) + (?) tip 0x1801716b8
  Text("Reflection Method");           DropDown(None|Lumen|SSR, per-option tips) + (?) tip 0x1801716d8
  Text("Anti Aliasing Method");        DropDown(Off|FXAA|TAA|MSAA|TSR, per-option tips)   ; no (?)
  Checkbox("Disable Upscaling") + (?)            ; tip 0x180171798
  Checkbox("Disable Baked-in Lighting") + (?)    ; 0x180171718
  Checkbox("Disable Character Lights") + (?)     ; 0x180171738
  Checkbox("Disable Other Lights") + (?)         ; 0x180171758
  Checkbox("Custom Character Lighting Color") + (?)  ; 0x180171778
  [disabled if unchecked] Text("Character Lighting Color:"); SetNextItemWidth(FS*16); ColorEdit4("##CharacterLightingColor", flags 0)
EndGroupPanel
BeginGroupPanel("Performance Tweaks")
   PerformanceStagesSettingsView 0x18007bc20: ONLY three checkboxes, each + (?):
   "Simplified Stages", "Replace All Materials With Default Material", "Disable Effects"
   (DisableAllLights / ClothPhysics / CameraShakes exist in the yaml but have NO checkbox)
EndGroupPanel
BeginGroupPanel("Custom Config", tip="A list of console commands you'd like to be applied at match start.")  ; 0x1801717b8
   Text("ConsoleCommands")
   reserved = FramePadding.y*2 + CalcTextSize("Save").y + (frameH - frameH*0.5) - ItemSpacing.y
   h = (avail.y - reserved < 128) ? 128 : -reserved        ; fills the rest of the VISIBLE area
   InputTextMultiline("##ConsoleCommands", size(-FLT_MIN, h)); Button("Apply") -> FUN_18005bb00 (split lines, exec)
EndGroupPanel
BeginGroupPanel("Engine Show Flags", tip = global 0x1801717d8)
   EngineFlagsView 0x18001f3d0:
     DropDown label "View Modes": options from the static list 0x18016e498 (init 0x180021490):
        { 2, "Unlit", "Unlit." }, { 3, "Lit", "Lit." }     (only these two)
     BeginGroup  36 checkboxes  PostProcessing … NaniteMeshes            EndGroup
     SameLine
     BeginGroup  31 checkboxes  InstancedStaticMeshes … ShaderPrint      EndGroup
     Button("Restore To Defaults") -> ApplyViewMode(3), ViewModeIndex=3, reload flags (FUN_18001f270/18001eed0)
EndGroupPanel
```
- There is **no** "Disable Post Processing Volumes" checkbox (the setting exists and is applied).
- The 12 show flags without a checkbox are: GlobalIllumination, AmbientOcclusion, Translucency, LOD, Lighting,
  StaticMeshes, Fog, Game, BSP, Rendering, HMDDistortion, StereoRendering.
- **Quirk kept on purpose:**
  - The Custom Config box always stretches to the bottom of the *visible* area. Scrolling makes it grow, so
    Engine Show Flags is effectively below the fold.
  - With the default window size the box is 128 px.
- **Tooltip texts.** The globals are std::string objects (0x20 bytes) filled by the static initialiser
  0x18006e550. Each object's text is the string copied *after* its four field stores:

  | global | text |
  |---|---|
  | 0x180171678 | GI quality |
  | 0x180171698 | reflection quality |
  | 0x1801716b8 | GI method (built separately) |
  | 0x1801716d8 | reflection method |
  | 0x1801716f8 | post-process volumes |
  | 0x180171718 | baked lighting |
  | 0x180171738 | character lights |
  | 0x180171758 | other lights |
  | 0x180171778 | character colour |
  | 0x180171798 | upscaling |
  | 0x1801717b8 | custom config |
  | 0x1801717d8 | engine flags (built separately) |
  | 0x1801717f8 | font |
  | 0x180171818 | FOV |
  | 0x180171838 | OLED |
  | 0x180171858 | interpolation |

  The full texts are in `rdata-strings.json` and in the rebuild sources.
- **Dropdown option descriptions** (from 0x180069d80):
  - GI: None = "Default. Global Illumination can be baked into Lightmaps…", Lumen = "Use Lumen Global
    Illumination…", SSGI = "Standalone Screen Space Global Illumination…".
  - Reflections: None / Lumen / SSR, each with its description.
  - AA: Off = "Disable Anti-aliasing.", FXAA = "Fast Approximate Anti-Aliasing.", TAA = "Temporal
    Anti-Aliasing.", MSAA = "Multisample Anti-Aliasing. Only available on the desktop forward renderer.",
    TSR = "Temporal Super-Resolution.".

## 6. Page "Misc" (MiscMenuView 0x1800581a0)
```
BeginGroupPanel("Network Lag", tip = view string +0x10 = "Allows user to lock input lag to any number at any connection.\nIntended usage:\n1. …\n2. …\nto better match input lag on PS5.")
   NetworkLagView 0x1800582a0: Checkbox("Enabled")  ; built "Enab"+"led" in ctor 0x180057110
   [disabled if !enabled] Text("Input Lag: "); SameLine(0,0); PushItemWidth(FS*4); InputInt("##InputLag",0,0); PopItemWidth
EndGroupPanel
BeginGroupPanel("Console", tip = view string +0x30 = "Adds default UE console to Tekken.\nKey to open the console: ~")
   AddConsoleModSettingsView 0x1800778c0: Checkbox("Enable")
EndGroupPanel
```

## 7. Credits = on-screen watermark (CreditsView 0x180078c70; OLED variant 0x180078e70)
- **Text** (built by 0x180077bb0 in the Credits ctor 0x180077940):
  `"Tekken Overlay" + " " + "7.5.11-8.3.00.00-2" + " " + "[" + names joined ", " + "]"`. The names
  ParkourGrip, CottonSock and KulaGGin are shuffled with mt19937.
- **Drawn every frame, menu open or not**, on `GetForegroundDrawList()`:
  - font `GImGui->Font` (falls back to `Fonts[0]`), **16 px**
  - centred: `x = viewport.Size.x*0.5 - w*0.5`, `y = viewport.Size.y - h`
- **Normal:** `PushID("WatermarkShadow")`, AddText black `0xff000000` at (x,y); `PushID("WatermarkText")`,
  AddText white at (x-1, y-1).
- **OLED fix on** (setting `DisplaySettings.OLEDFix`, default true):
  - No shadow; one AddText at (x-1, y-1).
  - Colour = (R,G,B signed bytes at +0x34..0x36) / 255, alpha 1.
  - Every 100 frames (counter +0x30) R += 1, G += 2, B += 3 (8-bit wrap).
  - The bytes start at 0, so the text starts black and slowly cycles; negative values clamp to 0.
- Rebuild: `Credits::DrawWatermark()` (BasicMods.cpp), called from `Tekken8Overlay::RenderFrame`.

## 8. Not drawn by this build
- DonationNotification window "Donation" (draw 0x180053760) is not rebuilt.
- The DebugModule views are dead code in the original.
- The original loads `fonts\game-information.ttf` at 256 px (used by other overlay builds).
- `logs.ttf` and the textures/shaders in `assets/` are unused by this DLL.
