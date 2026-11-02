# Documentation

These notes describe the original Tekken Overlay (`TekkenOverlay.exe` injector + `Tekken8Overlay.dll`,
version "7.5.11-8.3.00.00-2") as recovered by reverse engineering, and how this rebuild reproduces it. The
project [`README.md`](../README.md) explains what the overlay does and how to build it.

Addresses written as `0x1800xxxxx` / `FUN_1800xxxxx` are virtual addresses in the **original** DLL (image base
`0x180000000`). Addresses `0x14xxxxxxx` are in the game executable. Findings are tagged **[C]** confirmed from
code, **[L]** likely, **[?]** uncertain.

## Read in this order
1. **[`codebase.md`](codebase.md):** layout of the rebuild, build, startup sequence, threads, hooks, patterns,
   how to add or change a mod, deliberate deviations from the original.
2. **[`runtime-behaviour.md`](runtime-behaviour.md):** the 60 Hz gameplay model, the FPS unlocker's policy,
   camera/actor/bone interpolation, when display settings are applied (every fight start), diagnostics.
3. Reverse-engineering reports on the **original** DLL:

   | file | covers |
   |---|---|
   | [`bootstrap.md`](bootstrap.md) | DllMain, init order, D3D12 hooks, ImGui setup, WndProc / F1, settings, unload |
   | [`memory.md`](memory.md) | signature scanner, descriptor grammar, `PatternsCache.yaml` |
   | [`features.md`](features.md) | every mod: FPS, input lag, FOV, interpolation, show flags, console, display settings, performance tweaks, credits / font; plus the rebuild-only Hide All HUD Elements |
   | [`details.md`](details.md) | exact descriptor table, struct offsets, UObject offsets, ProcessEvent parameter layouts, 60 Hz tick, interpolation constants |
   | [`ui.md`](ui.md) | the original UI: two pages, the group-panel widget, identified ImGui functions, every widget, tooltip and option name, the credits watermark |
4. **[`re-workflow.md`](re-workflow.md):** the tools and techniques used to reverse engineer the binaries, and
   how to test without the game.
5. [`decompiled/`](decompiled/README.md): saved pseudocode of the UI and settings functions (`<address>.c`),
   plus `rdata-strings.json` (every `.rdata` string by address).

## Not reconstructed
1. **Simplified Stages:** the per-stage geometry tables and the spawn maths (`FUN_18002c410`,
   `FUN_180029c90`, `FUN_180030230`) were not recovered, so the checkbox is greyed out.
2. **DonationNotification:** usage-time accounting and the PayPal pop-up (`0x180052950`, `0x180053010`,
   `0x180053760`).
3. **Tekken7Overlay.dll:** not rebuilt. The injector still loads a `Tekken7Overlay.dll` for Tekken 7 if present.
4. **Unknown events:** what fires TekkenGateway signals +0x10 / +0x18, which make the original's FPS unlocker
   set 60 FPS. In practice the original keeps the high cap in menus, so these rarely or never fire there.
5. **Minor:** at fight start the original also runs the "off" action for unchecked display checkboxes; the
   rebuild doesn't (no visible effect).
