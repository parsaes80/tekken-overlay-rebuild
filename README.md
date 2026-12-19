# Tekken Overlay — reverse-engineered rebuild

An open-source reconstruction of [**Tekken Overlay**](https://github.com/TekkenOverlay/TekkenOverlay), the free
Tekken 8 graphics and performance mod by **KulaGGin**, with fixes and new features. The original ships only as
binaries (release `7.5.11-8.3.00.00-2`). This repository rebuilds the Tekken 8 overlay in C++, from reverse
engineering those binaries with REA; no original source code was available.

**Download:** get the zip from the [Releases](https://github.com/parsaes80/tekken-overlay-rebuild/releases) page
and follow [Installing](#installing). There is no injector to run: the mod loads with the game.

> **This is an unofficial project.** It is not made, endorsed or supported by KulaGGin or by Bandai Namco.
> All credit for the original design and features goes to KulaGGin.

## What the overlay does

`dwmapi.dll` loads `Tekken8Overlay.dll` together with Tekken 8. Inside the game, **F1** opens a Settings window:

**Frame rate and smoothness**
- **FPS unlocker:** raises the game's 60 fps cap (to any value, e.g. 144 or 240) while gameplay still runs
  at a fixed 60 Hz, so game speed and frame data are unchanged.
- **Precise frame limiter** *(new in this rebuild)*: limits the frame rate RTSS-style, right before each frame
  is shown and on a fixed schedule, for even frame times instead of the game's own jittery limiter.
- **Interpolation:** the camera, both fighters and every bone of both skeletons are blended between
  60 Hz states, so high frame rates actually look smooth instead of repeating frames. Round resets, teleports
  and camera cuts are not blended.

**Graphics**
- **FSR 4 / DLSS** *(new in this rebuild, experimental)*: AMD FSR 4 in place of the game's FSR 2, or the game's DLSS on
  Nvidia RTX cards, at native resolution or upscaled, as an anti-aliasing method. See [FSR 4 and DLSS](#fsr-4-and-dlss).
- Global illumination and reflection quality and method (e.g. Lumen, SSGI, SSR), anti-aliasing method
  (TAA, TSR, FXAA, MSAA or off). The mod's choice is applied at every fight start; "Game default" leaves it to the game.
- Lighting: disable character lights, their light on water, or other lights; custom character light colour.
- Engine show flags (toggle individual rendering features) and Lit / Unlit view mode.
- Field of view, aspect-ratio "black bars" fix, preserve vertical FOV.
- A custom list of Unreal console commands, applied at every fight start.

**Performance tweaks:** replace all materials with the default material, disable effects.

**Misc**
- **Network lag:** lock input delay to a fixed number of frames.
- **Stuck matchmaking recovery** *(new in this rebuild, always on)*: searches again when the game hangs on "Connecting to
  opponent" after a failed connection.
- **Console:** brings back Unreal Engine's `~` console.
- **Hide All HUD Elements** *(new in this rebuild)*: hides the fight HUD (health bars, timer, round counter,
  names, gauges), the ROUND / FIGHT / KO banners, button prompts, and practice and replay overlays. It only acts
  during fights, from a second after a fight starts; menus and loading screens are left alone.

Settings are saved to `TekkenOverlay/Tekken8OverlaySettings.yaml` with the same keys as the original plus a few
new ones, so existing settings files can be reused. The exception is engine show flags: from an old file, only
flags that were turned off are kept.

## Installing

1. Get the files: download and extract the zip from
   [Releases](https://github.com/parsaes80/tekken-overlay-rebuild/releases), or [build it](#building).
2. Copy `dwmapi.dll` and the `TekkenOverlay` folder (from the zip, or from `zig-out/bin` if you built it) into
   the game's exe folder, `TEKKEN 8/Polaris/Binaries/Win64/` (next to `Polaris-Win64-Shipping.exe`).
3. **Linux / Proton / Steam Deck only:** add this to the game's Steam launch options, so Wine uses this
   `dwmapi.dll` instead of its built-in one. Windows needs no launch options.
   ```
   WINEDLLOVERRIDES="dwmapi=n,b" %command%
   ```
4. Start Tekken 8 and press **F1**.

**To uninstall,** delete `dwmapi.dll` and the `TekkenOverlay` folder, and remove the launch option.

- **Compatibility:** it can't be installed next to another mod that also uses a `dwmapi.dll`, such as some UE4SS
  setups. A game update may need a new version of the mod.
- **Antivirus:** the DLLs are unsigned and hook the game, so antivirus software may flag them.
- **Files:** settings, the pattern cache and `tekken-overlay.log` are kept in `TekkenOverlay/`. Creating an empty file named
  `fps-diag` there adds frame-rate and CPU-cost diagnostics to the log every 5 seconds.
- **Font:** the "Font Size" option uses Windows' Segoe UI (Tahoma or Arial where it is missing), or `TekkenOverlay/ui.ttf` if
  you add one.

Tested on Windows and on Linux with Proton.

### Updating

From version 1.2 on, the mod updates itself. Version 1.1 and older have no updater, so install 1.2 by hand once.

- When the game starts, the mod asks GitHub whether a newer version is out and shows a short notice if one is.
  Nothing is downloaded until you click **Download and Install** in F1 → Misc → Updates.
- Only the files that changed are downloaded, so the large FSR DLL is skipped unless AMD's file changed. The update
  is installed the next time the game starts, before the mod loads.
- Every update is signed. The mod refuses any file that doesn't match the signed list of files published with
  the release.
- The files it replaced are kept in `TekkenOverlay/update-previous/` until the next update. If the new version
  doesn't load, they are put back automatically.
- To stop the check, untick "Check for Updates When the Game Starts" and press Save.

### FSR 4 and DLSS

The last entry of **Anti Aliasing Method** depends on the graphics card; the line below it shows what is running.

| Graphics card | Entry | What runs |
|---|---|---|
| Nvidia RTX | DLSS | the DLSS that ships with the game |
| Radeon RX 9000 | FSR 4 / 3.1 | FSR 4 (FP8 model) |
| Radeon RX 7000 and RX 6000 | FSR 4 / 3.1 | FSR 4 (INT8 model) |
| other cards | FSR 4 / 3.1 | FSR 3.1 |

AMD's DLL chooses the FSR version and model, and the driver may provide a newer one. Only an RX 6700 XT has been tested;
the other rows follow AMD's and Nvidia's documentation.

FSR needs `amd_fidelityfx_upscaler_dx12.dll` in the `TekkenOverlay` folder. The release download includes it: AMD's file,
unmodified, under the MIT license. It is not in this repository; when building from source, get it from AMD's
[FSR SDK](https://github.com/GPUOpen-LibrariesAndSDKs/FidelityFX-SDK/tree/main/Kits/FidelityFX/signedbin). `zig build` copies
it if it is in `.private/` together with its license, `amd_fidelityfx_LICENSE.txt`. DLSS needs nothing.

If anything fails, the game's own FSR 2 is used.

## Why

- **Learning resource.** It shows how a real-world game overlay for an Unreal Engine 5 game works end to
  end: loading through a proxy DLL, D3D12 hooking, ImGui inside a game, signature scanning, and calling engine
  functions through `ProcessEvent`. Sharing this knowledge may help bring high frame rates to other fighting
  games too.
- **Readable, buildable source.** Most of it cites the address of the original function it replaces
  (image base `0x180000000`), so it can be checked against the binary.
- **Documented process.** `docs/` contains the full reverse-engineering notes, the decompiled pseudocode
  of key functions, and a step-by-step description of how the reconstruction was done.

## What the overlay does

`dwmapi.dll` loads `Tekken8Overlay.dll` together with Tekken 8. Inside the game, **F1** opens a Settings window:

**Frame rate and smoothness**
- **FPS unlocker:** raises the game's 60 fps cap (to any value, e.g. 144 or 240) while gameplay still runs
  at a fixed 60 Hz, so game speed and frame data are unchanged.
- **Precise frame limiter** *(new in this rebuild)*: limits the frame rate RTSS-style, right before each frame
  is shown and on a fixed schedule, for even frame times instead of the game's own jittery limiter.
- **Interpolation:** the camera, both fighters and every bone of both skeletons are blended between
  60 Hz states, so high frame rates actually look smooth instead of repeating frames. Round resets, teleports
  and camera cuts are not blended.

**Graphics**
- **FSR 4 / DLSS** *(new in this rebuild, experimental)*: AMD FSR 4 in place of the game's FSR 2, or the game's DLSS on
  Nvidia RTX cards, at native resolution or upscaled, as an anti-aliasing method. See [FSR 4 and DLSS](#fsr-4-and-dlss).
- Global illumination and reflection quality and method (e.g. Lumen, SSGI, SSR), anti-aliasing method
  (TAA, TSR, FXAA, MSAA or off). The mod's choice is applied at every fight start; "Game default" leaves it to the game.
- Lighting: disable character lights, their light on water, or other lights; custom character light colour.
- Engine show flags (toggle individual rendering features) and Lit / Unlit view mode.
- Field of view, aspect-ratio "black bars" fix, preserve vertical FOV.
- A custom list of Unreal console commands, applied at every fight start.

**Performance tweaks:** replace all materials with the default material, disable effects.

**Misc**
- **Network lag:** lock input delay to a fixed number of frames.
- **Stuck matchmaking recovery** *(new in this rebuild, always on)*: searches again when the game hangs on "Connecting to
  opponent" after a failed connection.
- **Console:** brings back Unreal Engine's `~` console.
- **Hide All HUD Elements** *(new in this rebuild)*: hides the fight HUD (health bars, timer, round counter,
  names, gauges), the ROUND / FIGHT / KO banners, button prompts, and practice and replay overlays. It only acts
  during fights, from a second after a fight starts; menus and loading screens are left alone.

Settings are saved to `TekkenOverlay/Tekken8OverlaySettings.yaml` with the same keys as the original plus a few
new ones, so existing settings files can be reused. The exception is engine show flags: from an old file, only
flags that were turned off are kept.

## How it works (short version)

1. **Loading.** Windows looks for DLLs in the game's own folder first, so the game loads our `dwmapi.dll` at
   startup. It passes every call on to the real system `dwmapi.dll` and loads
   `TekkenOverlay/Tekken8Overlay.dll` from a new thread.
2. **Finding the game's code.** No addresses are hard-coded. The DLL searches the game's memory for byte
   signatures (with `??` wildcards) that must match exactly once, then decodes pointers and offsets from the
   matched instructions. Results are cached per game build.
3. **Drawing in the game.** It reads the D3D12 vtables from a throwaway device and swap chain, then hooks
   `ExecuteCommandLists`, `Present` and `ResizeBuffers` with MinHook to draw Dear ImGui on top of every frame.
4. **Talking to Unreal Engine 5.** It walks `GUObjectArray` to find objects and classes, and calls engine
   functions (console commands, `SetVisibility`, …) through `UObject::ProcessEvent`. Every change to the
   world is queued and run on the game thread, from a hook on `AGameModeBase::Tick`.
5. **The 60 Hz trick.** The game's own tick is hooked and driven from an accumulator: the real tick runs only
   in fixed 1/60 s steps, however fast frames are rendered. That is what lets the frame rate go up without
   speeding the game up, and why interpolation is needed for smooth motion.

The full explanation, with every hook, signature and engine offset, is in [`docs/`](docs/README.md).

## Building

The build uses [zig](https://ziglang.org/) **0.17** (tested with 0.17.1) as a C++ cross-compiler (bundled clang,
lld, libc++ and mingw-w64). It builds Windows binaries on Linux, macOS or Windows; no Visual Studio or Windows SDK
is needed.

### 1. Get the source

The four libraries in `third_party/` are git submodules pinned to exact upstream commits, so clone with them:

```sh
git clone --recurse-submodules https://github.com/parsaes80/tekken-overlay-rebuild.git
```

### 2. Build

```sh
zig build
```

The result in `zig-out/bin/` is laid out the way it goes into the game (see [Installing](#installing)):

```
zig-out/bin/
├── dwmapi.dll
└── TekkenOverlay/
    └── Tekken8Overlay.dll
```

Optional:

```sh
zig build test               # unit tests (run through Wine when not on Windows)
zig build preview            # render the Settings window to zig-out/preview/*.png (Linux + Wine)
zig build -Doptimize=debug   # debug build (default is fast)
zig build -Dinjector         # also build the original-style injector (not needed)
```

The build stops with an error if a submodule is not at its pinned commit; run
`git submodule update --init --recursive` to fix it.

### 3. Publish a release that installed copies update to

The updater reads `update.txt` from the latest release on GitHub. `tools/make_update.py` writes and signs it. It
needs Python's `cryptography` package.

1. **Once:** run `python3 tools/make_update.py keygen .private/update-signing-key.pem` and put the public key it
   prints into `overlay/update/PublicKey.h`. **Back up the private key.** If it is lost, installed copies can't be
   updated any more; you would have to make a new key and have everyone reinstall by hand.
2. Raise `overlay_version` in `build.zig`. Installed copies only update to a higher version.
3. Run `zig build`, then `python3 tools/make_update.py sign .private/update-signing-key.pem zig-out/bin release-out`.
   This signs every file in `zig-out/bin` and copies the files into `release-out` under their asset names.
4. Create the GitHub release with tag `v<version>`. Upload the zip for manual installs, plus everything in
   `release-out` (`update.txt` and the loose DLLs).

## Differences from the original

- **Loads without an injector,** through the `dwmapi.dll` proxy.
- **Added:** the precise frame limiter, Hide All HUD Elements, FSR 4 / DLSS, a "Game default" anti-aliasing choice and
  the updater.
- **Improved:**
  - Interpolation uses one timing value per frame, taken from the gameplay clock, for the camera, fighters and
    bones, and restarts after teleports and camera cuts.
  - Bones are blended with native math instead of a `ProcessEvent` call per bone, which is not safe on Unreal's
    animation worker threads.
  - D3D12: one command allocator per back buffer with a fence; only a DIRECT command queue is captured.
  - Only the engine show flags you change are saved and applied, and "Restore To Defaults" restores the game's own
    values.
  - Default materials, Disable Effects and the light options apply as soon as they are ticked during a fight, stay
    applied, and can be undone. The original applies them once, at fight start.
  - Disable Effects hides particles instead of destroying the game's `PolarisEffectManager`.
  - "Disable Water Lighting" keeps the character lights off water.
  - Character lights are found by name: in the current game the original's fixed offsets miss one light and the color.
  - FOV is applied when you press Enter, is limited to 5-150, and only changes the projection.
  - The menu font falls back to Tahoma, Arial or ImGui's own font where Segoe UI is missing (Proton).
- **Removed:** Credits OLED Fix (the credits aren't drawn) and Disable Upscaling (it only made upscaling blocky, and left
  unticked it forced a softer filter than the game's). Disable Baked-in Lighting is greyed out; it has
  no effect in the original either.
- **Not reconstructed:** "Simplified Stages" (its per-stage geometry tables were not recovered, so the option
  is disabled), the donation reminder pop-up, and the Tekken 7 DLL.
- **Different toolchain:** the original was built with MSVC; this rebuild uses clang, libc++ and mingw-w64, so
  file sizes, layout and imports differ.

## Repository layout

| path | contents |
|---|---|
| `proxy/` | `dwmapi.dll`: installs a downloaded update, loads the overlay with the game and forwards calls to the system dwmapi |
| `overlay/` | `Tekken8Overlay.dll`: the mods (`mods/`), game and Unreal access (`game/`), drawing (`render/`), the settings window (`menu/`), the updater (`update/`), helpers (`core/`) |
| `injector/` | the original's injector, rebuilt; unused unless built with `-Dinjector` |
| `tests/` | unit tests, UI preview renderer, DLL loader for Wine |
| `tools/` | signature checker, proxy generator, release signing (`make_update.py`), reverse-engineering helper scripts |
| `docs/` | reverse-engineering notes, decompiled pseudocode, screenshots |
| `third_party/` | Dear ImGui, MinHook, yaml-cpp, loguru (submodules), AMD FSR headers |

**Start reading the notes at [`docs/README.md`](docs/README.md).** It indexes the rest:
[`codebase.md`](docs/codebase.md) (code tour), [`runtime-behaviour.md`](docs/runtime-behaviour.md) (60 Hz
model, interpolation, when settings apply), [`features.md`](docs/features.md) (every mod in detail),
[`ui.md`](docs/ui.md), and [`re-workflow.md`](docs/re-workflow.md) (how the reverse engineering was done,
with Ghidra and [REA](https://www.npmjs.com/package/rea-agents)).

## Third-party libraries

The same libraries the original links statically, each under its own license:

| library | version | license |
|---|---|---|
| [Dear ImGui](https://github.com/ocornut/imgui) | v1.90.1 | MIT |
| [MinHook](https://github.com/TsudaKageyu/minhook) | `8af6b4a` | BSD-2-Clause |
| [yaml-cpp](https://github.com/jbeder/yaml-cpp) | 0.8.0 | MIT |
| [loguru](https://github.com/emilk/loguru) | v2.2.0 | Public domain |

Only in this rebuild: the API headers of AMD's [FSR SDK](https://github.com/GPUOpen-LibrariesAndSDKs/FidelityFX-SDK) v2.4.0 (MIT).

## License

Copyright (C) 2026 the Tekken Overlay rebuild contributors.

The code in this repository is licensed under the **GNU General Public License v3.0** (see
[`LICENSE`](LICENSE)). You may use, study, modify and share it, but if you distribute this project or anything
built from it, you must release the complete source code under the same license.

The libraries in `third_party/` keep their own licenses (see above); all of them are compatible with the GPL.

## Disclaimer

This project modifies a running game. Use it at your own risk, and preferably offline. Tekken 8 and its
assets belong to Bandai Namco Entertainment; Tekken Overlay belongs to KulaGGin. This repository contains no
game files and no files from the original overlay release.
