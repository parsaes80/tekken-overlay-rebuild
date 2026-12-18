# Reverse-engineering workflow and techniques

How the original binaries were analysed, and the techniques that worked. Addresses are virtual addresses in
the **original** `Tekken8Overlay.dll` (image base `0x180000000`) unless stated otherwise.

## 1. Tools
- **Ghidra 12** (headless) for whole-binary analysis and decompilation.
- **[REA](https://www.npmjs.com/package/rea-agents)** (`rea-agents`), a CLI and MCP server that drives Ghidra
  and returns structured results. It never writes to the target.
  - Analysis of the DLL takes several minutes. REA can save the Ghidra analysis as a snapshot and reopen it
    later (`open_binary(path=…, snapshot_path=…)` over MCP, `--snapshot` on the CLI), which skips that step.
  - Over MCP the Ghidra process stays loaded between questions, so queries take seconds. Useful calls:
    `procedure_pseudo_code`, `procedure_callers`, `procedure_callees`, `xrefs`, `read_bytes`,
    `search_strings`, `resolve_containing_procedure`, `analyze_function`. The pseudocode is in
    `normalized_result`.
  - CLI: `tools/re/decompile.py <dll> <addr>...` wraps `npx -y rea-agents@6.5.0 decompile <dll> <addr>`. Each call re-launches
    REA and Ghidra (~1–2 min), so batch several addresses into one run.
- **llvm-objdump** for quick disassembly of any address range, in the DLL or in the 175 MB game exe.

**Limitations:**
- Only functions that Ghidra recognises can be decompiled. Lambda and `std::function` bodies reached only
  through data pointers (e.g. `0x18007a520`, `0x180021d20`) are not functions to Ghidra; read them with
  `llvm-objdump -d --start-address=… --stop-address=…`.
- Ghidra may mark calls "no-return" and cut a function body short.

## 2. Techniques that worked
- **Function boundaries without Ghidra:** the PE `.pdata` (RUNTIME_FUNCTION) table gives every function's
  start and end. `tools/re/string_refs.py` uses it.
- **Which function uses string X:** run `llvm-objdump -d --no-show-raw-insn dll > dis.txt` (≈315k lines for the
  DLL), then `tools/re/index_strings.py`, then `tools/re/string_refs.py dll dis.txt strings.json "regex"`.
- **Short strings built from immediates** (MSVC small-string optimisation): `local = 0x656e6f4e` is "None", and
  `0x62616e45` + `0x64656c` is "Enab" + "led". `tools/re/decode_inline_strings.py file.c` decodes them. The
  dropdown option names were found this way.
- **Global std::string tooltips:** the static initialiser writes the object fields, then copies the text. Pair
  each object with the string that *follows* its field stores (see `ui.md` §5).
- **Identifying statically linked ImGui functions:** infer them from their arguments (label strings, `"(?)"`,
  tooltip call chains) and check against the ImGui 1.90.1 source. The table is in `ui.md` §4; the renaming
  script is `tools/re/ui_calls.py`.
- **RTTI is rich:** MSVC Complete Object Locators give class names for vtables and lambdas
  (`?AV<lambda_N>@?0??Method@Class@…`), which name most methods. `Hook<Sig,N>` template arguments reveal hook
  signatures.
- **Signal wiring:** `FUN_18007db00(delegate, invoke, manager, vtbl)` + `local_x = handler` +
  `FUN_18007d0c0(signal, delegate)` = connect. Following which object the signal belongs to (e.g. `[rsi+0x30]`
  = TekkenGateway) tells *when* a handler runs.
- **Checking a pattern against the real game offline:** `zig build patterns -- check <exe>`. Equivalence is proven when
  the hit RVA equals the original DLL's `assets/PatternsCache.yaml[TimeDateStamp]` for that game build.
- **Mapping a reflected UE name to its class in the game exe:** a UFunction name string is referenced from its
  `FFunctionParams` (`OuterFunc` = `Z_Construct_UClass_*`). That function's first `lea rdx` points to the
  `FClassParams`, whose first field is `StaticClass`, whose first `lea rdx` is the class name as a wide string.
  This is how the "Hide All HUD Elements" research ruled out the game's own HUD switches (`features.md`).
- **Runtime facts without a debugger:** when the game's memory cannot be read from outside (e.g. Linux with
  `ptrace_scope=1`), add counters to the DLL (`overlay/core/Diagnostics`) and run the game with an `fps-diag` file
  next to the DLL. Unreal's crash reports (`Saved/Crashes/*/UEMinidump.dmp`) give the faulting address and the
  stack for crashes.

## 3. Testing without the game
- Under Wine, the injector polls and prints "Searching for process ID... NOT FOUND!".
- `tests/dll_loader.cpp` loads the DLL. With no game, every pattern warns, `PatternsCache.yaml` is written and
  the "Game changed" MessageBox path is taken. Run it with `DISPLAY=` and a timeout, because the MessageBox
  blocks.
- `scanner_test` plants bytes and checks the decoders; `transform_math_test` checks the interpolation maths.
  Both run with `zig build test` (through Wine when not on Windows).
- `ui_preview` builds the real mods with stub hook targets and renders the Settings pages to PNG
  (`zig build preview`).
