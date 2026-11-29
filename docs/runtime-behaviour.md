# Runtime behaviour: 60 Hz model, FPS unlocker, interpolation, settings application

These findings come from REA (Ghidra 12.1.2) on the original `Tekken8Overlay.dll`
(SHA-256 `723368d8…de78`) and from in-game diagnostics of the rebuild on game build TimeDateStamp `1787726436`.
Addresses are original-DLL VAs (image base `0x180000000`). Game addresses are `Polaris-Win64-Shipping.exe`
VAs (image base `0x140000000`).

Related documents:
- `features.md`: per-mod behaviour.
- `details.md`: exact offsets.
- `ui.md`: views.
- `codebase.md`: where all of this lives in the rebuild.

---------------------------------------------------------------------------------------------------
## 1. The fixed 60 Hz gameplay model (why "FPS unlocked" can still look like 60 FPS)

Tekken 8 gameplay always advances in fixed 1/60 s steps. The overlay hooks the Tekken tick
`void Tick(double dt)` at game RVA `0x2e15940`. That function is a thunk: `mov rcx,[g]; …; jmp [rax+0x10]`.
The hook runs the real tick from an accumulator:

```
TekkenGateway tick detour, original FUN_1800700d0, post-listener; the hook itself does not call the original
dt   = clamp(dt, 0, 10.0) * speed            ; speed (+0x58) = 1.0f, active (+0x38) = 1, never changed
acc += dt                                    ; +0x140
while acc >= 0.01666666753590107             ; (double)(1.0f/60.0f)
    if active: lastStepNs(+0x148) = QPC ns; original(STEP); signal[+0x20]()   ; "gameplay step"
    acc -= STEP
signal[+0x28](dt)                            ; "rendered frame"
```

**Measured in-game with the rebuild** (fps-diag log):
- rendered 125–255 fps (mostly 140–155)
- Tekken tick called once per rendered frame
- **gameplay steps exactly 60.0/s**

So unlocking FPS only gives more *rendered* frames. Without interpolation every gameplay state is shown 2–4
times and the game still *looks* like 60 FPS: before bone interpolation was added, the rebuild's FPS was
unlocked but the animation looked choppy. Interpolation (section 3) is what makes high FPS look smooth.

---------------------------------------------------------------------------------------------------
## 2. FPS unlocker

### 2.1 What gets written every frame (FPSUnlockerGateway, apply = `FUN_180029580`, on TekkenGateway signal +0x28)
```
UEngine* e  (gateway+0x80, from the GEngine multipointer)
*(u8*)(e + 0x9DC) &= 0xBF                 ; clear bit 0x40
*(float*)Resolve(FPSVariable MP) = fps    ; FUN_180029980, MP = [S, 0, 0] -> *(float**)S
*(float*)(e + 0x9E0) = fps                ; through MP FUN_18001eaf0(engine) = [engine] -> engine itself
```
- `fps` is stored at gateway+0x38. **It starts at 0** (gateway ctor `FUN_180028dd0`).

**What the "FPS variable" is.** It is the storage of the game's max-FPS console variable, almost certainly
`t.MaxFPS`. The game reads it in the code around game VA `0x1454825ca`:
```
mov rdi,[rip+X]          ; X = S, the static the overlay resolves (pattern "48 8B 3D … F3 0F 10 04 1F", +3)
IsInGameThread()/IsInParallelGameThread() ? idx = 0 : idx = rbx(=4)
comiss [rdi+idx], xmm9   ; value > 0 ? return value : return fallback (xmm6)
```
- This is UE's `TConsoleVariableData<float>` shadowed value: `[+0]` is the game-thread copy, `[+4]` the
  render-thread copy.
- The overlay writes only `[+0]`. That is enough, because the cap is read on the game thread.
- The diagnostics confirm it: before each write `[gt]` = 300.00 and `[rt]` = 60.00.

### 2.2 Business-layer policy (original)
- Gateway constructor `FUN_180028dd0` connects to four TekkenGateway signals:

  | TekkenGateway signal | handler | effect |
  |---|---|---|
  | +0x00 (fight start) | `FUN_1800294e0` | gateway signal +0x08 |
  | +0x10 | `FUN_180029530` | gateway signal +0x10 |
  | +0x18 | `FUN_180029530` | gateway signal +0x10 |
  | +0x28 (every frame) | `FUN_180029580` | apply (section 2.1) |

- `TekkenOverlayCommon::BusinessLayer::FPSUnlocker` (ctor `FUN_18007a3a0`) listens to the gateway:
  - **gateway +0x08** → `LAB_18007a520`: `SetFPS(this->fps)`
  - **gateway +0x10** → `LAB_18007a540`: `SetFPS(60.0f)` (constant at `0x1801237dc`)
  - destructor `0x18007a560` → `SetFPS(60.0f)`
  - `SetFPS` at `0x18007a5e0` stores the value; if enabled and the gateway is available, it forwards to
    gateway vf2.
- **In practice the original keeps the high FPS in menus too.** The 60.0 path (TekkenGateway signals
  +0x10/+0x18) therefore does not fire on a normal menu return, or fires rarely. What emits +0x10/+0x18 was
  never identified (no pattern-backed hook found for them; the FightExit/RoundEnd descriptors are empty).
- **The rebuild** (`FpsUnlocker::Apply`) writes the configured FPS every frame from the first
  frame on, which matches the original's observed behaviour.

### 2.3 Precise frame limiter (rebuild-only, default on)
Letting Unreal limit (`t.MaxFPS`) gives uneven frame times: it sleeps on the game thread for whole
milliseconds, measured from "now". Under Wine `Sleep` rounds to ~1 ms, so 144 fps comes out as a mix of
6/7/8 ms frames, and the pacing happens at the start of the game thread's frame instead of at Present.
With "Precise frame limiter (RTSS-style)" (`UsePreciseFrameLimiter: true`), `Apply` writes 1000 to Unreal's
cap so it never waits, and `FramePacer` limits to the configured FPS instead:
- Called from `D3D12Hook::BeforePresent`, after the overlay has drawn and immediately
  before the game's `Present`, on the presenting thread.
- Fixed schedule: `next += interval`; if a frame is more than one interval late, the schedule restarts from now
  (no burst of catch-up frames).
- Sleeps in `Sleep(1)` steps while the remaining time exceeds 1 ms + the measured worst recent `Sleep(1)`
  overshoot + 0.2 ms, then busy-waits on QueryPerformanceCounter. `timeBeginPeriod(1)` is requested.
- `tests/frame_pacer_test.cpp` (run by `zig build test`) simulates 0.5–4 ms of random work per frame at 144 fps
  under Wine: FramePacer averaged 6.944 ms with 0.003 ms stddev; a Sleep-based limiter like Unreal's averaged
  6.552 ms (152.6 fps, overshooting the target) with 0.295 ms stddev.
- With `fps-diag`, a `frame pacing` line every 5 s logs average, stddev, 1 % high and max frame time.
- **Restore (rebuild-only):** the game's own values (the `UEngine+0x9DC` 0x40 bit, `UEngine+0x9E0` and `t.MaxFPS`)
  are captured before the first write, and again whenever the game writes its own. Unticking "Enable custom
  FPS" or unloading the overlay puts them back wherever our value is still in place.

---------------------------------------------------------------------------------------------------
## 3. Interpolation (camera, actors, **bones**)

alpha = `clamp(speed * ((nowNs - lastStepNs)/1e9) / 0.01666666753590107, 0, 1)` (same QPC→ns routine as
section 1). The camera and actor paths call `KismetMathLibrary::VLerp/RLerp(shortestPath=1)`. The bone path
calls `TLerp(mode 0 = QuatInterp)`.

| path | hook target (pattern) | listener | state |
|---|---|---|---|
| camera POV | `APlayerCameraManager::DoUpdateCamera` `48 8B C4 48 89 58 18 55 56 57 48 81 EC 50` | post, `0x180023e90`; skipped while `IsGamePaused` | +0x90 prev, +0xC0 target, +0xF0 out; POV loc `+0x22D0`, rot `+0x22E8` |
| P1/P2 actors | `AActor::SetActorLocationAndRotation` `48 81 EC 68 01 00 00 48 8B 89 A0 01 00 00 48 85 C9 74 71` | replaces the original, `0x180024140` (calls the original itself, caches the bool at +0x344) | blocks +0x120 / +0x1B8 |
| **bones** | `USkeletalMeshComponent::PerformAnimationProcessing` `48 85 D2 0F 84 49 07` (game RVA `0x4db4170`, same as the original's PatternsCache) | **post**, `0x180024480` → `FUN_1800244e0` | blocks +0x260 (P1 mesh +0x258) / +0x2C0 (P2 mesh +0x2B8) |

### 3.1 Bone path, recovered this session
- **Hook signature** (from RTTI):
  `void(USkeletalMeshComponent*, USkeletalMesh*, UAnimInstance*, bool, TArray<FTransform>& OutSpaceBases,
  TArray<FTransform>& OutBoneSpaceTransforms, FVector&, FBlendedHeapCurve&, FMeshAttributeContainer&)`.
  It is `Hook<…,3>`.
- **Pre or post?** The hook's detour (around `0x18002716b`) emits the pre signal `0x18016e6e0`, calls the
  original through `0x18016e758`, then emits the post signal `0x18016e6e8`. The bone listener is attached to
  `0x18016e6e8` in `FUN_180024ff0`, so it runs **after** the engine evaluated the pose.
- **`0x180024480`** returns unless the TekkenGateway Player1 MP is valid (`FUN_180070310`). It matches the
  component against +0x258 (block +0x260) or +0x2B8 (block +0x2C0), then calls
  `FUN_1800244e0(this, block, OutSpaceBases)`. The array is the listener's stack arg `[rsp+0x30]` = first `TArray&`.
- **Block layout** (`char* b`):
  - `b[0]` new-step flag
  - `+0x08` `prev` std::vector<FTransform 0x60>
  - `+0x20` `target`
  - `+0x38` `out`
- **`FUN_1800244e0`:**
  ```
  n = OutSpaceBases.Num; resize prev/target/out to n (new entries zeroed)
  if b[0]: prev = target; target = copy of OutSpaceBases (FUN_180023090: TArray -> vector); b[0] = 0
  alpha = (formula above); stored at this+0x28
  for i < n: out[i] = KismetMathLibrary::TLerp(prev[i], target[i], alpha, 0); OutSpaceBases[i] = out[i]
  ```
- **The step handler `0x180024c80`** (TekkenGateway signal +0x20) sets the flags at +0x8C, +0x120, +0x1B8,
  +0x260 and +0x2C0.
- **Fight start `FUN_180024a10`:**
  - It seeds the camera from `GetPlayerController(world,0)+0x350`.
  - It finds `PolarisCharacterActor`s; the side is the int at `+0x7AC`.
  - It gets each mesh with `FUN_180077170`, which calls `PolarisCharacterActor::GetMeshComponent` through
    ProcessEvent; the params are only the return pointer.
  - It copies `mesh+0x950` (the component-space `TArray<FTransform>`) into prev/target/out of both blocks.
- **FTransform (UE5 double):**
  - quaternion x,y,z,w `@0`
  - translation `@0x20`
  - scale `@0x40`
  - each padded to 4 doubles; size `0x60`
- **TLerp params** (ProcessEvent buffer, 0x130 bytes):
  - A `@0`, B `@0x60`
  - Alpha `@0xC0`, InterpMode `@0xC4`
  - Ret `@0xD0`

### 3.2 Rebuild deviation (deliberate)
`PerformAnimationProcessing` runs on UE's **parallel animation worker threads**, so P1 and P2 can run at the
same time. The original's ProcessEvent wrapper saves `UFunction::FunctionFlags`, ORs in `FUNC_Native` and
restores it afterwards. On a shared UFunction from two threads that can leave the flag permanently set.

The rebuild therefore does the TLerp math natively in `game/UnrealMath.h`:
- normalise both quaternions
- `FQuat::FastLerp` with the dot-product sign bias, then normalise
- linear translation and scale
- alpha ≤ 1e-5 → A; alpha ≥ 1−1e-5 → B

`tests/transform_math_test.cpp` covers the endpoints, a 45° midpoint, normalisation and q/−q. Each bone track
has a mutex because the fight-start reset (game thread) and blending (workers) can overlap. In game, the
animations look smooth at high frame rates.

### 3.3 Rebuild deviation: frame-consistent alpha and history guards
The original's alpha is wall-clock time since the last step, computed separately by each hook. Hooks run at
different moments of a frame (and bones on worker threads), so the camera, fighters and skeletons rendered
slightly different instants, and the leftover time varied frame to frame (judder).

The rebuild instead:
- **Publishes one `{tick, alpha}` per frame** from the Tekken tick hook (`Gameplay::Visual()`, one 64-bit
  atomic). `tick` counts gameplay steps; alpha is the accumulator's leftover time ÷ step, and 1 while a step
  runs (transforms written inside a step are its end state).
- **Blends only consecutive ticks** (`mods/InterpolationHistory.h`). After a gap, the real state is
  shown and the history restarts.
- **Restarts instead of blending** when a fighter or the camera moves over 2 m or turns over 45° in one tick
  (round resets, camera cuts), on sweep or `ResetPhysics` moves, on non-finite values, and when a skeleton's
  mesh, animation instance or bone count changes. A pose whose evaluation spanned a step is not used.
- **Runs at most 4 steps per frame** (one on the first frame of a new world); time beyond that is dropped. Capping only
  the new world was not enough: fps-diag logs still showed about 200 extra steps in the seconds before a fight start.
  The tick counter also skips ahead, restarting every history.

`tests/interpolation_test.cpp` covers these rules. The ideas follow the open-source Tekken8FpsUnlocker
(github.com/verqi0n/Tekken8FpsUnlocker); the code here is written independently.

---------------------------------------------------------------------------------------------------
## 4. When display/graphics settings are applied (original)
- **Direct sends.** Every console-command sender is registered only in the DisplaySettings business ctor
  `0x1800198b0` (address-taken, never called directly):

  | sender | sends |
  |---|---|
  | `FUN_18001ab50` | GI quality |
  | `FUN_18001ad60` | reflection quality |
  | `FUN_18001b080` | AA |
  | `FUN_18001b320` | custom config |
  | `FUN_18001b620` | upscale 0 |
  | `FUN_18001b760` | upscale 1 |
  | lambdas 4/5 | GI / reflection method |

  Each one is connected to one of the model's own value-changed signals (`this[1]`, `[3]`, `[5]`, `[7]`,
  `[9]`, `[0xC]`, `[0x11]`, …), which are emitted by the UI setters.
- **Bulk apply.** One listener, `FUN_18001a980`, is connected to the first signal of the ctor's second
  argument. That argument comes from `lea rbx, [rsi+0x30]` at the call site `0x18003d0e0`: the **TekkenGateway**
  shared_ptr, the same one passed to Interpolation's ctor `0x180058d00` just before. Its first signal (+0x00) is
  **fight start** (fires when the hooked fight-start function runs while both players are valid).
- `FUN_18001a980` re-emits **every** value signal:
  - GI quality, reflection quality, GI method, reflection method, AA
  - light colour
  - custom-config text
  - each checkbox's on- or off-signal
- So **the original re-applies all display settings at every fight start**, and the rebuild's
  `GraphicsSettings::ApplyAll` on `Gameplay::FightStart` matches.
- **Small known difference, intentionally left:**
  - The original also fires the *off* path for unchecked boxes. For example, with "Disable Other Lights"
    unchecked it runs the re-show-lights action.
  - The rebuild only runs the disable path when the box is checked. There is no visible effect.
- **Precedence vs the game's own menu.**
  - `KismetSystemLibrary::ExecuteConsoleCommand` sets cvars with **SetByConsole**, the highest UE priority.
  - The game's own menu sets with lower priority, so after the overlay applies a value the in-game menu cannot
    override it until the game restarts.
  - Before the first fight the game's own settings are in effect.
- **Cost:** about six console commands plus several full GObjects walks (post-process volumes, lights) once per
  fight start. Possibly a short hitch during the intro; it has not been measured.

---------------------------------------------------------------------------------------------------
## 4b. Overlay CPU cost
Measured under Wine:
- `VirtualQuery` ≈ 0.67 µs
- signal emit ≈ 50 ns
- string key build ≈ 40 ns

Before the optimisation pass, the per-frame overlay work was roughly:
- ~25–30 `VirtualQuery` calls, 14 of them from the bone path's player check
- ~5–7 ProcessEvent calls (VLerp/RLerp/IsGamePaused)

About 20–40 µs per frame in total, ≈0.3–0.6 % of a 150 fps frame.

What changed:
- VLerp/RLerp are native (`UnrealMath.h`).
- The player check is cached per step.
- Engine calls use cached `FunctionRef`s.

The `[fps-diag] overlay CPU cost per rendered frame` line reports the camera, actors, bones, fps-apply and hud
(Hide All HUD Elements) paths in µs.

## 5. Diagnostics build switch (rebuild)
An empty file `fps-diag` next to the DLL enables `[fps-diag]` lines in `tekken-overlay.log` every 5 s:
- rendered fps, Tekken tick rate and step rate
- FPS-unlocker apply/write rates, plus the cvar and engine values seen *before* each write
- the first bytes of the hooked tick (they should start with `E9`)
- interpolation rates: camera, actors, animation-hook calls, bone blends and bone count
- a "fight start" line with each fighter's mesh and bone count

The code is in `overlay/core/Diagnostics.*`. View it live with
`tail -f "<overlay folder>/tekken-overlay.log" | grep fps-diag`.
