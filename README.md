# Tekken Overlay — reverse-engineered rebuild

An open-source reconstruction of **Tekken Overlay**(https://github.com/TekkenOverlay/TekkenOverlay), the free Tekken 8 graphics and performance mod by
**KulaGGin**. The original ships only as two binaries, `TekkenOverlay.exe` and `Tekken8Overlay.dll`
(release `7.5.11-8.3.00.00-2`). This repository rebuilds both from scratch in C++. Everything was recovered
by reverse engineering those binaries using REA; no original source code was available.

> **This is an unofficial project.** It is not made, endorsed or supported by KulaGGin or by Bandai Namco.
> All credit for the original design and features goes to KulaGGin. If you just want to use the mod, the
> original release is the supported way to get it.

## Why

- **Learning resource.** It shows how a real-world game overlay for an Unreal Engine 5 game works end to
  end: DLL injection, D3D12 hooking, ImGui inside a game, signature scanning, and calling engine functions
  through `ProcessEvent`. Particularly spreading knowlageso that we can port this mod to other UE5 fighting 
  games like MK and SF so we can enjoy high fps in those games too.
- **Readable, buildable source.** Each piece cites the address of the original function it replaces
  (image base `0x180000000`), so it can be checked against the binary.
- **Documented process.** `docs/` contains the full reverse-engineering notes, the decompiled pseudocode
  of key functions, and a step-by-step description of how the reconstruction was done.

## What the overlay does

`dwmapi.dll` loads `Tekken8Overlay.dll` together with Tekken 8 (the optional injector, `TekkenOverlay.exe`,
can inject it instead, like the original). Inside the game,
**F1** opens a Settings window:

**Frame rate and smoothness**
- **FPS unlocker:** raises the game's 60 fps cap (to any value, e.g. 144 or 240) while gameplay still runs
  at a fixed 60 Hz, so game speed and frame data are unchanged.
- **Precise frame limiter** *(new in this rebuild)*: limits the frame rate RTSS-style, right before each frame
  is shown and on a fixed schedule, for even frame times instead of the game's own jittery limiter.
- **Interpolation:** the camera, both fighters and every bone of both skeletons are blended between
  60 Hz states, so high frame rates actually look smooth instead of repeating frames.

**Graphics**
- Global illumination and reflection quality and method (e.g. Lumen, SSGI, SSR), anti-aliasing method
  (TAA, TSR, FXAA, MSAA or off), disable upscaling.
- Lighting: disable baked lighting, character lights or other lights; custom character light colour.
- Engine show flags (toggle individual rendering features) and Lit / Unlit view mode.
- Field of view, aspect-ratio "black bars" fix, preserve vertical FOV.
- A custom list of Unreal console commands, applied at every fight start.

**Performance tweaks:** replace all materials with the default material, disable effects.

**Misc**
- **Network lag:** lock input delay to a fixed number of frames.
- **Console:** brings back Unreal Engine's `~` console.
- **Hide All HUD Elements** *(new in this rebuild, not in the original)*: hides the fight HUD (health bars,
  timer, round counter, names, gauges), the ROUND / FIGHT / KO banners, button prompts, and practice and replay
  overlays, leaving only the game itself on screen. Menus stay visible.

Settings are saved to `Tekken8OverlaySettings.yaml` with the same keys as the original, so existing
settings files keep working.

## How it works (short version)

1. **Injection.** `TekkenOverlay.exe` polls the process list once a second. When it finds
   `Polaris-Win64-Shipping.exe` it loads the DLL into it with `VirtualAllocEx` + `WriteProcessMemory` +
   `CreateRemoteThread(LoadLibraryA)`. Ctrl+C ejects it again.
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

The build uses [zig](https://ziglang.org/) **0.17.0** as a C++ cross-compiler (bundled clang, lld, libc++ and
mingw-w64). It builds Windows binaries on Linux, macOS or Windows; no Visual Studio or Windows SDK is needed.

### 1. Get the source

The four libraries in `third_party/` are git submodules pinned to exact upstream commits, so clone with them:

```sh
git clone --recurse-submodules <repo-url>
```

### 2. Build

```sh
zig build                    # → zig-out/bin/dwmapi.dll and zig-out/bin/TekkenOverlay/ (see "Using the build")
```
optional:
```sh
zig build test               # scanner and math tests (run through Wine when not on Windows)
zig build preview            # render the Settings window to zig-out/preview/*.png (Linux + Wine)
zig build -Dinjector         # also build the optional injector, TekkenOverlay/TekkenOverlay.exe
zig build -Doptimize=debug   # debug build (default is fast)
```

The build stops with an error if a submodule is not at its pinned commit; run
`git submodule update --init --recursive` to fix it.

## Using the build

`zig build` lays out `zig-out/bin/` the way it goes into the game:

```
zig-out/bin/
├── dwmapi.dll
└── TekkenOverlay/
    ├── Tekken8Overlay.dll
    ├── TekkenOverlay.exe      (only with -Dinjector)
    └── assets/                (the overlay saves its pattern cache here)
```

1. Copy `dwmapi.dll` and the `TekkenOverlay` folder into the game's exe folder,
   `TEKKEN 8/Polaris/Binaries/Win64/` (next to `Polaris-Win64-Shipping.exe`).
2. **Linux / Proton / Steam Deck only:** add this to the game's Steam launch options, so Wine uses the
   proxy instead of its built-in dwmapi:
   ```
   WINEDLLOVERRIDES="dwmapi=n,b" %command%
   ```
3. Start Tekken 8 and press **F1**.

No other files are needed. The "Font Size" option uses Windows' Segoe UI, or `assets/fonts/ui.ttf` if you
add one (see `assets/README.md`).

`dwmapi.dll` is a proxy: the game loads it at startup (it is Windows' desktop-composition library), it passes
every call on to the real system DLL, and it loads `TekkenOverlay/Tekken8Overlay.dll`. It stays out of the input
path, so controllers and Steam Input are left alone. To uninstall, delete `dwmapi.dll` and the `TekkenOverlay`
folder. UE4SS uses the same file name, so the two can't be installed side by side this way.

**Without the proxy:** build with `zig build -Dinjector`, skip `dwmapi.dll` and the launch option,
start the game, then run `TekkenOverlay/TekkenOverlay.exe` from inside the `TekkenOverlay` folder. Using both is harmless: the
second copy of the overlay notices the first and unloads itself.

The overlay keeps its settings and `tekken-overlay.log` in `TekkenOverlay/`. Creating an empty file named
`fps-diag` there adds frame-rate and CPU-cost diagnostics to the log every 5 seconds.

Tested on Linux with Proton. The Windows build should work but has not been run on Windows yet.

## Differences from the original

- **Same behaviour, not the same bytes.** The original was built with MSVC; this rebuild uses clang, libc++
  and mingw-w64, so file sizes, layout and imports differ.
- **Not reconstructed:** "Simplified Stages" (its per-stage geometry tables were not recovered, so the option
  is disabled), the donation reminder pop-up, and the Tekken 7 DLL.
- **Fixed:**
  - D3D12: one command allocator per back buffer with a fence; only a DIRECT command queue is captured; ImGui
    uses the swap chain's real format.
  - Blueprint classes are re-looked-up after a stage reload, which makes "Disable Character Lights" work on
    every stage.
  - Bone interpolation uses native math instead of a `ProcessEvent` call per bone, which is not safe on
    Unreal's animation worker threads.
- **Added:** Hide All HUD Elements.

## Repository layout

| path | contents |
|---|---|
| `injector/` | `TekkenOverlay.exe`: process polling, injection, ejection |
| `proxy/` | `dwmapi.dll`: loads the overlay with the game (no injector) and forwards dwmapi |
| `overlay/src/` | `Tekken8Overlay.dll`: startup, D3D12/ImGui hook (`DataAccess/`), the mods (`BusinessLayer/`), the UI (`View/`) |
| `tests/` | scanner and math tests, UI preview renderer, DLL loader for Wine |
| `tools/` | signature checker, reverse-engineering helper scripts |
| `docs/` | reverse-engineering notes, decompiled pseudocode, screenshots |
| `third_party/` | Dear ImGui, MinHook, yaml-cpp, loguru (submodules) |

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
