# Tekken8Overlay.dll: Bootstrap and Rendering Subsystem (reverse-engineering report)

Image base 0x180000000, x64 MSVC. Addresses are VAs. "FUN_x" is the Ghidra name in /tmp/rea/dll.c.
Confidence markers: **[C]** confirmed from decompile/disasm, **[L]** likely, **[?]** uncertain.

Libraries are treated as known: ImGui 1.90.1 with impl_dx12/impl_win32, kiero (D3D12 path), MinHook,
yaml-cpp, loguru. The event system is **vdk::signal** (RTTI `vdk::signal<...>`). Each signal object is
0x50 bytes, allocated by `FUN_18007d900`. Signal API:
- `FUN_18007d0c0(sig, delegate, 0, 0)` = connect. Returns an int connection id. It is spin-locked on sig+0x4c.
- `FUN_18007d320(sig, id)` = disconnect(id).
- `FUN_18007d3f0(sig, &argsTuple)` = emit.
- `FUN_18007d7e0` / `FUN_18007d870` = notify the signal's internal observer maps. These are called just before a disconnect or connect.
- `FUN_18007db00(buf, invoke, manager, vtbl)` builds a delegate thunk. `buf[3]` holds the target fn and `buf[4]` holds `this`.

---------------------------------------------------------------------------------------------------
## 1. DllMain, init thread, assets/log location

`entry` 0x18011cdb4 is the CRT `__DllMainCRTStartup`, which calls `DllMain` 0x180032800 **[C]**:
```
BOOL DllMain(HMODULE h, DWORD reason, LPVOID) {
  DisableThreadLibraryCalls(h);                       // always, first
  if (reason == DLL_PROCESS_ATTACH)
      CloseHandle(CreateThread(NULL,0,InitThread /*0x180032730*/, h, 0, NULL));  // no wait
  else if (reason == DLL_PROCESS_DETACH) {
      g_overlayRaw(0x18016e940)=nullptr; reset g_overlay shared_ptr (ctrl block 0x18016e948)
      // -> if last ref: ~Tekken8Overlay (0x18003aad0) runs INSIDE DllMain (see §8)
  }
  return TRUE;
}
```
`InitThread` is 0x180032730 **[C]**. It runs `g_overlay = std::make_shared<Tekken8Overlay>(hModule)`. The
`_Ref_count_obj2` block is 0x280 bytes and the object is 0x270 bytes. The constructor is `FUN_180038170`. Nothing is
waited on in DllMain. All work is done in the ctor on this thread.

### Tekken8Overlay::Tekken8Overlay(HMODULE) at 0x180038170 [C]
```
memset(this+0x10, 0, 0x260); this->hModule(+0x08) = h;
InitModuleName(h)          FUN_18007eef0: GetModuleFileNameA(h, buf, 0x1000) -> filename() ->
                           global std::string g_moduleName (0x180166440) = "Tekken8Overlay.dll"
InitLogging()              FUN_180086400:
                           path = GetModuleDir() / L"tekken-overlay.log"   (string @0x1801353cd, len 0x12)
                           loguru::add_file(path, loguru::Append(=1, fopen "a"), Verbosity 9)  (FUN_1800ec140)
                           (loguru::init is NOT called. That is why the log header "Current dir:" is empty.)
ResolveMemoryDescriptors() FUN_180038790: ~15 byte-pattern scans ("40 55 56 57 48 83 EC ?? 48 8B 71 ?? 48 8B F9",
                           etc.) that fill global descriptors (DAT_180161000.., DAT_1801610c0, DAT_1801610e0, ...).
                           Out of scope here; see the memory/pattern report. Failures log
                           "Couldn't find byte pattern: ..." (WARN).
if (descGEngineLike(DAT_1801610e0).valid==1 && descX(DAT_1801610c0).valid) {
    WaitForGameReady()     FUN_18003a070: loop { p = Resolve(GEngine MP, readable size 0x1010);   // *GEngine
                             if (p && Resolve(FPSVariable MP, readable size 4)) break;    // FUN_18003b6a0
                             sleep_for(100 ms) }  [C 100000000 ns]
                           (0x1010 is the IsBadReadPtr size passed to FUN_18007e9f0, not an offset.)
    gateway = make_shared<UnrealEngineGateway<void>>(desc 0x1801610e0, 0x1801611a0, 0x180161380)  -> +0x40/+0x48
              (ctor FUN_1800437f0 -> FUN_180043e80: two vdk signals [0]=pre-tick, [1]=post-tick;
               creates Hook<void(AGameModeBase*,float),1> on a resolved game-mode tick fn,
               pre listener 0x1800445f0 emits sig[0], post listener 0x1800447d0 runs queued
               game-thread tasks (FUN_180044fc0) then emits sig[1])
    debugLogger = make_shared<DebugLogger>(gateway)                                    -> +0x188/+0x190
    this->waitConn(+0x00) = gateway->sig[1].connect(OnGameTick_WaitForMenus /*0x18003a3c0*/, this)
} else {
    MessageBoxA(NULL, "Game changed, now the Overlay has to be updated.", "", 0);
        // caption ptr = byte 1 of the UTF-16 literal L"\tsg.ReflectionQuality", i.e. a NUL -> empty caption [C]
    loguru shutdown (thunk_FUN_1800ebd00)
    CloseHandle(CreateThread(..., FUN_18003ea60 = FreeLibraryAndExitThread(h,0), h, ...));  // self-unload
}
```

### Assets folder lookup: FUN_18007f4a0 (common/file-utils.cpp) [C]
```
dir = GetModuleDir()      // FUN_18007fb30: GetModuleHandleA(g_moduleName) -> GetModuleFileNameA -> parent_path
loop:
  if (dir == dir.root_path()) { LOG_F(ERROR?, "Failed to find assets folder.");  // file-utils.cpp:0x24
                                return L""; }
  cand = dir / L"Assets"          // string @0x1801340cd; Windows is case-insensitive, so "assets" matches
  if (std::filesystem::exists(cand)) return cand;   // error "exists" thrown on unexpected status
  dir = dir.parent_path();
```
`FUN_18007ff50(relPath, outBuf, 0x400, flag)` returns the narrow path `<assets>\relPath`. It is used for fonts.
"Current dir: %s" belongs to loguru internals only and is not overlay logic.
The settings file and the log both live in the **DLL directory**, not in assets (see §7).

---------------------------------------------------------------------------------------------------
## 2. Initialization stages / component construction order

Tekken8Overlay member layout. Offsets are in bytes. Each sp is a {ptr, ctrl} pair. **[L]**, derived from offsets used
in FUN_18003bd80 and FUN_18003b770:
```
+0x00 int conn id (current one-shot gateway subscription)   +0x08 HMODULE
+0x10 SettingsManager sp   +0x20 ImGuiLogger sp   +0x30 TekkenGateway sp   +0x40 UnrealEngineGateway sp
+0x50 D3D12RenderingEventDispatcher sp   +0x60 WindowProcedureHandler sp   +0x70 MainWindow sp
+0x80..0x90 vector<std::function<void()>> extra per-frame draw callbacks (0x40-byte elements)
... modules/views ... +0x188 DebugLogger sp ... +0x268 last sp
```

### Stage A: OnGameTick_WaitForMenus at 0x18003a3c0 (runs on game thread, gateway post-tick) [C]
```
if (!descs valid) return;
name = current world/level name (FUN_180015fa0/FUN_180076430)
actors = FindActorsOfClass("BP_StageSelect_MoviePlayer_C")   (string @0x180136777)
if (name != "Boot" || !actors.empty()) {      // 0x746f6f42 == "Boot", len 4
    gateway->sig[1].disconnect(this->conn)
    dispatcher = make_shared<D3D12RenderingEventDispatcher>()      // 0x128 bytes, ctor 0x1800456f0 -> +0x50
    dispatcher->sigUninitialized(+0x18).connect(OnD3D12Uninitialized /*0x18003b770*/, this)
    dispatcher->sigInitialized(+0x00).connect(OnD3D12Initialized /*0x18003bac0*/, this)
    dispatcher->RequestD3D12Initialization()                                            // 0x180081b90, no callback arg
}
```
### Stage B: OnD3D12Initialized at 0x18003bac0 (render thread, inside the first Present) [C/L]
```
ImGui::CreateContext()                               FUN_1800aa970
io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard (|=1)
io.MouseDrawCursor (io+0x50) = false                 [C]  (ImGui does NOT draw a cursor)
ShowCursor(FALSE)                                    [C]  (OS cursor hidden as well)
io.Fonts->AddFontDefault()                           FUN_18008d1d0   -> ProggyClean 13px (font[0], default)
this+0x1F8 = AddFontFromFileTTF(<assets>\fonts\game-information.ttf, 256.0f)  // FUN_1800803f0; 256.0 @0x18011e030
io.Fonts->Build()
ImGui_ImplWin32_Init(hwnd) / ImGui_ImplDX12_Init(device, numFrames=bufferCount(+0x60),
     DXGI_FORMAT_R8G8B8A8_UNORM (28, hard-coded, not read from the swap chain),
     srvHeap(+0x98), srvHeap->GetCPU..Start, srvHeap->GetGPU..Start)
ImGui_ImplDX12_CreateDeviceObjects()                 FUN_1800e48e0, called explicitly
this->conn = gateway->sig[1].connect(FinishInitTrampoline /*0x18003bd10*/, this)
```
`0x18003bd10` makes a one-shot disconnect of `this->conn`, then calls **FinishInitializingOverlay**
`FUN_18003bd80` on the game thread.

### Stage C: FinishInitializingOverlay at 0x18003bd80, construction order [C] (all via make_shared)
1. `MainWindow` (helper FUN_18003de30; 0x48 block, 3 vdk signals, +0x30 bool visible) -> +0x70
2. `ImGuiLogger`
3. `SettingsManager(GetModuleDir())` (ctor 0x1800461f0) -> +0x10
4. `TekkenGateway` (ctor 0x1800469f0)
5. `DefaultFontChanger` (0x180019240/0x1800471a0) and its `DefaultFontChangerView`
6. `FPSUnlockerGateway` (0x180047f50), `FPSUnlocker` (0x18007a3a0/0x180048100), `FPSUnlockerView`
7. `PerformanceStagesGateway` (0x180048780), `PerformanceStages` (helper FUN_18003df80 -> 0x18007ab00), `PerformanceStagesSettingsView`
8. `EngineFlags` (0x180049d80/0x180049ed0)
9. `Credits` (0x180077940; builds "Tekken Overlay 7.5.11-8.3.00.00-2 [..]" in 0x180077bb0), `CreditsView` (0x180078b90)
10. `DonationNotification(TekkenGateway?, SettingsManager)` (0x180052950)
11. lambda_3 / lambda_4 registered via FUN_180042d50 on gateway(+0x40) (pre/post tick tasks) [L]
12. `FOVChanger` (0x180054080/0x1800541d0), `NetworkLag` (0x180054ff0/0x180055c00) and `NetworkLagView`
13. `AddConsoleModGateway<UnrealEngineGateway<void>>` (0x1800562b0), `AddConsoleMod` (0x180077360/0x180056900), `AddConsoleModSettingsView`
14. `MiscMenuView` (0x180056e30)
15. MainWindow.sigSave(+0x00).connect(SaveAllSettings 0x18003e080)
16. lambda_5 / lambda_6 via FUN_180043060 (another gateway hook registration) [L]
17. `Interpolation` (0x180058d00), `ModBaseView` (helper 0x18003e630 -> 0x18006ed40), FUN_180059110
18. `DisplaySettings` (0x1800198b0/0x180059920), `DisplaySettingsView` (0x180069270, gets 7 module sps)
19. `WindowProcedureHandler(hwnd = dispatcher->swapDesc.OutputWindow (+0x68), MainWindow sp)` (ctor 0x18007bf00) -> +0x60
20. wndproc.sigMessage(+0x00).connect(OnWndProcMessage 0x18003e730, this)
21. `wndproc.Install()` (0x18007c0b0) subclasses the window
22. dispatcher.sigRender(+0x08).connect(RenderFrame 0x18003e7e0, this). From this point the menu is drawn every frame.

---------------------------------------------------------------------------------------------------
## 3. D3D12RenderingEventDispatcher and Hook<Sig,N>

### Object (0x128 bytes, ctor 0x1800456f0) [C]
```
+0x00 sigInitialized(swapchain,sync,flags)  +0x08 sigRender (pre-Present)  +0x10 sigPostPresent
+0x18 sigUninitialized
+0x20/+0x28/+0x30 vector<FrameContext{ID3D12CommandAllocator* alloc; ID3D12Resource* backBuffer;
                                      D3D12_CPU_DESCRIPTOR_HANDLE rtv;}>  (0x18 each)
+0x38..+0x78 DXGI_SWAP_CHAIN_DESC copy (BufferCount at +0x60, OutputWindow at +0x68)
+0x80 ID3D12Device*  +0x88 ID3D12CommandAllocator* (ONE, shared by all frames)
+0x90 ID3D12GraphicsCommandList*  +0x98 SRV heap  +0xa0 RTV heap  +0xa8 ID3D12CommandQueue* (captured)
+0xb0/+0xb8 sp Hook<Present,1>   +0xc0 conn initListener  +0xc4 conn renderPre  +0xc8 conn postPresent
+0xcc conn uninitListener  +0xd0/+0xd8 sp Hook<ExecuteCommandLists,0>  +0xe0 conn ECL listener
+0xe8/+0xf0 sp Hook<ResizeBuffers,2>  +0xf8 atomic bool uninitDone  +0x120 HRESULT last ResizeBuffers
```
### RequestD3D12Initialization at 0x180081b90 [C]
```
if (kiero::init(kiero::RenderType::D3D12 /*4*/) != kiero::Status::Success) return;   // FUN_1800eacc0
tbl = kiero::getMethodsTable()                                                        // FUN_1800eb590
eclHook     = make_shared<Hook<void(ID3D12CommandQueue*,UINT,ID3D12CommandList*),0>>(tbl[54], 1, true, {})
presentHook = make_shared<Hook<HRESULT(IDXGISwapChain3*,UINT,UINT),1>>(tbl[140], 1, true, {})
resizeHook  = make_shared<Hook<HRESULT(IDXGISwapChain3*,UINT,UINT,UINT,DXGI_FORMAT,UINT),2>>
                  (tbl[145], 1, /*callOriginal*/false, getResult = lambda_0{ return this->+0x120; })
+0xe0 = eclHook.AddPreListener(OnExecuteCommandLists 0x180082070)
        resizeHook.AddPreListener(OnResizeBuffers 0x180082250)
+0xc0 = presentHook.AddPostListener(OnFirstPresent 0x180082590)
(onInitialized callback is connected to sigInitialized; the decompiler dropped that argument [L])
```
kiero D3D12 table indices: device 0..43, queue 44..62, allocator 63..71, list 72..131, swapchain 132..149.
So **ExecuteCommandLists = 54 (0x1b0/8)**, **Present = 140 (0x460/8)**, **ResizeBuffers = 145 (0x488/8)** [C].

### kiero::init(D3D12) at 0x1800eacc0 (stock kiero) [C]
- Register WNDCLASSEXA {cbSize 0x50, style CS_HREDRAW|CS_VREDRAW(3), DefWindowProcA, GetModuleHandle(NULL), class "Kiero"}.
- CreateWindowExA(0,"Kiero","Kiero DirectX Window",WS_OVERLAPPEDWINDOW 0xcf0000,0,0,100,100).
- GetModuleHandleA("dxgi.dll"/"d3d12.dll"), then CreateDXGIFactory(IID_IDXGIFactory), then EnumAdapters(0).
- D3D12CreateDevice(adapter, D3D_FEATURE_LEVEL_11_0 0xb000).
- CreateCommandQueue({}), CreateCommandAllocator(DIRECT), CreateCommandList(0,DIRECT,alloc,NULL).
- Swap chain via factory->CreateSwapChain: 100x100, 60/1 Hz, R8G8B8A8_UNORM(28), SampleDesc{1,0}, Usage
  RENDER_TARGET_OUTPUT(0x20), BufferCount 2, Windowed, FLIP_DISCARD(4), Flags ALLOW_MODE_SWITCH(2).
- calloc(150,8) and copy the vtables: device 0x160 bytes, queue 0x98, alloc 9 entries, list 0x1e0, swapchain 0x90.
- MH_Initialize, release all objects, destroy the window and unregister the class, then return 0.
- The strings ".\d3d12.dll", ".\d3d12on7\d3d12.dll", ".\12on7\d3d12.dll", "d3d12.dll" are **not** used by kiero. They
  belong to imgui_impl_dx12 `CreateDeviceObjects` (0x1800e48e0), which loads D3D12SerializeRootSignature (stock 1.90.1).

### Hook<Sig, N> template (TekkenOverlayCommon::DataAccess) [C]
State is **static per instantiation**, stored in globals (shown here for Present, N=1):
`preSig` 0x180186500, `postSig` 0x180186508, `getResult` std::function 0x1801864c0, `ownerConnMap`
std::map<owner*, vector<int>> 0x180186520, `enableMode` 0x1801865c0, `callOriginal` 0x1801865c4,
`original/target` 0x1801865c8/0x1801865d0, `created` flag 0x1801865d8, instance counter 0x1801865dc.
For ECL the globals are 0x180186490 (pre), 0x180186498 (post), and 0x1801865a0..bc. For ResizeBuffers they are 0x180186570/578 and 0x1801865e0..fc.
```
Hook(target, int enableMode, bool callOriginal, std::function getResult):   // Present ctor 0x180084000
  if (created) throw runtime_error("Can't create the same hook two times");
  if (!callOriginal && returnType != void && !getResult)
      throw runtime_error("When the return type is non-void, getResultToReturnFunction must be provided, if you
        want the hook to not call the original function.Otherwise, the hook doesn't know how to get the result and
        can't return");
  store enableMode, callOriginal, getResult; target = original = fn
  MH_Initialize();                                   // FUN_1800e9dd0 (idempotent)
  while (MH_CreateHook(target, Detour, &original) != MH_OK) {}   // FUN_1800e9fe0, busy-retries
  ++counter; created = true;
Detour (Present 0x180084280, ECL 0x180083bc0, Resize 0x1800849b0):
  preSig.emit(args...)
  r = callOriginal ? original(args...) : getResult(args...)
  postSig.emit(args...)
  return r;
AddPreListener/AddPostListener(owner, fn):  (0x180081ec0, 0x1800820b0, 0x1800823e0, 0x1800830a0)
  id = sig.connect(fn); ownerConnMap[owner].push_back(id);
  if (enableMode == 1) MH_EnableHook(target);        // FUN_1800eaae0 -> EnableHookLL(target,TRUE): lazy enable
RemoveListener(owner, id)  (0x180082a10 / 0x180082bb0): disconnect + erase  [details L]
```
### Dispatcher listeners [C]
- **OnExecuteCommandLists** 0x180082070: `if (!this->queue) this->queue = queue;` then removes its own ECL listener
  (`eclHook.Remove(this,+0xe0)` via 0x1800832f0). The first queue seen is captured, which may not be the game's
  DIRECT queue [?].
- **OnFirstPresent** 0x180082590 (post-Present). This only runs once the queue has been captured:
  1. swapChain->GetDesc, copied to +0x38. Error: "ERROR: swapChain->GetDesc".
  2. GetDevice(IID_ID3D12Device). Error: "ERROR: swapChain->GetDevice".
  3. CreateCommandAllocator(DIRECT). Error: "ERROR: D3D12Device->CreateCommandAllocator".
  4. frames.resize(BufferCount), with every alloc set to the same allocator.
  5. CreateCommandList(0,DIRECT,alloc,NULL) then Close. Errors: "ERROR: D3D12Device.CreateCommandList" and "...->Close".
  6. CreateDescriptorHeap{type CBV_SRV_UAV(0), NumDescriptors=BufferCount, flags SHADER_VISIBLE(1)} into +0x98.
  7. FUN_180082f80: CreateDescriptorHeap{RTV(2), BufferCount, flags 0, nodeMask 1} into +0xa0. Error: "ERROR: D3D12Device->CreateDescriptorHeap".
  8. inc = GetDescriptorHandleIncrementSize(RTV). For each i: GetBuffer(i), CreateRenderTargetView(buf,NULL,h), h += inc.
  9. presentHook.Remove(+0xc0).
  10. sigInitialized.emit(sc,sync,flags), which runs **Stage B**.
  11. +0xc4 = presentHook.AddPreListener(0x180083250, which emits sigRender(+0x08)).
  12. +0xc8 = presentHook.AddPostListener(0x1800832a0, which emits sigPostPresent(+0x10)).
  13. Any failure gives MessageBoxA(NULL, text, NULL, 0) and the overlay stays uninitialized.
- **OnResizeBuffers** 0x180082250 (pre). Hook has callOriginal=false:
  1. Release every frames[i].backBuffer.
  2. hr = original ResizeBuffers(...) (direct call), stored at +0x120. This is what getResult returns.
  3. Recreate the RTVs exactly as in step 8 above. The SRV heap and ImGui are not recreated.

### Per-frame rendering: RenderFrame 0x18003e7e0 (on sigRender = before original Present) [C]
```
ImGui_ImplDX12_NewFrame(); ImGui_ImplWin32_NewFrame(); ImGui::NewFrame();
MainWindow::Draw()  (0x18003ea70)
for f in this->extraDrawCallbacks(+0x80..+0x88, 0x40 each): f()   // notifications, logger, etc.
ImGui::Render();
i = swapChain->GetCurrentBackBufferIndex();             // vtbl 0x120/8 = 36
frames[i].alloc->Reset();                               // shared allocator, no fence (!)
barrier {TRANSITION, back buffer, ALL_SUBRESOURCES(0xffffffff), PRESENT(0) -> RENDER_TARGET(4)}
list->Reset(alloc, NULL); list->ResourceBarrier(1,&b); list->OMSetRenderTargets(1,&frames[i].rtv,FALSE,NULL);
list->SetDescriptorHeaps(1,&srvHeap); ImGui_ImplDX12_RenderDrawData(ImGui::GetDrawData(), list);
barrier RENDER_TARGET -> PRESENT; list->ResourceBarrier; list->Close();
queue->ExecuteCommandLists(1, &list);
```

---------------------------------------------------------------------------------------------------
## 4. ImGui setup details
- Context, fonts and backends are set up in Stage B (0x18003bac0). Font atlas order: [0] ProggyClean default
  ("ProggyClean.ttf, %dpx" string is stock), [1] `fonts\game-information.ttf` @ **256 px**.
- `fonts\ui.ttf`: DefaultFontChanger (0x1800194c0) runs one-shot on dispatcher sigPostPresent(+0x10), and only
  when its Enabled setting is true [L]:
  1. AddFontFromFileTTF(<assets>\fonts\ui.ttf, (float)FontSize), where FontSize defaults to 20 in the yaml.
  2. Set io.FontDefault (io+0x40) to the new font.
  3. Fonts->Build().
  4. ImGui_ImplDX12_InvalidateDeviceObjects() (0x1800e4eb0), which forces the font texture to be recreated.
- `logs.ttf` exists in assets/fonts but is **not referenced** by the DLL (no string).
- Descriptor heaps: SRV heap with BufferCount descriptors (shader visible). ImGui uses slot 0 for fonts. There is one RTV per back buffer.
- imgui.ini: only the stock default `io.IniFilename="imgui.ini"` (0x1800aaa50) was found. No override was seen [?].
  The file would be written to the game's CWD.
- Style: no StyleColors*/custom style call was found in the init path [?]. MainWindow pushes
  Header/HeaderHovered/HeaderActive (ImGuiCol 0x15/0x16/0x17) = (0,0.4,0,1) green for the selected nav item.

---------------------------------------------------------------------------------------------------
## 5. WindowProcedureHandler (0x18007bf00 ctor) [C]
Fields: +0x00 sigMessage(hwnd,msg,wp,lp), +0x08/+0x10 sp MainWindow, +0x20 HWND, +0x28 oldWndProc,
+0x30 oldUserData.
- Install 0x18007c0b0 does two things:
  - `old=SetWindowLongPtrA(hwnd, GWLP_USERDATA(-21), this)`
  - `oldProc=SetWindowLongPtrA(hwnd, GWLP_WNDPROC(-4), 0x18007c100)`
- Restore 0x18007c060 (called from OnD3D12Uninitialized) reverses this: it sets GWLP_USERDATA and then GWLP_WNDPROC back.
- WndProc 0x18007c100 does `self = GetWindowLongPtrA(hwnd,-21)` and then calls `0x18007c140`:
```
sigMessage.emit(hwnd,msg,wp,lp);
if (mainWindow->visible) {
   // blocked set, initialized from table @0x1801238a0 (12 dwords)
   if (msg in {0x200 MOUSEMOVE,0x201 LBTNDOWN,0x203 LBTNDBLCLK,0x204 RBTNDOWN,0x206 RBTNDBLCLK,
               0x207 MBTNDOWN,0x209 MBTNDBLCLK,0x20A MOUSEWHEEL,0x20B XBTNDOWN,0x20D XBTNDBLCLK,
               0x78 (sic), 0xFFFFFFFF (sic)}) return 0;     // bitmask 0x2edb over msg-0x200 (<0xe)
}
return CallWindowProcA(oldProc, hwnd,msg,wp,lp);
```
  Button-UP messages and keyboard messages are **not** blocked. The 12-entry table is copied to a 0x30-byte heap
  block and freed again on every call while the menu is open (wasteful, but not a leak). 0x78 and 0xFFFFFFFF are
  really in the table and are checked separately after the bitmask test [C, 0x18007c140].
- OnWndProcMessage 0x18003e730 (subscribed to sigMessage):
```
if (GetAsyncKeyState(VK_F1 /*0x70*/) & 1) {      // toggle key = F1, edge-detected via low bit
   if (mw->visible) { mw->visible=false; mw->sigHidden(+0x10).emit(false); }
   else             { mw->visible=true;  mw->sigShown(+0x08).emit(true); }
}
ImGui_ImplWin32_WndProcHandler(hwnd,msg,wp,lp);   // FUN_1800e5c20; result ignored
```
- Cursor: ShowCursor(FALSE) once at ImGui init. SetCursor/SetCursorPos are only called inside imgui_impl_win32.
  ClipCursor is never used.

---------------------------------------------------------------------------------------------------
## 6. MainWindow / View layer: MainWindow::Draw 0x18003ea70 [C]
```
if (!visible(+0x30)) return;
fs = GImGui->FontSize (current font size)
SetNextWindowPos((display - fs*(64,36))*0.5, ImGuiCond_FirstUseEver /*4*/)   // consts @0x180121850/60
SetNextWindowSize(fs*(64,36), ImGuiCond_FirstUseEver)
if (Begin("Settings")) {
   static float navW = fs*16 (once)                                   // @0x180121870
   BeginChild("navigation", (navW, -footerH), border=true)
     for i, sec in sections(+0x18..+0x20, 0x60-byte {std::string name; ...; std::function draw @+0x38/0x58}):
        if i==selected: PushStyleColor(Header*, (0,0.4,0,1)) x3
        if Selectable(sec.name /* "null" if empty */) selected=i     // static int @0x180171610
        if i==selected: PopStyleColor x3
   EndChild; SameLine(0,-1);
   InvisibleButton("splitter", (8, h)); if active: navW += io.MouseDelta.x, clamp to [64, avail-..]
   SameLine; BeginChild("details",(0,h),true); sections[selected].draw(); EndChild
   Separator(); if (Button("Save")) sigSave(+0x00).emit();           // -> SaveAllSettings
}
End();
```
- The window title is **"Settings"**. "Tekken Overlay" only appears in the Credits/version string
  ("Tekken Overlay 7.5.11-8.3.00.00-2 [...]", 0x180077bb0).
- There are only two sections, "Display Settings" and "Misc". Their page views draw the per-mod View classes
  (DefaultFontChangerView, FPSUnlockerView, PerformanceStagesSettingsView, ModBaseView, NetworkLagView,
  AddConsoleModSettingsView, DisplaySettingsView, …) inside group panels. Help markers are a normal
  `Text("(?)")` followed by `if IsItemHovered: BeginTooltip; TextUnformatted(..)`. The full UI is in `ui.md` [C].
- DonationNotification (draw 0x180053760) opens a window titled "Donation" with this text: "We've noticed you've been
  enjoying the Overlay for some time now. ..." It has three buttons:
  - "Donate": ShellExecuteA to a PayPal URL, then NotificationWasAlreadyShown=true and save.
  - "Remind me later": NotificationWasAlreadyShown=false, LastTimeWindowShown=now (Unix seconds), and save.
  - A third close path [?].

---------------------------------------------------------------------------------------------------
## 7. SettingsManager (ctor 0x1800461f0; Save 0x1800862b0) [C/L]
- File: `GetModuleDir() / L"Tekken8OverlaySettings.yaml"`, loaded with YAML::LoadFile (0x1800e7110) into a
  YAML::Node held by the manager (node at +0x28..+0x38). A missing file results in an empty node [L].
  `PatternsCache.yaml` and `memory-addresses-cache.yaml` belong to the pattern subsystem (not covered here).
- The top-level map keys are fully qualified class names, for example `Tekken8Overlay::BusinessLayer::FPSUnlocker` and
  `TekkenOverlayCommon::BusinessLayer::FPSUnlocker`. Each module reads its sub-map in its ctor and writes it in its
  SaveSettings.
- **When saved:**
  - (a) The "Save" button (MainWindow sigSave) runs SaveAllSettings 0x18003e080. That calls 9 module serializers
    (0x18005cc30, 0x18005d100, 0x18005db30, 0x18005e530, 0x18005e820, 0x18005ec80, 0x1800609c0, 0x180060e20,
    0x1800680e0) and then `SettingsManager::Save` (std::ofstream, emits YAML).
  - (b) DonationNotification button handlers.
  - (c) The usage-time updater 0x180053010.
  - Settings are not saved automatically on exit.
- Top-level scalars:
  - `OverlayTotalUsageTime` (int seconds). Read at DonationNotification ctor and stored at +0x20. The updater 0x180053010
    (subscribed to a signal of the object at Tekken8Overlay+0x30, probably the menu-hidden or tick signal [?]) does
    `total += (now_ticks - startTicks(+0x28))/1e7`, writes it back to the yaml, and calls Save.
  - `LastTimeWindowShown` (int Unix seconds).
  - `NotificationWasAlreadyShown` (bool).
- **Donation popup condition** (end of ctor 0x180052950):
```
show = !NotificationWasAlreadyShown(default false -> true)
       && OverlayTotalUsageTime/3600 > 4             // magic 0x48d159e26af37c05>>10 == /3600  => >= 5 hours
       && now_100ns - LastTimeWindowShown*1e7 > 0x58028e44000   // 6.048e12 = 7 days
```

---------------------------------------------------------------------------------------------------
## 8. Shutdown / unload [C]
- There is no hotkey for unloading. The only FreeLibraryAndExitThread is in the "Game changed" failure path.
- DLL_PROCESS_DETACH resets g_overlay. ~Tekken8Overlay (0x18003aad0) then runs inside DllMain (loader lock held):
```
dispatcher->RequestD3D12Uninitialization()          // 0x1800829c0
    presentHook.Remove(this,+0xc4); presentHook.Remove(this,+0xc8);
    +0xcc = presentHook.AddPostListener(OnUninitPresent 0x180082ef0)
start = now; while (!dispatcher->uninitDone(+0xf8)) {  // 0x180083490
    if (now-start > 100999999 ns) goto release;        // ~101 ms timeout
    sleep_for(10 ms) }
sleep_for(100 ms)
release: reset all shared_ptr members (reverse order)
```
- OnUninitPresent 0x180082ef0 runs on the render thread at the next Present:
  1. sigUninitialized.emit(), which runs **OnD3D12Uninitialized** 0x18003b770:
     - WindowProcedureHandler::Restore
     - ImGui_ImplDX12_Shutdown (0x1800e5790) and ImGui_ImplWin32_Shutdown (0x1800e5920)
     - ImGui::DestroyContext
     - disconnect the gateway subscriptions, then release the module/view sps (+0x38,+0x48,+0x78,+0x180,+0x190,+0x110,...)
  2. Release the back buffers.
  3. `kiero::shutdown()` (0x1800eb550), which calls MH_DisableHook(MH_ALL_HOOKS) and frees the methods table.
     MH_RemoveHook/MH_Uninitialize are **not** called.
  4. uninitDone = true.
- The game-thread UE hooks (GameMode tick etc.) are not explicitly removed. They stay disabled only through
  MH_DisableHook(ALL) [L].

## Key function index
```
0x180032800 DllMain                 0x180032730 InitThread            0x180038170 Tekken8Overlay ctor
0x18003aad0 ~Tekken8Overlay         0x18003a070 WaitForGameReady      0x18003a3c0 OnGameTick_WaitForMenus
0x18003bac0 OnD3D12Initialized      0x18003bd80 FinishInitializingOverlay 0x18003b770 OnD3D12Uninitialized
0x18003e7e0 RenderFrame             0x18003ea70 MainWindow::Draw      0x18003e730 OnWndProcMessage (F1)
0x18003e080 SaveAllSettings         0x18007eef0 InitModuleName        0x180086400 InitLogging
0x18007fb30 GetModuleDir            0x18007f4a0 FindAssetsFolder      0x18007ff50 AssetPath(rel)
0x1800803f0 LoadFontFromAssets      0x1800456f0 Dispatcher ctor       0x180081b90 RequestD3D12Initialization
0x1800829c0 RequestD3D12Uninit      0x180082590 OnFirstPresent        0x180082250 OnResizeBuffers
0x180082070 OnExecuteCommandLists   0x180082ef0 OnUninitPresent       0x180084000 Hook<Present> ctor
0x180084280 Present detour          0x180083bc0 ECL detour            0x1800849b0 ResizeBuffers detour
0x18007bf00 WndProcHandler ctor     0x18007c0b0 Install               0x18007c140 WndProc body
0x1800461f0 SettingsManager ctor    0x1800862b0 SettingsManager::Save 0x180052950 DonationNotification ctor
0x1800eacc0 kiero::init             0x1800eb550 kiero::shutdown       0x1800e9fe0 MH_CreateHook
0x1800e9dd0 MH_Initialize           0x1800eaaf0 EnableHookLL(t,en)    0x18007d0c0/d320/d3f0 signal connect/disconnect/emit
```
