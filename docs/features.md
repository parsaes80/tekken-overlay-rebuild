# Tekken8Overlay.dll: game feature mods (reverse-engineering report)

Scope: the game-facing "mods" (FPS, input lag, FOV, interpolation, show flags, console, display
settings, performance stages, credits/donation/font, debug). Addresses are VAs in the DLL (image base
0x180000000). `dll.c` is the Ghidra decompile. Confidence markers: **[C]** confirmed from code, **[L]** likely,
**[?]** uncertain or guessed.

---------------------------------------------------------------------------------------------------
## 0. Infrastructure every mod depends on

### 0.1 Memory descriptors: patterns are HARDCODED, not read from MemoryDescriptors.yaml
Static initialisers `FUN_180032a70 … FUN_180037f50` build global descriptor objects
(`ObjectPointerDescriptor` / `FunctionPointerDescriptor`). Each one holds a byte pattern, the offset of the
rip-relative disp32 or E8 rel32 inside the match, and an optional chain of dereference offsets.
`FUN_180038790` (called from the main ctor `FUN_180038170`) resolves them all. Each result is stored as a
32-byte "MultiPointer" `{u8 tag; std::vector<{?,int64 off}> chain}` in a table at `0x180161000 + 0x20*i`.
`FUN_18007e9f0(out, mp, size)` walks the chain with an `IsBadReadPtr(ptr,size)` check at every step
(size 0x1010 is used for UObjects and 4 for scalars).

No code path reads the names in MemoryDescriptors.yaml. A PatternsCache.yaml file exists only as a scan cache.
The ordering and names below come from matching the patterns against the yaml.

| descriptor | resolved slot | pattern (offset) | meaning / used by |
|---|---|---|---|
| 0x180171070 / 090 | 0x180161000 / 020 | `4C 89 35 ?? ?? ?? ?? 41 88 5E 28` (3) | Player1/Player2 → TekkenGateway |
| 0x1801710b0 | 0x180161040 | `48 8B 35 … 48 8B 10` (3) | SelectedSide → TekkenGateway |
| 0x1801710d0 | 0x1801610c0 | `48 8B 3D ?? ?? ?? ?? E8 … F3 0F 10 04 1F` (3) | **FPSVariable** → FPSUnlockerGateway |
| 0x1801710f0 | 0x1801610e0 | `48 89 05 ?? ?? ?? ?? 48 85 C9 74 05 E8 … 48 8D 4D F8` (3) | **GEngine** (UEngine**) → UnrealEngineGateway, PerformanceStages |
| 0x180171110 | 0x180161100 | InputLag pattern | resolved but **unused** |
| 0x180171130 | DAT_180161c00 | `8B 02 4C 8B 0D` (5) | **GObjects** (FChunkedFixedUObjectArray*) |
| 0x180171150 | DAT_180161808 | `48 89 5C 24 10 48 89 74 24 18 57 48 83 EC 20 80 3D ?? ?? ?? ?? ?? 48 8B F2` | **FName::AppendString** (`FUN_1800062c0` wraps it) |
| 0x180171170 | 0x180161140 | `48 89 5C 24 ?? 55 56 57 41 54 … 4C 8B ?? 48 89 4C 24 ?? 45 33 ??` | hooked as `void(void*,void*,void*)` by TekkenGateway: "fight start" detector **[L]** |
| 0x180171190 | 0x1801611a0 | `48 89 5C 24 10 57 48 83 EC 20 48 8B F9 E8 ?? ?? ?? ?? 48 8B 87` | **AGameModeBase::Tick** (UnrealEngineGateway hook) |
| 0x1801711b0 | 0x1801611c0 | `48 8B 0D ?? ?? ?? ?? 48 85 C9 74 0A 48 8B 01 0F 28 C8` | **Tekken8 tick**, hooked as `void(double)` |
| 0x1801711d0 | 0x1801611e0 | StaticLoadObject | PerformanceStages |
| 0x1801711f0 | 0x180161200 | StaticLoadClass | unused |
| 0x180171210 | — | FindOrLoadClass (E8, off 1) | not stored in the table **[?]** |
| 0x180171230 | 0x180161240 | UWorld::SpawnActor | PerformanceStages |
| 0x180171250 | 0x180161260 | ULevel::InitializeRenderingResources | unused |
| 0x180171270 | 0x180161280 | `48 8B C4 48 89 58 18 55 56 57 48 81 EC 50` APlayerCameraManager::DoUpdateCamera | Interpolation |
| 0x180171290 | 0x1801612a0 | `48 81 EC 68 01 00 00 48 8B 89 A0 01 00 00 48 85 C9 74 71` AActor::SetActorLocationAndRotation | Interpolation |
| 0x1801712b0 | 0x1801612c0 | `48 85 D2 0F 84 49 07` USkeletalMeshComponent::PerformAnimationProcessing | Interpolation |
| 0x1801712d0 | 0x1801612e0 | UGameplayStatics::ProjectWorldToScreen | unused |
| 0x1801712f0 | 0x180161300 | `33 C0 48 89 01 80 61 32` FActorSpawnParameters ctor | PerformanceStages |
| 0x180171310 | 0x180161320 | SetInputLagIndexFromPing | unused |
| 0x180171330 | 0x180161340 | `E8 ?? ?? ?? ?? 89 46 ?? E8 ?? ?? ?? ?? 8B 88` (1 = call target) | **input-lag getter `int(InputLag*,int)`** → NetworkLag |
| 0x180171350 | 0x180161360 | UMaterialInstanceDynamic::Create | DebugModule (`FUN_180030090`) |
| 0x180171370 | 0x180161380 | FName ctor | `FUN_18002eb30` (PerformanceStages) |
| 0x180171390 | 0x1801613a0 | GetFrameData | unused |
| 0x1801713b0 | 0x1801613c0 | `48 89 5C 24 ?? 4C 63 D1` ("ApplyVideoMode" in yaml) = **ApplyViewMode(EViewModeIndex,bool,FEngineShowFlags*)** | EngineFlags |
| 0x1801713d0 | 0x1801613e0 | `48 8B C4 48 89 58 ?? 57 48 81 EC ?? ?? ?? ?? F6 41` CalculateProjectionMatrixGivenView | FOVChanger |
| 0x1801713f0…0x180171490 | 0x180161400…4a0 | five extra function patterns with no yaml name | unused by the mods in this report **[?]** |

There is also a "StructWithDynamicOffsets" pass in `FUN_180038790` (patterns such as
`48 8B 86 ?? ?? ?? ?? 48 39 86 ?? ?? ?? ?? 0F 85` at offset 3 and `48 C7 ?? ?? ?? ?? ?? 01 00 00 00 44 89 ?? …`).
It writes struct field offsets into globals `0x18016e2e0…0x18016e360`. `DAT_18016e364` (= 0xB0) and `DAT_18016e368`
(= 0xB8) are the UGameViewportClient offsets of ViewModeIndex and EngineShowFlags (EngineFlags mod). They are **not**
pattern-resolved: their only writers are the CRT static initialisers at 0x180001420 / 0x180001430
(`mov dword [g], 0xB0 / 0xB8`); every other xref is a read **[C]**.

Startup sanity check (`FUN_180038170`): if GEngine or FPSVariable fails to resolve, the DLL shows
`MessageBox("Game changed, now the Overlay has to be updated.")` and unloads.

### 0.2 UObject helpers (all reached through ProcessEvent)
- **GObjects walk** `FUN_1800762d0(name, castFlags)`: `for i in [0, NumElements(+0x14))`:
  `chunk = Objects[i>>16]` (NumChunks at +0x1c), `item = chunk + (i&0xFFFF)*0x18`, `obj = item->Object`.
  Keep the object if `(castFlags & ~obj->ClassPrivate(+0x10)->ClassCastFlags(+0xD8)) == 0`, then compare
  `AppendString(obj->NamePrivate(+0x18))` with `name`.
  `FindClass(name)` = `FUN_180076230` = the same walk with castFlags 0x20 (CASTCLASS_UClass).
  `FUN_180076440` matches on the full name (`FUN_1800765a0` builds "Class Outer.Name") instead.
  Example string: `"GameplayStatics Engine.Default__GameplayStatics"`.
- `FUN_180076260(index)` = GObjects index → object.
- **IsA** `FUN_180076b70(obj, cls)`: walk `obj->ClassPrivate`, then `->SuperStruct(+0x40)`.
- **GetAllObjectsOfClass** `FUN_180018fe0(_, outVec, cls)` = GObjects walk plus IsA.
  **GetAllActorsOfClass** `FUN_1800176c0(world, outVec, cls)` does the same through the world.
- Class getters are cached FindClass calls by name: GameplayStatics, KismetSystemLibrary (`FUN_180018d30`),
  KismetMathLibrary (`FUN_1800168b0`), PostProcessVolume (`FUN_1800190f0`), BP_CharacterLightController_C
  (`FUN_18001d750`), LightComponent, CameraComponent, LocalPlayer, Console, PolarisCharacterActor
  (`FUN_180018290`), PolarisStageWallActor (`FUN_1800179e0`), PolarisStageFloorActor, BP_BarrierCol1_C,
  PolarisEffectManager (`FUN_180031c90`), PolarisDramaManager (`FUN_180031ea0`), MaterialInstance,
  MeshComponent, SkeletalMeshComponent, StaticMeshActor, DirectionalLight, SceneComponent.
- **UFunction lookup** `FUN_180076ba0(cls, "ClassName", "FuncName")`, result cached.
- **UFunction call pattern** (for example `FUN_180073420`):
  ```
  fn->FunctionFlags(+0xB0) |= 0x400 /*FUNC_Native*/;
  obj->vtbl[77 /*DAT_180162810, ProcessEvent*/](obj, fn, &params);
  restore FunctionFlags;
  ```
  The static library calls go to the class CDO (`UClass+0x110` = ClassDefaultObject).
- Wrappers between 0x180071000 and 0x180076000: SceneComponent SetHiddenInGame (`71980`),
  SetVisibility (`71b30`), SetWorldScale3D (`71ce0`); K2_DestroyActor (`71e90`); SetActorHiddenInGame
  (`72020`) and SetActorHiddenInGame_Polaris (`721c0`); K2_GetActorLocation/Rotation;
  K2_GetComponentsByClass (`728a0`); PrimitiveComponent SetMaterial/GetMaterial/GetNumMaterials
  (`72a70/72c60/72e50`); SkeletalMeshComponent SetAllBodiesSimulatePhysics (`73030`) and
  SuspendClothingSimulation (`73230`); CameraComponent SetConstraintAspectRatio (`73420`);
  StaticMeshComponent SetStaticMesh (`735e0`); GameplayStatics GetPlayerController (`737d0`),
  IsGamePaused (`73b20`), SpawnObject (`73e40`); MaterialInstanceDynamic SetScalar/VectorParameterValue;
  KismetSystemLibrary ExecuteConsoleCommand (`745a0`), GetConsoleVariableIntValue (`747c0`), IsValid
  (`749d0`); KismetMathLibrary Conv_VectorToRotator, Cos, DegreesToRadians, FMod, Normal, **RLerp**
  (`75670`), Sin, Sqrt, **TLerp** (`75cc0`), **VLerp** (`75fd0`).
- Useful offsets **[C]**: `UEngine+0x9B8` = GameViewport; `UGameViewportClient+0x78` = World;
  `UGameViewportClient+0x40` = ViewportConsole; `UGameplayStatics::GetPlayerController(world,0)` =
  `FUN_1800026b0`.

### 0.3 Gateways, events and game-thread execution
- **UnrealEngineGateway** (`FUN_1800437f0` → `FUN_180043aa0` → `FUN_180043e80`). It takes the GEngine,
  GameModeTick and FNameCtor multipointers and installs `Hook<void(AGameModeBase*,float)>` on GameModeTick.
  - Pre-callback `0x1800445f0` fires signal[+0] with (GameMode, dt).
  - Post-callback `0x1800447d0` first runs `FUN_180044fc0`, which drains a mutex-protected queue of
    `std::function<void()>` (= **ExecuteOnGameThread**, enqueue = `FUN_180015ea0`), then fires signal[+8].
  Every engine mutation in the mods below is enqueued and runs inside AGameModeBase::Tick on the game thread.
- **TekkenGateway** (`FUN_1800469f0` → `FUN_18006ef10`). It takes Player1/2, SelectedSide, the
  0x180161140 function and Tekken8Tick, and installs:
  - `Hook<void(void*,void*,void*)>` on 0x180161140. Its callback `FUN_18006fec0` fires signal[+0]
    ("fight/match start") once both Player1 and Player2 multipointers are valid **[L]**.
  - `Hook<void(double)>` on Tekken8Tick, detour **`FUN_1800700d0`**, which decouples game logic from
    render rate (see section 4):
    ```
    dt = clamp(dt, 0, 10.0) * speed(+0x58, float)
    acc(+0x140, double) += dt
    while acc >= 1/60 (0.016666667):
        if active(+0x38):
            lastStepTimeNs(+0x148) = QPC → ns
            original(1/60)                 // trampoline DAT_1801719b8: one fixed 60 Hz game step
            signal[+0x20].fire(1/60)       // "gameplay step happened"
        acc += -1/60
    signal[+0x28].fire(dt)                 // every rendered frame
    ```
    When `+0x38` is 0, the loop drains `acc` without calling the original. I have not traced what sets `+0x38` **[?]**.
- Hooks use MinHook (MH_* strings) through the template `TekkenOverlayCommon::DataAccess::Hook<Sig,N>`
  (`"Can't create the same hook two times"`). A hook either runs a pre/post callback around the original or
  replaces it outright. The non-void case needs a `getResultToReturn` functor (see the error string
  "When the return type is non-void, getResultToReturnFunction must be provided…").

---------------------------------------------------------------------------------------------------
## 1. FPSUnlocker (+ FPSUnlockerGateway) **[C]**
Settings: `TekkenOverlayCommon::BusinessLayer::FPSUnlocker: {IsEnabled: true, FPS: 300}`.
UI: header "FPS Unlocker", checkbox "Enable custom FPS", int input `##maxFPSInputInt`, button "Set FPS".

Gateway: `FUN_180028dd0` (ctor), vtable vf1 `0x180029a60` (returns 1), vf2 SetFPS `0x180029a70`
(`movss [this+0x38], xmm1`, so FPS is stored as a **float**), vf3 IsAvailable `0x180029a80`.
- `+0x40`: FPSVariable multipointer, chain `[rip-global, 0, 0]` → a float.
- `+0x60`: a multipointer rebuilt from the resolved GEngine object; `+0x80` caches the `UEngine*`.
- It subscribes to TekkenGateway signals. Signal `+0x28` (fired every rendered frame) runs
  **`FUN_180029580`**:
  ```
  UEngine* e = this->engine;           // GEngine
  *(u8*)(e+0x9DC) &= ~0x40;            // clear one UEngine framerate bitfield bit (bSmoothFrameRate?) [?]
  *FPSVariable = fps;                  // float write through the chain (IsBadReadPtr size 4)
  *(float*)(e+0x9E0) = fps;            // UEngine float right after the bitfield (FixedFrameRate? or SmoothedFrameRateRange) [?]
  ```
  Signals +0/+0x10/+0x18 are forwarded to the business layer, which sets the policy: no write before the
  first fight, the user's FPS from fight start, and 60 FPS on signal +0x10. See `runtime-behaviour.md` §2.
- No `t.MaxFPS` or other console command is involved. The cap is overwritten by direct memory writes on
  every frame. FPSVariable is a float the engine reads in a `movss xmm0,[rdi+rbx]` sequence (very likely
  the backing storage of the frame-rate limit). It is refreshed each frame because the game resets it.
- The limiter is not patched. Game logic stays at 60 Hz through the Tekken8 tick hook (section 0.3), which
  is why higher render FPS needs the Interpolation mod to look smooth.

---------------------------------------------------------------------------------------------------
## 2. NetworkLag **[C]**
Settings `Tekken8Overlay::BusinessLayer::NetworkLag: {Enabled: false, InputLag: 0}`.
UI (`FUN_180057110`): header "Network Lag", int input `##InputLag` labelled "Input Lag: ", and this tooltip:
```
Allows user to lock input lag to any number at any connection.
Intended usage:
1. Play with offline input lag at up to 200 ping.
2. Increase input lag to 1 or 2 in offline games and at 5 bar connections(0-100 ping)
to better match input lag on PS5.
```
- Target: slot 0x180161340, pattern `E8 ?? ?? ?? ?? 89 46 ?? E8 ?? ?? ?? ?? 8B 88` (offset 1, so the
  E8 call target, signature `int __cdecl(Tekken8::Entities::InputLag*, int)`). The yaml "InputLag" data
  pattern is resolved but never used.
- Ctor `FUN_1800550d0`: creates `Hook<int(InputLag*,int),0>` with flags `(1, false)` = **replace the
  original**. Its result functor (lambda vf2 `FUN_1800554a0`) returns `*(int*)(NetworkLag+0x28)`, the locked
  input-lag value. The original is never called while the hook is enabled.
- Enable (`FUN_180055390`): `MH_EnableHook(DAT_180171640)`. Disable (`FUN_1800553b0`): `MH_DisableHook`.
  The flag is kept at `DAT_180171648`.
- Pseudocode: `int Detour(InputLag*, int) { return settings.InputLag; }`, active only while Enabled.

---------------------------------------------------------------------------------------------------
## 3. FOVChanger **[C]**
Settings `Tekken8Overlay::BusinessLayer::FOVChanger: {IsEnabled:false, PreserveYFOV:false,
UnlockAspectRatio:false, CameraAspectRatio:-1, WantedFOV:-1}`.
Object layout: +0x20 IsEnabled, +0x21 UnlockAspectRatio ("Black bars fix"), +0x22 PreserveYFOV,
+0x24 WantedFOV (float), +0x28 CameraAspectRatio (float).

- Hook: `Hook<void(FMinimalViewInfo*, EAspectRatioAxisConstraint, void*, void*),5>` on
  **CalculateProjectionMatrixGivenView** (slot 0x1801613e0), created in `FUN_180021990` with flags (1,1).
  The pre-call callback is **`0x180021d20`**:
  ```
  if (cfg.IsEnabled) {
     if (cfg.WantedFOV != -1.0f) {
        view->FOV (+0x30) = cfg.WantedFOV;
        view->bConstrainAspectRatio (bit0 of +0x4C) = !cfg.UnlockAspectRatio;
     }
     if (cfg.CameraAspectRatio != -1.0f)
        view->AspectRatio (+0x48) = cfg.CameraAspectRatio;
  }
  // then the original runs
  ```
- **Black bars fix** (UnlockAspectRatio checkbox, UI `FUN_180021d60`): on toggle, for every object of class
  `CameraComponent` it calls `UCameraComponent::SetConstraintAspectRatio(!checked)` through ProcessEvent.
- **Preserve Y FOV**: on toggle, for every `LocalPlayer` object it writes
  `*(u8*)(LocalPlayer+0xB8) = !checked`, i.e. `AspectRatioAxisConstraint` (0 = AspectRatio_MaintainYFOV,
  1 = MaintainXFOV). There is no formula of its own: UE's MaintainYFOV handling does the work.
- Other UI: float inputs "WantedFOV" (label at 0x1801361ca, "Locks FOV to the specified value",
  "Set to -1 to not apply it.") and "Camera Aspect Ratio" ("Set aspect ratio for the camera").
  Tooltip for PreserveYFOV: "Preserves vertical FOV…". Tooltip for UnlockAspectRatio: "Don't constraint
  aspect ratio to 16:9 and 21:9…".

---------------------------------------------------------------------------------------------------
## 4. Interpolation **[C]**
The full bone interpolation path, as implemented in the rebuild, is in `runtime-behaviour.md` §3.

Settings `Tekken8Overlay::BusinessLayer::Interpolation: {Enabled: true}`. UI "Enable Interpolation" with
tooltip "Enables interpolation of actors that need interpolation in-between gameplay updates: camera and
character actors".

Ctor `FUN_180058d00` → `FUN_1800231d0(this, TekkenGateway, UnrealEngineGateway, DoUpdateCamera,
SetActorLocAndRot, PerformAnimationProcessing, …)`.
- `+0x68` caches the GameplayStatics CDO and `+0x70` the KismetMathLibrary CDO (`UClass+0x110`).
- Hooks:
  1. `Hook<void(APlayerCameraManager*,float),1>` on DoUpdateCamera, callback **`0x180023e90`** (after the original).
  2. `Hook<bool(AActor*,FVector,FRotator*,bool,FHitResult*,ETeleportType),2>` on SetActorLocationAndRotation,
     **replaces** the original. Callback **`0x180024140`**; the result comes from the lambda
     `Interpolation::SetActorLocationAndRotationResultReturner` (reads the bool cached at +0x344).
  3. `Hook<void(USkeletalMeshComponent*,USkeletalMesh*,UAnimInstance*,bool,TArray<FTransform>&,
     TArray<FTransform>&,FVector&,void*,void*),3>` on PerformAnimationProcessing, callback **`0x180024480`**.
- Enable (`FUN_180023b30`) / Disable (`FUN_180023c80`) register and unregister the callbacks and two
  TekkenGateway signals:
  - signal[+0] (match start) → `FUN_180024a10` (re-initialise; see below);
  - signal[+0x20] (each 60 Hz step) → `0x180024c80`, which sets the "new gameplay frame" flags
    `+0x8C` (camera), `+0x120` (P1 actor), `+0x1B8` (P2 actor), `+0x260` (P1 mesh), `+0x2C0` (P2 mesh) to 1.

**Algorithm.** Render frames run faster than the 60 Hz game. For each tracked thing the mod keeps
`prev` (state at the last step), `target` (state the last step produced) and `out`.
```
alpha = clamp( speed(TG+0x58) * ((QPC_ns() - TG.lastStepTimeNs(+0x148)) / 1e9) / (1/60), 0, 1 )
if newStepFlag:                       // set by signal[+0x20] after a game step
    prev = target                     // shift
    target = value the game just produced
    newStepFlag = 0
out = Lerp(prev, target, alpha)       // location: KismetMathLibrary::VLerp
                                      // rotation: RLerp(prev,target,alpha,bShortestPath=true)
                                      // bones:    TLerp per FTransform
write out back into the engine
```
The mod renders a view between the last two game states. It always lags by up to one 60 Hz step, so this is
interpolation, not extrapolation.

- **Camera** (`0x180023e90`): skipped when `UGameplayStatics::IsGamePaused` is true. Works on
  `APlayerCameraManager+0x22D0..0x22FF` = CameraCachePrivate.POV Location (3 doubles at 0x22D0) and Rotation
  (3 doubles at 0x22E8). This object keeps prev at +0x90/+0xA8, target at +0xC0/+0xD8 and out at +0xF0/+0x108.
  The output POV is written back into the camera manager.
- **Actors** (`0x180024140`): applies only if the actor is the P1 (`+0x250`) or P2 (`+0x2B0`) character actor.
  The per-actor state block is at +0x120 or +0x1B8 (flag, prev loc/rot, target loc/rot, out). `FUN_180024230`
  replaces the incoming `FVector`/`FRotator*` with the interpolated values. Then the original
  `SetActorLocationAndRotation` (trampoline `DAT_18016e738`) is called and its bool is stored at +0x344.
  Other actors go straight to the original.
- **Bones** (`0x180024480` → `FUN_1800244e0`): only for the P1/P2 skeletal mesh component (+0x258 / +0x2B8).
  Resizes three per-character FTransform arrays (0x60 bytes each, double precision), shifts them on a new step
  and TLerps the output bone array (a stack argument of the hook, 5th or 6th parameter) in place.
- **Match start** (`FUN_180024a10`): copies the current POV from
  `GetPlayerController(world,0)->PlayerCameraManager (+0x350)` into prev/target/out. It then runs
  GetAllActorsOfClass(`PolarisCharacterActor`); `actor+0x7AC` holds the side index (0 = P1, 1 = P2). The actor
  is stored at +0x250/+0x2B0 and its mesh component (`FUN_180077170`, "GetMeshComponent") at +0x258/+0x2B8.
  The bone caches are initialised from `mesh+0x950`.
- The `Hook<void(double)>` asked about in the task belongs to TekkenGateway (Tekken8 tick, section 0.3). It
  provides the fixed 60 Hz stepping and the `lastStepTimeNs` timestamp the interpolation needs.

---------------------------------------------------------------------------------------------------
## 5. EngineFlags (show flags + view mode) **[C]**
Settings `Tekken8Overlay::BusinessLayer::EngineFlags` (ViewModeIndex default 3, plus one bool per flag).
UI header "Engine Show Flags": "Engine flags that allow to further control different engine rendering
features." and "Choose Unlit Mode and disable all checkboxes, except for Static and Skeletal Meshes for best
performance."

- Ctor `FUN_180049d80` → `FUN_18001e560(this, UnrealEngineGateway, ApplyViewMode fnptr)`.
  The fnptr is slot 0x1801613c0 = `void ApplyViewMode(EViewModeIndex, bool bPerspective, FEngineShowFlags*)`.
- Object reached: `viewport = *(GEngine + 0x9B8)` (UGameViewportClient). Pointers kept:
  `this+0x30 = viewport` and `this+0x38 = viewport + DAT_18016e368` (EngineShowFlags).
  The ViewModeIndex int is at `viewport + DAT_18016e364`. Both offsets are compile-time constants (0xB0 / 0xB8),
  see section 0.1 **[C]**.
- **View mode** dropdown ("View Modes", lambda in the EngineFlags ctor): it writes the int at
  `viewport+DAT_18016e364` and calls `ApplyViewMode(idx, true, showFlags)` **[L]**.
  "Restore To Defaults" (`FUN_18001f270`) calls `ApplyViewMode(3 /*VMI_Lit*/, 1, showFlags)`, sets
  ViewModeIndex = 3, and reloads the checkbox state from the flags (`FUN_18001eed0`).
- **Flag bits** (UI `FUN_18001f3d0`): the UI bools at this+0x40…0x8E map one-to-one onto bits of three
  32-bit words of the FEngineShowFlags. Order = the yaml key order:
  - **word+0 (bits 0..31):** PostProcessing, Bloom, LocalExposure, AntiAliasing, TemporalAA, AmbientCubemap,
    EyeAdaptation, GlobalIllumination, Vignette(8), AmbientOcclusion, Decals(10), OnScreenDebug,
    VisualizeNanite, VisualizeLumen, VisualizeSubstrate, VisualizeGroom, VisualizeVirtualShadowMap(16),
    PointLights, SpotLights, RectLights, DepthOfField(20), MotionBlur, CameraInterpolation, ToneCurve,
    SeparateTranslucency(24), ScreenPercentage, ReflectionEnvironment, Specular, ScreenSpaceReflections(28),
    LumenReflections, ContactShadows, RayTracedDistanceFieldShadows(31).
  - **word+4:** CapsuleShadows(0), VolumetricLightmap, IndirectLightingCache, TexturedLightProfiles,
    LightFunctions(4), NaniteMeshes, InstancedStaticMeshes, InstancedFoliage, InstancedGrass(8),
    DynamicShadows, Particles(10), SkeletalMeshes, Translucency, LOD, Lighting, DeferredLighting(15),
    StaticMeshes, Landscape, Fog, Game, BSP(20), LightShafts, Atmosphere, TextRender, Rendering(24),
    HMDDistortion, StereoRendering, DistanceCulledPrimitives, SkyLighting(28), Paper2DSprites,
    ScreenSpaceAO, DistanceFieldAO(31).
  - **word+8:** LumenGlobalIllumination(0), VolumetricFog, WidgetComponents, MediaPlanes, PathTracing(4),
    VisualizeCalibrationColor, VisualizeCalibrationGrayscale, VisualizeCalibrationCustom,
    LumenScreenTraces(8), LumenDetailTraces, LumenGlobalTraces, LumenFarFieldTraces, LumenSecondaryBounces,
    LumenShortRangeAmbientOcclusion, ShaderPrint(14).

  Code checked directly: Vignette = word0 bit 8, SeparateTranslucency = bit 24, SSR = bit 28,
  SkyLighting = word4 bit 28, ShaderPrint = word8 bit 14. The other positions follow from the sequential
  layout. Some yaml keys (GlobalIllumination, AmbientOcclusion, Translucency, LOD, Lighting, StaticMeshes,
  Fog, Game, BSP, Rendering, HMDDistortion, StereoRendering) have no checkbox in the UI, but their bits sit
  at those positions. Each checkbox does `word = (word & ~(1<<bit)) | (val<<bit)` directly on the live
  struct (render thread race accepted).

---------------------------------------------------------------------------------------------------
## 6. AddConsoleMod / ExecuteConsoleCommand **[C]**
Settings `TekkenOverlayCommon::BusinessLayer::AddConsoleMod: {Enabled: false}`. UI header "Console".

- **CreateConsole** (gateway vf3 `FUN_180056690`, run on the game thread through `FUN_180015ea0` → lambda
  → `FUN_1800567d0`):
  ```
  cls = FindClass("Console");
  con = UGameplayStatics::SpawnObject(cls, Outer = GameViewport);   // FUN_180073e40 via ProcessEvent
  this->console(+0x28) = con;
  GameViewport->ViewportConsole(+0x40) = con;
  ```
  This restores the UE "~" console that shipping builds strip.
  **DestroyConsole** (vf1 `FUN_1800565f0`, also on the game thread) sets `ViewportConsole = nullptr`.
  vf2 `FUN_180056680` clears the pointer directly.
- **UnrealEngineGatewayBase::ExecuteConsoleCommand(const std::wstring&)**: enqueues a lambda.
  Its body (`FUN_180018bb0`) is:
  ```
  FString cmd{ Data=wstr, Num=Max=wcslen+1 };
  world = GEngine->GameViewport(+0x9B8)->World(+0x78);          // FUN_180018c60
  pc    = UGameplayStatics::GetPlayerController(world, 0);
  UKismetSystemLibrary::ExecuteConsoleCommand(world, cmd, pc);  // FUN_1800745a0 → ProcessEvent on Default__KismetSystemLibrary
  ```
  There is no exec on the PlayerController and no UConsole involved.
- "A list of console commands you'd like to be applied at match start." is the **Custom Config** box
  (`##ConsoleCommands` multiline + "Apply") in the Display Settings view. It is persisted as
  `DisplaySettings.LastAppliedConfig`. `FUN_18001b320` splits the text on `'\n'`, converts each line to UTF-16
  and calls ExecuteConsoleCommand for each line. It is re-applied at every fight start **[C]**: `FUN_18001a980`, wired to TekkenGateway's fight-start
  signal, re-emits all DisplaySettings signals.

---------------------------------------------------------------------------------------------------
## 7. DisplaySettings **[C unless marked]**
Settings `Tekken8Overlay::BusinessLayer::DisplaySettings`. Ctor `FUN_1800198b0` subscribes handlers to the
model's signals. Handlers that touch the world are enqueued on the game thread.
The mod's object holds `+0x180 = UnrealEngineGateway`.

| setting / UI | effect |
|---|---|
| WantedGlobalIlluminationQuality (`FUN_18001ab50`), tooltip "Quality setting for the global illumination that the game doesn't let you alter normally." | `ExecuteConsoleCommand(L"sg.GlobalIlluminationQuality =" + to_wstring(n))` |
| WantedReflectionQuality (`FUN_18001ad60`) | `L"sg.ReflectionQuality =" + n` |
| WantedAAMethod (`FUN_18001b080`); options "Disable Anti-aliasing.", "Fast Approximate Anti-Aliasing.", "Temporal Anti-Aliasing.", "Multisample Anti-Aliasing. Only available on the desktop forward renderer.", "Temporal Super-Resolution." | `L"r.AntiAliasingMethod =" + n` (0 None, 1 FXAA, 2 TAA, 3 MSAA, 4 TSR) |
| WantedGlobalIlluminationMethod (lambda_4 `FUN_18001cdc0`) | for every **PostProcessVolume**: `*(u8*)(ppv+0x2FD) &= ~0x10` (clears the bOverride_DynamicGlobalIlluminationMethod bit in the volume's FPostProcessSettings so it cannot override the cvar **[L]**); then `"r.DynamicGlobalIlluminationMethod =" + n` (0 None, 1 Lumen, 2 SSGI; descriptions in the strings) |
| WantedReflectionMethod (lambda_5 `FUN_18001d2e0`) | for every PPV: `*(u8*)(ppv+0x2F9) &= ~0x04` (bOverride_ReflectionMethod **[L]**); then `"r.ReflectionMethod =" + n` (0 None, 1 Lumen, 2 SSR) |
| ShouldDisablePostProcessingVolumes | Disable (lambda_3 `FUN_18001cd00`): for each PostProcessVolume actor `*(u8*)(ppv+0x9CC) &= ~1` (bEnabled=false). Enable (lambda_2 `FUN_18001cc40`) sets the bit again. |
| ShouldDisableCharacterLights ("Disables lights that only affect characters.") | for each `BP_CharacterLightController_C` actor, on its three light components at +0x2A0/+0x2A8/+0x2B0 call `USceneComponent::SetHiddenInGame(bHide, bPropagate=1)`. Disable passes 1 (lambda_7 `FUN_18001d900`), Enable passes 0 (lambda_6 `FUN_18001d630`). |
| ShouldApplyCustomCharacterLightingColor + WantedLightColor ("Custom Character Lighting Color", "Choose the color for lighting that only affects characters") | lambda_8 `FUN_18001da40`: for each BP_CharacterLightController_C, every element of its `TArray<FLinearColor>` at +0x358 (Num at +0x360) = WantedLightColor (RGBA float) |
| ShouldDisableOtherLights ("Disables all other lights(doesn't disable character lights).") | lambda_10 `FUN_18001dde0`: all `LightComponent` objects except the character-controller lights get `SetVisibility(false)`. They are remembered in a vector at +0x1B0. Enable (lambda_9 `FUN_18001dbe0`) calls `SetVisibility(true,0)` on the remembered ones that still exist. |
| ShouldDisableHUD ("Hide All HUD Elements") — **rebuild-only, not in the original** | `HudHider::Update` (`overlay/mods/HudHider.cpp`). A `UserWidget` is HUD when its class or a parent class name contains one of `HudClassWords` (`hud`, `gamemessage`, `buttonhelp`, `controlguide`, `guide_button`, `ragearts`, `matchinfo`, `replayinfo`, `replaycontrol`, `combochallenge`, `counterpractice`, `storyiw`, `suppressiongauge`, `wbp_ui_practice_`, or exactly `PolarisUMGPractice`), and no class in the chain contains one of `NotHudWords` (`menu`, `option`, `dialog`, `fader`, `arrowbutton`, `wbp_ui_op_`). That covers the fight HUD (`WBP_UI_HUD_*` on native `PolarisUMGHud*`), the banners (`WBP_UI_GameMessage_*` on `PolarisUMGGameMessage`), prompts (`PolarisUMGButtonHelp`, `PolarisUMGControlGuide`, `WBP_UI_Guide_ButtonList_C`), and practice / replay overlays; it leaves `PolarisUMGOptionHUD` (the Options page) and all menus. `ScanForWidgets` reads 4096 GObjects slots per tick (memory reads only; ~150k objects, so a full pass takes well under a second). It tracks a matching widget by slot unless its `Outer` chain already contains a HUD widget (a designer-placed child is hidden with its parent), which keeps the per-tick work to the top-level widgets. Every tick each tracked widget that is still alive (its slot still holds it) and not yet transparent gets render opacity 0 via `Widget::SetRenderOpacity`; children inherit it. Opacity rather than `SetVisibility(Hidden)`: hidden widgets stop ticking, so HUD intros the game started while hidden (round/fight start, loading screens) froze at their transparent first frame and the health bars stayed invisible after restoring, even though the top-level widgets read back visible at opacity 1. The per-tick check reads `UWidget::RenderOpacity` straight from memory once its offset is learned (the float that changed from the old opacity to 0 in the first three widgets hidden; the first 64 reads are cross-checked against `Widget::GetRenderOpacity`, and any mismatch falls back to the engine call). Measured with per-widget engine calls: ~139 widgets tracked, 300–380 µs per frame; unticking restores what was replaced, reads each widget back to check the restore took effect, retries the ones that did not for up to 2 s, and logs `HUD shown again: restored N, M changed by the game, …`. It runs on the Tekken tick (every frame, also while paused), not the GameMode tick, and only acts inside a fight: from 1 s after fight start until the fighters are gone (the HUD is shown again between fights so the game can set it up). Changing the HUD during loading screens and fight setup left parts of it stuck. With `fps-diag`, every widget class seen is logged once (`[fps-diag] widget class … (HUD)`) plus a per-pass `HUD scan` summary. **Rejected:** listing viewport widgets with `WidgetBlueprintLibrary::GetAllWidgetsOfClass`. Its out-array came back with invalid pointers, and the next `ProcessEvent` on them crashed the game (the crash dumps show a call through a heap "vtable" in `CallFunction`). Exe research: there is no global switch. `LobbyUIManager_Chat::HideUI` covers lobby chat only. `PolarisBlueprintLibrary::IsDisableBattleHUD` is a shipping stub returning false (`0x140a5ff20`). The `*ButtonHelp*` library functions are per-screen. `ShowHUD`/`bShowHUD` only affect AHUD canvas drawing. |
| ShouldDisableUpscaling ("Disables upscaling to the set resolution…") | true: `"r.Upscale.Quality =0"` (`FUN_18001b620`); false: `"r.Upscale.Quality =1"` (`FUN_18001b760`) **Not in the rebuild:** it picks the filter of the final stretch (0 nearest, 1 bilinear, engine default 3), it disables nothing. |
| ShouldDisableBakedInLighting ("Disables baked-in light maps… Gets activated when new map is loaded.") | Only toggles the global byte `0x18016e460` (`0x18001b600` → 0, `0x18001b610` → 1). Nothing reads it in this build, so it is effectively a **no-op [L]**. The ULevel::InitializeRenderingResources pattern is resolved but unused. |
| OLEDFix | the "Credits OLED Fix" checkbox in this view; forwards to Credits (section 9) |
| LastAppliedConfig | "Custom Config" console-command list (section 6) |

The ASCII strings `"r.ReflectionMethod 0/1"` and `"r.DynamicGlobalIlluminationMethod 0/1"` belong to
DebugModule::EnableLumenCheckboxChecked (`FUN_1800162e0`), not to DisplaySettings.

---------------------------------------------------------------------------------------------------
### Rebuild notes for sections 3, 7 and 8 (2026-11-28, checked against the installed game)
- Reflection data in the game's exe confirms `FMinimalViewInfo` (FOV +0x30, AspectRatio +0x48, constrain +0x4C),
  `PostProcessVolume::bEnabled` (+0x9CC), both override bits and `bDisableClothSimulation` (+0xAAA). All 79 packed show
  flags match `ShowFlagNames`.
- `PolarisEffectManager` is not a base class: the Common, Character, Stage, Item and Interaction effect managers all derive
  from `Actor` directly, so the original's Disable Effects destroys only one of six.
- The projection function limits FOV to `max(FOV, 0.001)` with no upper limit.
- The view uniform code reads `polaris.light.CharacterMain{R,G,B}` and `CharacterEnv{R,G,B}`. The game sets them per
  stage (0.9 1.0 0.8 seen), so the mod leaves them alone.
- `BP_CharacterLightController_C` as logged in the game: `LightChannelsDummy_1` +0x2A0, `SpotLight_Front` +0x2A8,
  `SpotLight_BackLeft` +0x2B0, `SpotLight_BackRight` +0x2B8, `LightColor` +0x350, `LightColorCurrent` +0x360. The original's
  +0x2A0/+0x2A8/+0x2B0 and +0x358 are therefore 8 bytes off: one light is missed and the color is never written.
- `MainLightDirectionSceneComponent` (+0x3F0) points at the stage's main light, so only lights owned by the controller count.
- The character spotlights are on lighting channel 1 only (inactive controllers: none). Every lit stage material found
  that they still reach is translucent water (blend mode 2, volume translucency lighting), which ignores channels. So the
  mod hides these lights by taking them off all channels, and "Disable Water Lighting" (rebuild-only) clears `bAffectTranslucentLighting`. A custom color
  also colors the water: one light has one color, and the mod adds no lights.
- The aspect ratio only has an effect on a constrained camera (or with Preserve Y FOV), so the mod sets the constrain bit.

### Online matchmaking (no mod; notes for the netcode)
- A fiber runs a state machine once per gameplay step: `run(machine, result, state, task)`, game RVA 0x5c0aef0 in build
  1796739071, pattern `48 89 5C 24 18 4C 89 4C 24 20 48 89 54 24 10 55 56 57 41 54 41 55 41 56 41 57 48 83 EC 40 45 8B F8 48
  8B F9 4C 8B 01 49 8B 40 08 49 8B C8 80 78 19 00`. States 0 idle, 1-3 searching, 4 matched, 5 connecting (20 s limit), 6
  syncing (14 s limit), 7 confirm, 8 and 9 going to the match, 10 tearing a session down. State objects are
  `{destroy, enter, update, event}`; `enter` runs on the first step after a change.
- The machine is `std::map<int, State*>` at +0, a queue of events at +0x10, the current state at +0x28 and whether it is set
  at +0x2c. Each step runs `enter` if the state changed, then hands the queued events to the state, then runs `update`.
- Starting a search does nothing unless the state is 0; cancelling in state 5 or later only sets a flag.
- State 10 has no limit. `enter` clears `Done` (+8) and destroys the session; event 10 sets it; `update` then goes to state 3.
- Before build 1796739071 events went to the state at once, so one that came before `enter`, or to the previous state, was lost
  and the game waited forever ("Connecting to opponent"). In a 50-minute session (2026-11-29), 7 of 13 failed connections
  hung this way. The rebuild had a recovery that set `Done` itself. The event queue delivers such an event after `enter`, so
  the recovery was removed (not yet checked online; an event handed to state 5 in its last step would still be lost).

## 8. PerformanceStages (+ PerformanceStagesGateway) **[C]**
Settings `TekkenOverlayCommon::BusinessLayer::PerformanceStages` (all six default false).
UI header "Performance Tweaks". The UI shows only three of the six options: Simplified Stages, Replace All
Materials With Default Material and Disable Effects (`ui.md` §5).
The gateway ctor `FUN_180048780` takes GEngine, TekkenGateway, UnrealEngineGateway, SpawnActor,
FActorSpawnParameters ctor and StaticLoadObject. Each option runs at fight start as a lambda enqueued on the
game thread. FightExit (lambda_7) unsubscribes.

- **DisableEffects** (lambda_9 `FUN_180031b80`; "Removes effects from hits… Quick select stops working in T8
  with this option enabled."): for each actor of class `PolarisEffectManager`, if `!IsBadReadPtr(a,0x298)` and
  `(*(u8*)(a+0xB) & 0x30) == 0` (object-flag check, probably "not being destroyed" **[?]**), call
  `K2_DestroyActor`.
- **DisableCameraShakes** ("Removes some camera shakes such as in rage arts and on wall breaks."): the same
  procedure on `PolarisDramaManager` actors (lambda_10 `FUN_180031d90`).
- **ReplaceAllMaterialsWithDefaultMaterial** (lambda_11 `FUN_180031fa0`):
  `mat = StaticLoadObject(FindClass("Material"), null, L"/Engine/EngineMaterials/DefaultMaterial.DefaultMaterial", 0,0,0,1)`.
  Then for every `MeshComponent` object, for `i < GetNumMaterials()`: `SetMaterial(i, mat)`.
- **DisableAllLights** (lambda_12 `FUN_1800322d0`; "Disables all lights in the world."): every
  `LightComponent` gets `SetVisibility(false, true)`.
- **DisableClothPhysics** (lambda_13 `FUN_1800324a0`): every `SkeletalMeshComponent` gets
  `*(u8*)(c+0xAAA) |= 4` (cloth-disable bitfield **[?]**), then `SuspendClothingSimulation()`, then
  `SetAllBodiesSimulatePhysics(false)`.
- **CreateSimplifiedStage** (lambda_2 → `FUN_18002c410`; "Removes unnecessary objects from the level…" /
  "At the moment only some stages are supported."):
  1. `FUN_18002cde0` loads `/Engine/BasicShapes/Cube.Cube`, `/Engine/BasicShapes/Plane.Plane` and
     `/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial` through StaticLoadObject. It also builds
     FNames (FNameCtor).
  2. `FUN_18002d180` gets all actors and, through K2_GetComponentsByClass(SceneComponent), calls
     `SetVisibility(false,false)` on every component. Actors whose class name contains `"Manager"`,
     `"Controller"` or `"SunSkyPolaris_C"` are skipped.
  3. It collects `PolarisStageWallActor` and `PolarisStageFloorActor` actors (plus `BP_BarrierCol1_C`).
     For each one it spawns an `AStaticMeshActor` (`FUN_180030230`: SpawnActor with FActorSpawnParameters;
     mesh comp +0x298 Mobility=2; SetStaticMesh(Cube or Plane); SetWorldScale3D on root +0x1A0;
     SetVisibility(true)) that approximates the wall or floor using the actor's location, rotation and scale.
     Per-stage name tables (`FUN_180029c90`: `BP_PolarisWall_C ST01_Battle1_Geom_Base…BP_PolarisWall_South`,
     `ST05_…`, `ST12_…`, `ST15_…`, `ST16_…BP_PolarisWallBreakBalcony_2`, `BP_PolarisFloor_C ST11_…`) choose
     which walls get replaced. The exact geometry math is not traced **[?]**.
  4. It subscribes `FUN_18002e600` to the fight-exit event to clean up.

---------------------------------------------------------------------------------------------------
## 9. Credits, DonationNotification, DefaultFontChanger, DebugModule
- **Credits** (`FUN_180077940`): the name list `{"ParkourGrip", "CottonSock", "KulaGGin"}`, shuffled with
  an mt19937 (`FUN_180077bb0`/`FUN_1800787b0` show MT constants 0x9908B0DF). The OLED fix
  (DisplaySettings.OLEDFix, checkbox "Credits OLED Fix", tooltip "Starts to shift credits colors, so that
  credits don't get burned in on plasma, OLED and other types of displays…") makes CreditsView keep cycling
  the text colour over time instead of drawing a static colour. The exact hue-step constants are not
  extracted **[?]** (the rebuild uses its own hue cycle).
- **DonationNotification** (`FUN_180052950` ctor, `FUN_180053010` time accounting, `FUN_180053760` UI):
  - `OverlayTotalUsageTime += (now_ticks - start)/1e7` seconds, persisted to the yaml.
  - When the usage threshold is reached and `NotificationWasAlreadyShown` is false, it shows a popup with
    "We've noticed you've been enjoying the Overlay for some time now. … over $20000 worth of man hours …".
  - Buttons: "Donate" (`ShellExecuteA` "open" on
    `https://www.paypal.com/cgi-bin/webscr?cmd=_donations&business=tekkenoverlay%40gmail.com&currency_code=EUR`)
    and "Remind me later" (sets `LastTimeWindowShown` = now).
  - Threshold **[C]** (end of ctor 0x180052950, 0x180052eb3..0x180052ef3): `OverlayTotalUsageTime / 3600 >= 5`
    hours **and** `now_100ns - LastTimeWindowShown*1e7 >= 0x58028E44001` (just over 7 days), and the notification
    was not already shown. See bootstrap.md section 7.
- **DefaultFontChanger** (`FUN_1800471a0` load, `FUN_1800609c0` save): `{Enabled:false, FontSize:20}`.
  UI "Tekken Overlay UI Font Size" with `##DefaultFontSizeInputInt`, tooltip "Allows to change font size of
  Tekken Overlay UI". It rebuilds the ImGui font atlas from `fonts\ui.ttf` at the chosen pixel size
  (fallback "ProggyClean.ttf, %dpx").
- **DebugModule**: the code is compiled in (RTTI lambdas: LoadAssetsFromPath, DisplayWallCollisions (uses the
  BP_PolarisWall_* names), RemoveTekkenCharactersMaterials, MakeTekkenCharacterMeshesInvisible,
  EnableLumenCheckboxChecked (`"r.ReflectionMethod 1"`, `"r.DynamicGlobalIlluminationMethod 1"`, and `0`
  variants), SetMaterialDiffuseBoost (UMaterialInstanceDynamic::Create + SetScalarParameterValue)).
  The main composition root `FUN_18003bd80` never constructs a DebugModule (it has no `_Ref_count_obj2`), so
  it is **dead code** in this build. DebugLogger is constructed separately (ImGui log window).

---------------------------------------------------------------------------------------------------
## 10. Reimplementation checklist
1. Pattern-scan the patterns in section 0.1 and resolve rip-relative or E8 targets. Get GObjects,
   AppendString and GEngine.
2. Implement FindClass, GetAllObjectsOfClass, IsA, FindFunction and a ProcessEvent caller
   (vtable index 77; set FUNC_Native 0x400 temporarily).
3. Hook AGameModeBase::Tick and run a game-thread task queue in the post-callback.
4. Hook the Tekken8 tick `void(double)`: fixed 1/60 accumulator, a timestamp per step, and per-step and
   per-frame events.
5. Mods: FPS (per-frame float writes plus the GEngine bit/float), NetworkLag (replace the getter, return a
   constant), FOV (pre-hook on CalculateProjectionMatrixGivenView plus the CameraComponent/LocalPlayer
   toggles), Interpolation (VLerp/RLerp/TLerp between the last two 60 Hz states with
   alpha = Δt·60), EngineFlags (bit writes into viewport->EngineShowFlags plus ApplyViewMode), Console
   (SpawnObject(UConsole, GameViewport) → ViewportConsole), DisplaySettings (cvars through
   KismetSystemLibrary::ExecuteConsoleCommand plus actor/component edits), PerformanceStages (actor and
   component edits at fight start).

Open items **[?]**:
- exact meaning of UEngine+0x9DC bit 0x40 and the +0x9E0 float;
- TekkenGateway `+0x38` (active flag) and `+0x58` (speed) writers;
- the 5 unnamed function patterns 0x1801713f0–0x180171490;
- ~~how the DAT_18016e364/368 offsets are populated~~: resolved, constants 0xB0/0xB8 (section 0.1); e360 is pattern-resolved (details.md section 2);
- the Simplified-Stage geometry math;
- credit hue-step constants (the donation threshold is resolved, section 9).
