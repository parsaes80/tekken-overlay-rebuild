# Rebuild codebase guide

How the source in this repository is organised, how it maps onto the original binary, and how to work on
it. For *what the original does*, see the reverse-engineering notes listed in `docs/README.md`.

## 1. Layout
```
injector/main.cpp            TekkenOverlay.exe: 1 s process watcher + LoadLibrary injection + Ctrl+C eject (fully reconstructed)
proxy/                       XINPUT1_3.dll proxy (rebuild-only): forwards XInput by ordinal, loads the overlay at game start
overlay/src/
  dllmain.cpp                DllMain -> init thread -> make_shared<Tekken8Overlay>          (0x180032800 / 0x180032730)
  Tekken8Overlay.{h,cpp}     composition root: resolve, wait for engine, gateways, D3D12, mods, pages  (0x180038170 / 0x18003bd80)
  Common/
    Log.h                    loguru (log file <dll dir>\tekken-overlay.log, append, verbosity max)
    Paths.*                  DLL dir; "Assets" searched upwards from it (FUN_18007f4a0); settings path
    Signal.h                 stand-in for vdk::signal: Connect/Disconnect/Emit (copy-on-emit, thread-safe)
    Diagnostics.*            opt-in "[fps-diag]" counters (enabled by an empty file "fps-diag" next to the DLL)
  DataAccess/
    Memory.*                 signature scanner (BMH, '??' wildcards, unique hit), PatternsCache.yaml, rip/disp decoders, IsReadable
    GameAddresses.*          the pattern table actually used (15 descriptors + 2 constant offsets)
    Hook.h                   Hook<Sig, Id>: MinHook detour -> std::function listener(original, args...)
    UnrealEngine.*           T8SDK: offsets, GObjects walk, FName via AppendString, FindClass/IsA/FindFunction, ProcessEvent, BP-library wrappers
    Gateways.*               UnrealEngineGateway (GameMode tick + game-thread task queue), TekkenGateway (60 Hz stepping, fight start)
    D3D12RenderingEventDispatcher.*  dummy-device vtable lookup; hooks ExecuteCommandLists/Present/ResizeBuffers; ImGui submission
    WindowProcedureHandler.* WndProc subclass; swallows mouse input while the menu is open
  BusinessLayer/
    ModBase.h                interface: SettingsKey, Load, Save, DrawSettings, (MenuName - unused now)
    SettingsManager.*        Tekken8OverlaySettings.yaml (yaml-cpp), saved only by the Save button
    Mods.h                   all mod classes
    BasicMods.cpp            FPSUnlocker, NetworkLag, FOVChanger, AddConsoleMod, DefaultFontChanger, Credits (watermark)
    DisplayMods.cpp          DisplaySettings (+ Custom Config), PerformanceStages, EngineFlags
    Interpolation.cpp        camera / actor / bone interpolation
    TransformMath.h          native TLerp (QuatInterp) for bones
  View/
    MainWindow.*             "Settings" window: navigation / splitter / details / Save
    Widgets.*                BeginGroupPanel/EndGroupPanel, HelpMarker/HelpText, DisabledScope, DropDownMenu
    Pages.*                  the two pages: DrawDisplaySettingsPage, DrawMiscPage
tests/                       scanner_test, transform_math_test (zig build test, via Wine), dll_loader (manual Wine smoke), ui_preview (offscreen PNG)
build.zig                    the build (zig 0.17.0; output zig-out/)
compile_flags.txt            include paths and flags for clangd
tools/                       check_patterns.py (patterns vs a game exe), rgba_to_png.py, re/ (reverse-engineering helpers)
third_party/                 git submodules, unmodified: imgui v1.90.1, minhook 8af6b4a, yaml-cpp 0.8.0, loguru v2.2.0 (see .gitmodules)
docs/                        reverse-engineering notes, decompiled pseudocode, UI screenshots
```

## 2. Build, test, preview (zig)
The build is `build.zig`, for zig **0.17.0**. zig is used as a C++ cross-compiler (bundled clang, lld, libc++
and mingw-w64), so Windows binaries build on any host without Visual Studio or the Windows SDK.

| command | does |
|---|---|
| `zig build` | builds `zig-out/bin/XINPUT1_3.dll` and `zig-out/bin/TekkenOverlay/{Tekken8Overlay.dll,TekkenOverlay.exe}`, laid out as they go into the game exe folder (default `-Doptimize=fast`) |
| `zig build test` | builds and runs `scanner_test` and `transform_math_test` (through Wine when not on Windows) |
| `zig build preview [-Dpreview-settings=<yaml>]` | `ui_preview.exe` under Wine renders `zig-out/preview/preview-{display-settings,misc,engine-show-flags}.png`. Without `-Dpreview-settings` the pages show default settings. Linux/macOS + Wine only. |
| `zig build -Doptimize=debug` | debug build |
| `python3 -I tools/check_patterns.py <Polaris-Win64-Shipping.exe> overlay/src/DataAccess/GameAddresses.cpp` | verifies every pattern hits exactly once in a game build. Run it after each Tekken patch. |

How `build.zig` is organised:
- **Vendored libraries:** `imgui`, `imgui_backends` (DX12 + Win32; linked only by the DLL), `minhook`,
  `yaml-cpp`, `loguru`, as static libraries from their unmodified sources, with warnings off and their headers
  included as system headers.
- **`overlay_core`:** a static library with all of `overlay/src` except `dllmain.cpp`, so the DLL, the tests and
  the preview share one compiled copy. There is no globbing: a new `.cpp` file must be added to
  `overlay_sources`.
- **`Tekken8Overlay.dll`:** stripped in release builds. It exports only `DllMain`, which is marked
  `__declspec(dllexport)`; without that, mingw's linker would auto-export every symbol.
- **`TekkenOverlay.exe`:** the injector, linked with `psapi`.
- **Submodule pin check:** see §10.

Gotchas:
- The zig build API changes between zig releases, so expect to adjust `build.zig` after a zig upgrade.
- zig 0.17 caches the result of running `build.zig` (its configure phase). The submodule pin check reads git
  state, which that cache cannot track, so it calls `b.graph.poisonCache()` to re-run configure on every
  build (a no-op build still takes ~0.15 s).
- The test and preview Run steps use `stdio = .inherit`. In zig's default capture mode, loguru output on stderr
  would make the steps fail.
- `zig c++ -fsyntax-only` is broken in some setups (FileNotFound); compile with `-c` instead.
- Wide-path streams: mingw libc++ has no `std::ifstream(wchar_t*)`; use `std::filesystem::path`.
- clangd uses the hand-written `compile_flags.txt` (zig's libc++ and mingw headers).

## 3. Startup sequence (rebuild = original order)
1. `DllMain` (attach): records the DLL dir and starts the init thread.
2. `Tekken8Overlay` constructor:
   1. Open the log.
   2. `ResolveGameAddresses()`: scan the game image (cache in `assets/PatternsCache.yaml`).
   3. If **GEngine** or **FPSVariable** is missing: MessageBox "Game changed, now the Overlay has to be updated."
      (empty caption) and unload via `FreeLibraryAndExitThread`.
   4. Wait (100 ms poll) until `*GEngine` is readable for 0x1010 bytes and the FPS float is readable.
   5. Create `UnrealEngineGateway` (hooks `AGameModeBase::Tick`) and `TekkenGateway` (hooks the Tekken tick and
      the fight-start function).
   6. On the game thread (PostTick): once the world name is not "Boot", or a `BP_StageSelect_MoviePlayer_C`
      exists, create the D3D12 dispatcher.
3. First usable `Present` (render thread): create the D3D12 resources, then `OnD3D12Initialized`: ImGui context,
   default font, Win32 + DX12 backends. It then queues `FinishInitializingOverlay` on the game thread.
4. `FinishInitializingOverlay`: SettingsManager; create the mods; `Load` each from its yaml section; register
   the two pages; WndProc subclass; connect `RenderFrame` to the dispatcher's Render signal.
5. Every Present: `RenderFrame`: pending font rebuild, ImGui NewFrame, credits watermark, MainWindow, Render,
   submit into the back buffer.

## 4. Threads and where code runs
| thread | runs |
|---|---|
| init thread | constructor: pattern scan, waiting for the engine, creating the gateway hooks |
| **game thread** | `AGameModeBase::Tick` hook: queued tasks (`UnrealEngineGateway::ExecuteOnGameThread`), so **every engine mutation goes through this queue**. The Tekken tick hook: 60 Hz steps, FPS writes, `Frame`/`GameplayStep` signals. Fight-start handlers. |
| render thread (Present) | ImGui frame and UI callbacks (settings changes queue game-thread work rather than touching the engine directly) |
| animation worker threads | `PerformAnimationProcessing` hook → bone blending (per-track mutex) |

## 5. Hooks installed by the rebuild
Every `Hook<Sig, Id>` instantiation owns one static trampoline, so each Sig+Id pair must be unique.

| alias | Sig, Id | target |
|---|---|---|
| ExecuteCommandListsHook | `void(ID3D12CommandQueue*,UINT,ID3D12CommandList* const*)`, 0 | queue vtbl[10] |
| PresentHook | `HRESULT(IDXGISwapChain3*,UINT,UINT)`, 1 | swapchain vtbl[8] |
| ResizeBuffersHook | `HRESULT(…6 args)`, 2 | swapchain vtbl[13] |
| GameModeTickHook | `void(void*,float)`, 1 | AGameModeBase::Tick |
| TekkenTickHook | `void(double)`, 4 | Tekken tick thunk (game RVA 0x2e15940) |
| FightStartHook | `void(void*,void*,void*)`, 0 | fight-start function (game RVA 0x58a42a0) |
| InputLagHook | `int(InputLag*,int)`, 0 | E8 target of the input-lag getter |
| ProjectionHook | `void(void*,uint8_t,void*,void*)`, 5 | CalculateProjectionMatrixGivenView |
| CameraHook | `void(void*,float)`, **11** | APlayerCameraManager::DoUpdateCamera (Id 11 so it doesn't collide with GameModeTick) |
| ActorHook | `bool(void*,FVector,FRotator,bool,void*,uint8_t)`, 2 | AActor::SetActorLocationAndRotation |
| BoneHook | `void(9 args)`, 3 | USkeletalMeshComponent::PerformAnimationProcessing |

## 6. Patterns used (`GameAddresses.cpp`), all verified on game build 1787726436
| name | how it's resolved |
|---|---|
| GEngine, FPSVariable, Players, InputLagGetter | `Static` (rip-relative operand at offset 3 / 3 / 3 / 1) |
| GObjects | `Static` (offset 5) |
| AppendString, FightStart, GameModeTick, TekkenTick, StaticLoadObject, DoUpdateCamera, SetActorLocationAndRotation, PerformAnimationProcessing, ApplyViewMode, CalculateProjectionMatrixGivenView | `Function` (the match is the function start) |
| ViewModeIndex / EngineShowFlags | constants 0xB0 / 0xB8 in UGameViewportClient |

- The original resolves about 47 patterns.
- The 5 Player-struct field patterns that fail on the current build are unused by this DLL and omitted.
- Every hit equals the RVA in the original's `PatternsCache.yaml`.

## 7. Settings file
- `Tekken8OverlaySettings.yaml` sits next to the DLL. The top-level keys are the original class names, e.g.
  `TekkenOverlayCommon::BusinessLayer::FPSUnlocker`, `Tekken8Overlay::BusinessLayer::DisplaySettings`.
- Each mod reads its section in `Load` and writes it in `Save`.
- The file is written only when **Save** is pressed (as in the original).
- Unknown keys (e.g. `OverlayTotalUsageTime`) are preserved because the whole YAML tree is kept.

## 8. Adding or changing a mod
1. Declare the class in `Mods.h` (derive `ModBase`) and implement it in a BusinessLayer `.cpp`.
2. Route engine changes through `UnrealEngineGateway::ExecuteOnGameThread`. Hook via `Hook<Sig, uniqueId>`.
3. Find the target with a unique pattern in `GameAddresses` and run `tools/check_patterns.py`.
4. Construct it in `FinishInitializingOverlay`, add it to `m_mods` (for Load/Save) and draw it from a page in
   `View/Pages.cpp`, inside a `BeginGroupPanel`.
5. Check the layout with `zig build preview`; check runtime behaviour with the `fps-diag` log.

## 9. Deliberate deviations from the original
- **Bones:** blended with native `TLerp` instead of the per-bone ProcessEvent call, which isn't thread-safe.
- **Camera and actor blending:** native `VLerp`/`RLerp` (`DataAccess/UnrealMath.h`) instead of per-frame
  ProcessEvent calls. `RLerp(shortest)` reproduces UE exactly: `FQuat::Slerp` of `TRotator::Quaternion`, back
  through `FQuat::Rotator` with `FMath::FastAsin`. It is unit-tested in `tests/transform_math_test.cpp`.
- **Performance:**
  - The "both players exist" check is cached once per 60 Hz step (`TekkenGateway::PlayersValidCached`) for
    the bone path; it costs ~7 `VirtualQuery` calls, ~0.7 µs each under Wine.
  - Engine calls go through per-call-site `static FunctionRef`s, resolved once. There is no string key or
    global lock per call, and no readability check on class default objects.
  - `fps-diag` logs the overlay's CPU cost per rendered frame for the camera, actor, bone and FPS-apply paths.
- **D3D12:** per-back-buffer command allocators plus a fence (the original shares one allocator with no sync);
  only a DIRECT queue is captured.
- **ImGui:** no `imgui.ini` is written to the game folder.
- **Cursor:** identical to the original: `io.MouseDrawCursor = false` and one `ShowCursor(FALSE)` at ImGui
  init. An earlier rebuild drew ImGui's software cursor while the menu was open, which caused the in-game
  mouse to freeze occasionally.
- **WndProc:** blocks the same message table as the original, including the odd 0x78 / 0xFFFFFFFF entries.
- **Not rebuilt:**
  - Simplified Stages (per-stage geometry tables not recovered), shown greyed out
  - DonationNotification (usage-time tracking + PayPal popup)
  - DebugModule (dead code in the original)
  - Tekken7Overlay.dll
- **Display settings at fight start:** for unchecked boxes the original also fires the "off" action; the
  rebuild skips that (no visible effect).

## 10. Third-party submodules
- **Declaration:** `.gitmodules` declares the four libraries with `shallow = true` and `update = checkout`.
- **Locked versions:** the superproject pins the exact commits: imgui `d6cb3c9` (v1.90.1), loguru `ba2240d`
  (v2.2.0), minhook `8af6b4a` (master, untagged) and yaml-cpp `f732014` (0.8.0).
  - `git submodule update` always checks out these commits. Never use `--remote`, which moves to upstream's tip.
  - `zig build` stops with an error when `git submodule status` reports a submodule as `+` (differs from the
    pin), `-` (not initialised) or `U` (conflict). Fix it with `git submodule update --init --recursive`.
    `checkSubmodules()` in `build.zig` runs `git submodule status` on every build (see §2) and adds a Fail
    step that every compile step depends on.
  - Without git, or outside a checkout (e.g. a source archive), the check is skipped.
- **Fetching:** `git clone --recurse-submodules`, or `git submodule update --init --recursive` in an existing
  clone.
- **Updating a library on purpose:**
  1. `git -C third_party/<lib> fetch --tags`
  2. `git -C third_party/<lib> checkout <tag>`
  3. `git add third_party/<lib>`. This stages the new pin; the pin check compares against the index, so the
     build accepts it from here.
  4. Rebuild and test, then commit.
- **ImGui caveat:** the UI code and `docs/ui.md` assume ImGui **1.90.1**. `Widgets.cpp` touches the internal
  `ImGuiWindow` rects, which have changed between ImGui versions.
- **Clone size:** imgui pins an older tag than upstream's tip, so a "shallow" submodule clone still needs about
  58 MB of history to reach it.
