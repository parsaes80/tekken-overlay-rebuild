# Tekken8Overlay.dll: exact values for the reimplementation (details.md)

VAs are DLL addresses (image base 0x180000000). Game RVAs/bytes come from the installed
`Polaris-Win64-Shipping.exe` (TimeDateStamp **1787726436**, image base 0x140000000) at the RVAs recorded in
`assets/PatternsCache.yaml` for that build.
Markers: **[C]** confirmed in code or bytes; **[L]** likely; **[?]** not confirmed.

---------------------------------------------------------------------------------------------------
## 0. How descriptors are evaluated [C]
- **Pattern part** `OffsetFromBytePatternWithOffsetJumps` (ctor `FUN_180006b60(part, pat, j, extra)` → `FUN_18000fba0`):
  `jumps = vector<int64>{j, extra}`. **Function variant** `FUN_18003f9c0(part, std::string pat)` →
  `FUN_18003fbf0` stores an **empty** jump vector.
  Resolve `FUN_18000fd20`: scan (unique hit required) → `jumps.insert(begin, match)` → evaluate with `FUN_18007eb80`:
  `L=[match, j1..jn-1, extra]`; size 1 → match; size 2 → match+extra; size ≥3 → `p=match; for each middle j: p = p + j + 4 + *(int32*)(p+j)`; return `p+extra`.
  So `[3,0]` = rip-relative disp32 at +3; `[1,0]` = E8 rel32 at +1 (call target); `[]` = match itself.
- **Outer offsets** = extra `MultiPointerPartDescriptor` parts holding `OffsetFromOffset{value}` (value at part+0x18).
- `ObjectPointerDescriptor` vf0 `FUN_180006ce0` (vtable 0x18011ed10): MP = `[part0, part1, ...]`.
  `FunctionPointerDescriptor` vf0 `FUN_18003f6f0` (vtable 0x1801218e8): MP = `[0, part0, part1, ...]` (leading 0 pushed by `FUN_180068970`).
- MP walk `FUN_18007e9f0(out, mp, size)`: size 1 → `L0` (IsBadReadPtr(L0,size)); size 2 → `L0+L1`; size ≥3 →
  `p=L0; for i in 1..n-2: p=*(u64*)(p+L[i])` (each IsBadReadPtr(…,8)); `out = p + L[n-1]` (IsBadReadPtr(out,size)). Failure → 0.
  A function MP `[0, fn]` therefore yields `fn`.
- Slots: `FUN_180041290(desc, &slot)` calls desc vf0 and copies the MP into `0x180161000 + 0x20*i` (`{u8 valid; vector<{u8,i64}>}`).

## 1. Descriptor table (initialisers 0x180032a70…0x180037f50, resolved in FUN_180038790) [C]
Class: O = ObjectPointerDescriptor, F = FunctionPointerDescriptor. "jumps" = vector stored in the pattern part.
"outer" = OffsetFromOffset parts after it. "Game bytes" = what precedes the match in the current exe (cc/c3 means the match is a function start).

| desc | init fn | slot | cls | pattern | jumps | outer | name / consumer |
|---|---|---|---|---|---|---|---|
| 0x180171070 | 32a70 | 0x180161000 | O | `4C 89 35 ?? ?? ?? ?? 41 88 5E 28` | [3,0] | [0,0x30,0] | Player1 = `*(*S+0x30)` → TekkenGateway |
| 0x180171090 | 32eb0 | 0x180161020 | O | same | [3,0] | [0,0x38,0] | Player2 → TekkenGateway |
| 0x1801710b0 | 332f0 | 0x180161040 | O | `48 8B 35 ?? ?? ?? ?? 48 85 F6 0F 84 ?? ?? ?? ?? 48 8B CE E8 ?? ?? ?? ?? 48 8B C8 48 8B 10` | [3,0] | [0,0x60,0x58,0x18,0x8,0x4] | SelectedSide → TekkenGateway |
| 0x180164ac8/ae8/b08 | static .data | 0x180161060/080/0a0 | O | (empty, no parts) | – | – | P1RoundsWon/P2RoundsWon/RoundsNeedToWin [L by yaml order]; unused |
| 0x1801710d0 | 33bd0 | 0x1801610c0 | O | `48 8B 3D ?? ?? ?? ?? E8 ?? ?? ?? ?? 84 C0 75 09 E8 ?? ?? ?? ?? 84 C0 74 02 33 DB F3 0F 10 04 1F` | [3,0] | [0,0] | **FPSVariable** = `*(S)` (float*) → FPSUnlocker |
| 0x1801710f0 | 33f80 | 0x1801610e0 | O | `48 89 05 ?? ?? ?? ?? 48 85 C9 74 05 E8 ?? ?? ?? ?? 48 8D 4D F8` | [3,0] | [0,0] | **GEngine** = `*(S)` (UEngine*) |
| 0x180171110 | 34330 | 0x180161100 | O | `48 8D 05 ?? ?? ?? ?? 48 83 C4 20 5B C3 48 8D 0D ?? ?? ?? ?? E8 ?? ?? ?? ?? 83 3D ?? ?? ?? ?? ?? 75 DE 48 8D 1D ?? ?? ?? ?? 48 8B CB E8 ?? ?? ?? ?? 33 C0` | [3,0] | none | InputLag static (address S); **unused** |
| 0x180171130 | 344e0 | **DAT_180161c00** (raw ptr) | O | `8B 02 4C 8B 0D` | [5,0] | none | **GObjects** = S = &FChunkedFixedUObjectArray (evaluated with `FUN_18007e9f0(…,0)` at 0x180038790) |
| 0x180171150 | 34690 | **DAT_180161808** (raw fn) | F | `48 89 5C 24 10 48 89 74 24 18 57 48 83 EC 20 80 3D ?? ?? ?? ?? ?? 48 8B F2` | [] | – | **FName::AppendString** (evaluated with `FUN_18007eb80`) |
| 0x180164b28 | static | 0x180161120 | F | (empty) | – | – | Tekken8LogFunctionPtr [L]; unused |
| 0x180171170 | 34980 | 0x180161140 | F | `48 89 5C 24 ?? 55 56 57 41 54 41 55 41 56 41 57 48 8D AC 24 ?? ?? ?? ?? 48 81 EC ?? ?? ?? ?? 48 8B 05 ?? ?? ?? ?? 48 33 C4 48 89 85 ?? ?? ?? ?? ?? 8B ?? 48 89 54 24 ?? 4C 8B ?? 48 89 4C 24 ?? 45 33 ??` | [] | – | **fight-start** fn (match = fn start, game RVA 0x58a42a0, preceded by c3 cc) |
| 0x180164b48/b68 | static | 0x180161160/180 | F | (empty) | – | – | FightExit/RoundEnd [L]; unused |
| 0x180171190 | 34d30 | 0x1801611a0 | F | `48 89 5C 24 10 57 48 83 EC 20 48 8B F9 E8 ?? ?? ?? ?? 48 8B 87` | [] | – | **AGameModeBase::Tick** → UnrealEngineGateway |
| 0x1801711b0 | 34f30 | 0x1801611c0 | F | `48 8B 0D ?? ?? ?? ?? 48 85 C9 74 0A 48 8B 01 0F 28 C8` | [] | – | **Tekken8Tick** (see below) |
| 0x1801711d0 | 35130 | 0x1801611e0 | F | `40 55 53 56 57 41 54 41 55 41 56 41 57 48 8D AC 24 A8 FE FF FF 48 81 EC 58 02 00 00 48 8B 05 ?? ?? ?? ?? 48 33 C4 48 89 85 48` | [] | – | **StaticLoadObject** → PerformanceStages |
| 0x1801711f0 | 35360 | 0x180161200 | F | `40 55 … 48 8D AC 24 78 FF FF FF 48 81 EC 88 01 00 00 48 8B 05 ?? ?? ?? ?? 48 33 C4 48 89 45 70 8B` | [] | – | StaticLoadClass; unused |
| 0x180171210 | 35590 | **not resolved** | F | `E8 ?? ?? ?? ?? 48 89 05 ?? ?? ?? ?? 48 85 C0 75 0C 48 8D 0D ?? ?? ?? ?? E8 ?? ?? ?? ?? 48 8B 4C 24 30 48 85 C9 0F 84 5C FF FF FF` | [] | [1,0] | FindOrLoadClass; never passed to FUN_180041290 (dead) |
| 0x180171230 | 359c0 | 0x180161240 | F | `40 53 56 57 48 81 EC B0 00 00 00 48 8B 05 ?? ?? ?? ?? 48 33 C4 48 89 84 24 A0 00 00 00 0F` | [] | – | **UWorld::SpawnActor** → PerformanceStages |
| 0x180171250 | 35bd0 | 0x180161260 | F | `40 53 48 83 EC 40 48 83 B9 B8` | [] | – | ULevel::InitializeRenderingResources; unused |
| 0x180171270 | 35db0 | 0x180161280 | F | `48 8B C4 48 89 58 18 55 56 57 48 81 EC 50` | [] | – | **APlayerCameraManager::DoUpdateCamera** → Interpolation |
| 0x180171290 | 35fa0 | 0x1801612a0 | F | `48 81 EC 68 01 00 00 48 8B 89 A0 01 00 00 48 85 C9 74 71` | [] | – | **AActor::SetActorLocationAndRotation** → Interpolation |
| 0x1801712b0 | 361a0 | 0x1801612c0 | F | `48 85 D2 0F 84 49 07` | [] | – | **USkeletalMeshComponent::PerformAnimationProcessing** → Interpolation |
| 0x1801712d0 | 36380 | 0x1801612e0 | F | `40 55 53 56 57 41 56 48 8D AC 24 F0 FD FF FF 48 81 EC 10 03 00 00 48 8B 05 ?? ?? ?? ?? 48 33 C4 48 89 85 00 02 00 00 45` | [] | – | ProjectWorldToScreen; unused |
| 0x1801712f0 | 365b0 | 0x180161300 | F | `33 C0 48 89 01 80 61 32` | [] | – | **FActorSpawnParameters ctor** → PerformanceStages |
| 0x180171310 | 367a0 | 0x180161320 | F | `45 33 C0 48 8D 05 ?? ?? ?? ?? 4C 8D` | [] | – | SetInputLagIndexFromPing; unused |
| 0x180171330 | 36990 | 0x180161340 | F | `E8 ?? ?? ?? ?? 89 46 ?? E8 ?? ?? ?? ?? 8B 88` | **[1,0]** | – | **InputLag getter** = target of the E8 at match+0 (rel32 at +1) → NetworkLag |
| 0x180171350 | 36b40 | 0x180161360 | F | `48 89 5C 24 18 57 48 81 EC C0 00 00 00 48 8B 05 ?? ?? ?? ?? 48 33 C4 48 89 84 24 B0 00 00 00 48 8B DA 48 8B F9 48 85 D2 75 08` | [] | – | UMaterialInstanceDynamic::Create → DebugModule |
| 0x180171370 | 36d70 | 0x180161380 | F | `48 89 5C 24 08 57 48 83 EC 30 48 8B D9 48 89 54 24 20 33` | [] | – | **FName ctor** → UnrealEngineGateway, FUN_18002eb30 |
| 0x180171390 | 36f70 | 0x1801613a0 | F | `48 89 5C 24 ?? 57 48 83 EC ?? 48 8B 59 ?? 8B 39` | [] | – | GetFrameData; unused |
| 0x1801713b0 | 37160 | 0x1801613c0 | F | `48 89 5C 24 ?? 4C 63 D1` | [] | – | **ApplyViewMode** → EngineFlags |
| 0x1801713d0 | 37350 | 0x1801613e0 | F | `48 8B C4 48 89 58 ?? 57 48 81 EC ?? ?? ?? ?? F6 41` | [] | – | **CalculateProjectionMatrixGivenView** → FOVChanger |
| 0x1801713f0 | 37550 | 0x180161400 | F | `48 89 5C 24 10 48 89 74 24 18 55 57 41 56 48 8D 6C 24 B9 48 81 EC ?? ?? ?? ?? 48 8B 05 ?? ?? ?? ?? 48 33 C4 48 89 45 37 48 8B F9 41 0F B6 D8` | [] | – | unnamed; unused [?] |
| 0x180171410 | 37740 | 0x180161420 | F | `48 89 5C 24 ?? 48 89 74 24 ?? 4C 89 44 24 ?? 55 57 41 56 48 8D AC 24 ?? ?? ?? ?? 48 81 EC ?? ?? ?? ?? 48 8B 05 ?? ?? ?? ?? 48 33 C4 48 89 85 ?? ?? ?? ?? 45 33 F6` | [] | – | unnamed; unused [?] |
| 0x180171430 | 37930 | 0x180161440 | F | `48 89 5C 24 ?? 57 48 83 EC ?? 48 8B D9 E8 ?? ?? ?? ?? 4C 8B C3` | [] | – | unnamed; unused [?] |
| 0x180171450 | 37b30 | 0x180161460 | F | `48 89 6C 24 ?? 56 57 41 57 48 83 EC ?? 45 33 FF 41 0F B6 F0` | [] | – | unnamed; unused [?] |
| 0x180171470 | 37d30 | 0x180161480 | F | `40 55 53 57 48 8D AC 24 ?? ?? ?? ?? 48 81 EC ?? ?? ?? ?? 48 8B 05 ?? ?? ?? ?? 48 33 C4 48 89 85 ?? ?? ?? ?? 83 79` | [] | – | unnamed; unused [?] |
| 0x180171490 | 37f50 | 0x1801614a0 | F | `48 89 5C 24 ?? 57 48 83 EC ?? 48 8B D9 48 8B FA 48 81 C1 ?? ?? ?? ?? E8 ?? ?? ?? ?? 48 8D 8B ?? ?? ?? ?? 89 07` | [] | – | unnamed; unused [?] |

"Unused" means the slot is never read outside FUN_180038790 (grep of every slot address).
- **Tekken8Tick is the function start [C].** Game bytes at RVA 0x2e15940 (preceded by `cc cc cc cc`):
  `mov rcx,[rip+g]; test rcx,rcx; je +0xA; mov rax,[rcx]; movaps xmm1,xmm0; jmp [rax+0x10]; ret`.
  It is `void f(double dt)` that forwards to `g->vfunc[2](g, dt)`. Every F pattern above with `[]` lands on a
  c3/cc boundary in the current exe, so all of them are function starts.
- GObjects bytes [C]: `8B 02 | 4C 8B 0D rel32 | 8B D0 C1 EA 10 0F B7 C8 49 8B 14 D1 48 8D 0C 49 4C 8B 04 CA`
  = `idx=*rdx; chunk=Objects[idx>>16]; item=chunk+(idx&0xFFFF)*0x18; obj=*(item)`.
- Startup check (0x180038170) [C]: `slot(GEngine).valid==1 && slot(FPSVariable).valid!=0`, otherwise "Game changed…".
- PatternsCache.yaml is written at the end of FUN_180038790 (`FUN_1800413b0`).

---------------------------------------------------------------------------------------------------
## 2. Struct offset globals 0x18016e2dc…0x18016e36c [C]
Two writers exist: (a) **CRT static initialisers** at 0x180001200…0x180001440 (`mov dword [g], imm`; each is a
tiny function) write the defaults. (b) For 14 globals, FUN_180038790 (lines 33-67) builds an
`OffsetFromBytePatternDirect4ByteJumps` with `FUN_18003fe30(part, pat, j, extra)`. The setter overwrites the global
with `(int32)*(match+j) + extra` and sets a flag byte (0x180171600+k).
**On failure the default stays and the flag is 0.** "Cur" = the value the pattern yields on game build 1787726436.

| global | default (init VA) | pattern | j, extra | flag | cur | yaml name / user |
|---|---|---|---|---|---|---|
| e2dc | 9 (1200) | – | – | – | – | unused |
| e2e0 | 0x168 (1210) | `40 55 56 57 48 83 EC ?? 48 8B 71 ?? 48 8B F9` | 0x18, 0 | 1600 | 0x168 | – ; unused |
| e2e4/e8/ec/f0/f4/f8 | 0x16c/0x170/0x178/0x184/0x18c/0x1a4 | – | – | – | – | unused |
| e2fc | 0 | `0F 10 81 ?? ?? 00 00 33 C0 0F 28 0D` | 3, 0 | 1601 | 0x230 | PlayerLocation; unused |
| e300 | 0 | `8B 81 ?? ?? 00 00 39 81 ?? ?? 00 00 0F 84 ?? ?? 00 00 48 C7 81` | 8, 0 | 1602 | 0x390 | CurrentFrameNumber; unused |
| e304 | 0x39c | – | – | – | – | unused |
| e308 | 0x3d8 | `4C 8B 80 ?? ?? ?? ?? 4D 85 C0 74 ?? 4D 8B 40` | 3, 0 | 1603 | 0x3d8 | – ; unused |
| e30c/e310/e314 | 0x3c0/0x3c8/0x4e4 | – | – | – | – | unused |
| e318 | 0 | `89 8E ?? ?? 00 00 48 8D 8E ?? ?? 00 00 E8 ?? ?? ?? ?? 48 8D 8E ?? ?? ?? ?? E8 ?? ?? ?? ?? 8B 86` | 2, 0 | 1604 | **fails** | AttackType |
| e31c | 0x51c | – | – | – | – | unused |
| e320 | 0x59c | `4C 89 AE ?? ?? ?? ?? 44 89 AE ?? ?? ?? ?? 66 44 89 AE ?? ?? ?? ?? 44 89 AE` | 3, 0 | 1605 | **fails** | CanMove (old) |
| e324 | 0x5b4 | `89 86 ?? ?? ?? ?? 48 C7 86 ?? ?? ?? ?? ?? ?? ?? ?? 89 BE` | 2, 0 | 1606 | **fails** | CurrentMoveTotalFrames |
| e328 | 0x5e4 | `44 89 ?? ?? ?? ?? ?? 8B 86 ?? ?? ?? ?? 25` | 3, 0 | 1607 | **fails** | HitOutcome |
| e32c | 0x64c | `44 88 B6 ?? ?? ?? ?? 48 C7 86` | 3, 0 | 1608 | **fails** | – |
| e330/e334 | 0x74c/0xc58 | – | – | – | – | unused |
| e338 | 0xd51 | `E8 ?? ?? ?? ?? 8B ?? ?? 48 8D 55 ?? 89 4D ?? 48 8B C8 E8 ?? ?? ?? ?? 84 C0 75` | 0x25, 0 | 1609 | 0xf91 | – ; unused |
| e33c | 0 | `44 8B 80 ?? ?? ?? ?? 48 8B CB` | 3, 0 | 160a | 0x19b0 | FloorNumber1; read by `FUN_180070320` (int at Player1+off) |
| e340 | 0 | `0F 11 87 ?? ?? ?? ?? 0F 10 86 ?? ?? ?? ?? 0F 11 86 ?? ?? ?? ?? 41 0F 10 04 24` | 3, 0 | 160b | 0x1c20 | FrameDataFlags; unused |
| e344…e354 | 0x1e10/0x1e2c/0x1e30/0x1e50/0x1e54 | – | – | – | – | unused |
| e358 | 0x20f0 | `48 C7 ?? ?? ?? ?? ?? 01 00 00 00 44 89 ?? ?? ?? ?? ?? E9` | 3, 0 | 160c | 0x24a0 | – ; unused |
| e35c | 0x2dc4 | – | – | – | – | unused |
| e360 | 0x3538 | `48 8B 86 ?? ?? ?? ?? 48 39 86 ?? ?? ?? ?? 0F 85` | 3, 0 | 160d | 0x39e8 | – ; unused |
| **e364** | **0xB0** (180001420) | **none (constant)** | – | – | – | **UGameViewportClient::ViewModeIndex** (int32) |
| **e368** | **0xB8** (180001430) | **none (constant)** | – | – | – | **UGameViewportClient::EngineShowFlags** |
| e36c | 0xC (180001440) | – | – | – | – | unused (likely sizeof the 3 show-flag words [?]) |

e364/e368 are read only (readers 0x18001e89a, 0x18001f2a0/2c3, 0x180020138/153, FUN_180049ed0, FUN_180020b50).
The only struct globals read outside their setters are e33c, e364 and e368 (whole-binary xref scan).
The 5 failing patterns match the 5 WARN lines in tekken-overlay.log.

---------------------------------------------------------------------------------------------------
## 3. UObject walking [C]
| item | value | where |
|---|---|---|
| UObject::ClassPrivate | +0x10 | 0x1800762d0, 0x180076b70, 0x180071980 (`param_1[2]`) |
| UObject::NamePrivate (FName) | +0x18 | `FUN_1800062c0(obj+0x18)` |
| UObject::OuterPrivate | +0x20 | FUN_1800765a0 (full-name builder, joins with ".") |
| UStruct::SuperStruct | +0x40 | FUN_180076b70 (IsA), FUN_180076ba0 |
| UStruct::Children (UField*) | +0x48 | FUN_180076ba0 |
| UField::Next | +0x28 | FUN_180076ba0 |
| UFunction::FunctionFlags | +0xB0 (uint32), OR 0x400 (FUNC_Native) during the call | every wrapper, e.g. 0x180071abb |
| UClass::ClassCastFlags | +0xD8 (u64) | GObjects walk `(castFlags & ~cls->ClassCastFlags)==0` |
| UFunction test | `*(u8*)(child->ClassPrivate+0xDA) & 8` = ClassCastFlags bit 19 (0x80000, CASTCLASS_UFunction) | FUN_180076ba0 |
| UClass::ClassDefaultObject | +0x110 | static calls, e.g. 0x180073a57 `mov rcx,[rax+0x110]` |
| FChunkedFixedUObjectArray | Objects** +0x00, NumElements +0x14, NumChunks +0x1C | FUN_1800762d0, FUN_180076260 |
| FUObjectItem | size 0x18, Object at +0 | `(i & 0xFFFF)*0x18` |
| chunk | 0x10000 items (`i>>16`) | same; game bytes agree |
| FindClass | `FUN_1800762d0(name, 0x20 /*CASTCLASS_UClass*/)` = FUN_180076230 | – |

- **GObjects walk** (FUN_1800762d0): `for i in 0..NumElements-1: if (i>>16)<NumChunks && chunk && obj && castflags ok:
  if ShortName(obj)==name: return obj`. The array pointer is cached in DAT_18016e3c8 on first use.
- **UFunction lookup** FUN_180076ba0(cls=obj->ClassPrivate, "ClassName", "FuncName"): `for (c=cls; c; c=c->SuperStruct)`:
  if `ShortName(c)=="ClassName"`, walk `c->Children` via `Next`, keep UFunctions, and return the one with
  `ShortName=="FuncName"`. It does **not** search the children of non-matching classes. Each wrapper caches the result in its own global.
- **Name compare**: `std::string` equality (size check, then memcmp) on ShortName.
  `ShortName(FName* n)` = FUN_1800062c0:
  - thread_local `FString buf{Data=malloc(0x800), Num=0, Max=0x400}` (TLS +8/+0x10, init flag TLS+0x18 bit0);
  - calls `AppendString(const FName* this=n, FString& out=buf)` (fn = DAT_180161808, cached in DAT_18016e3c0). The
    signature is the MSVC member call `void FName::AppendString(FString&) const`: rcx=FName*, rdx=FString*;
  - converts the UTF-16 buffer to std::string (FUN_180008fe0), then resets `buf.Num=0`;
  - returns the substring **after the last '/'** (reverse memchr for 0x2F, FUN_18011b2b0), or the whole string if there is no '/'.
- Full-name variant FUN_180076440 compares `"<ClassName> <Outer...>.<Name>"` (FUN_1800765a0; "None" if ClassPrivate==0).

## 4. ProcessEvent index [C]
`DAT_180162810` lives in initialised .data and holds **0x4D (77)**. It is only ever read (`movslq` at every wrapper,
e.g. 0x18007191c), never written and never scanned. Call: `obj->vtbl[77](obj, UFunction*, params)`.

---------------------------------------------------------------------------------------------------
## 5. ProcessEvent parameter buffers [C] (UE5 doubles: FVector/FRotator = 3×double = 0x18)
| UFunction (wrapper) | target object | buffer layout | size |
|---|---|---|---|
| GameplayStatics::GetPlayerController (737d0) | CDO(GameplayStatics) | +0 WorldContextObject*, +8 int32 PlayerIndex, +0x10 APlayerController* Ret | 0x18 (zeroed +8..+0x17) |
| GameplayStatics::IsGamePaused (73b20) | CDO | +0 WorldContextObject*, +8 bool Ret | 0x10 |
| GameplayStatics::SpawnObject (73e40) | CDO | +0 UClass* ObjectClass (arg1), +8 UObject* Outer (arg2), +0x10 UObject* Ret | 0x18 |
| KismetSystemLibrary::ExecuteConsoleCommand (745a0) | CDO(KSL, FUN_180018d30) | +0 WorldContextObject*, +8 FString Command (16 bytes copied: Data*, Num, Max), +0x18 APlayerController* SpecificPlayer | 0x20 |
| SceneComponent::SetHiddenInGame (71980) | comp | +0 bool NewHidden, +1 bool bPropagateToChildren | 2 |
| SceneComponent::SetVisibility (71b30) | comp | +0 bool bNewVisibility, +1 bool bPropagateToChildren | 2 |
| PrimitiveComponent::SetMaterial (72a70) | comp | +0 int32 ElementIndex (qword zeroed first), +8 UMaterialInterface* | 0x10 |
| PrimitiveComponent::GetNumMaterials (72e50) | comp | +0 int32 Ret (pre-zeroed) | 4 |
| SkeletalMeshComponent::SuspendClothingSimulation (73230) | comp | **params = nullptr** | 0 |
| SkeletalMeshComponent::SetAllBodiesSimulatePhysics (73030) | comp | +0 bool bNewSimulate (only this byte is written) | 1 |
| CameraComponent::SetConstraintAspectRatio (73420) | comp | +0 bool bInConstrainAspectRatio | 1 |
| Actor::K2_DestroyActor (71e90) | actor | **params = nullptr** | 0 |
| KismetMathLibrary::VLerp (75fd0) | CDO(KML) | +0 FVector A, +0x18 FVector B, +0x30 float Alpha, +0x38 FVector Ret | 0x50 |
| KismetMathLibrary::RLerp (75670) | CDO | +0 FRotator A, +0x18 FRotator B, +0x30 float Alpha, +0x34 bool bShortestPath, +0x38 FRotator Ret | 0x50 |
| KismetMathLibrary::TLerp (75cc0) | CDO | +0 FTransform A (0x60), +0x60 FTransform B, +0xC0 float Alpha, +0xC4 u8 InterpMode, +0xD0 FTransform Ret (0xD0..0x12F zeroed) | 0x130 |
FTransform (UE5, 16-aligned) = Rotation quat 4×double @0, Translation @0x20, Scale3D @0x40 (pad to 0x60) [L by size].
The bone path calls TLerp with InterpMode **0** (QuatInterp) and the shared alpha (0x180030894 area, FUN_1800244e0). The camera and actor paths call RLerp with bShortestPath=**1**.

## 6. StaticLoadObject in ReplaceAllMaterialsWithDefaultMaterial (FUN_180031fa0 @ 0x180032053-75) [C]
`fn = *(ctx+0x28)` where ctx = `*(this+8)` holds the StaticLoadObject slot [L for the field name].
```
UObject* m = StaticLoadObject(FindClass("Material") /*DAT_18016e8f8*/, nullptr /*Outer*/,
              L"/Engine/EngineMaterials/DefaultMaterial.DefaultMaterial", nullptr /*Filename*/,
              0 /*LoadFlags*/, nullptr /*Sandbox*/, true /*bAllowObjectReconciliation*/);   // 7 args; the 8th (InstancingContext) is not set
for comp in GetAllObjectsOfClass(world=ctx+0x48, FindClass("MeshComponent")):            // FUN_1800321a0
    n = comp->GetNumMaterials(); for i in 0..n-1: comp->SetMaterial(i, m);
```

---------------------------------------------------------------------------------------------------
## 7. TekkenGateway tick (detour FUN_1800700d0) [C]
- Object layout (ctor FUN_18006ef10, size 0x158): `+0x38 u8 active = 1` (0x18006efad), `+0x58 float speed = 1.0f`
  (0x3F800000, 0x18006efdb), `+0x140 double acc`, `+0x148 i64 lastStepTimeNs`, `+0xB8/+0xD8` Player1/Player2 MP copies,
  signals at `+0x00` (fight start), `+0x20` (60 Hz step), `+0x28` (every frame).
- **Writers:** a whole-binary search finds no other store to +0x38 or +0x58 (byte stores to disp 0x38, float stores
  or `lea` of disp 0x58). In practice active is always 1 and speed is always 1.0 **[C for direct stores; [?] indirect writes through a pointer cannot be ruled out]**.
- Hook: `Hook<void(double)>` with enableMode=1 and **callOriginal = false** (ctor param_8 = 0 from FUN_18003bd80).
  Engine detour FUN_180071340: pre-signal → (original skipped) → post-signal. FUN_1800700d0 is a **post** listener
  (registered by FUN_18006ff30 on DAT_180171968). The game tick runs only through the trampoline `DAT_1801719b8`.
```
dt  = (dt > 10.0) ? 10.0 : max(dt, 0.0)       // 10.0 @0x18011e010
d   = (double)speed * dt
acc += d
STEP = 0.01666666753590107                    // (double)(1.0f/60.0f), @0x1801208f0; -STEP @0x1801234f8
while acc >= STEP:
    if active==1: lastStepTimeNs = QPC→ns; original(STEP); signal[+0x20](0.01666666753590107)
    acc += -STEP                              // when inactive: drains without calling original
signal[+0x28](d)                              // the scaled dt
```
QPC→ns: special-cases a 24 MHz frequency (`q/24e6*1e9 + (q%24e6)*1e9/24e6`) and 10 MHz (`q*100`), otherwise uses the generic divide.

## 8. FPSUnlocker apply (FUN_180029580) [C]
```
engine = this+0x80                         // UEngine* cached from the GEngine MP at ctor
*(u8*)(engine+0x9DC) &= 0xBF               // clear bit 0x40 (likely bSmoothFrameRate [L])
*(float*)Resolve(this+0x40 /*FPSVariable MP*/, size 4) = this->fps(+0x38)    // FUN_180029980
engine2 = Resolve(this+0x60 /*MP built from GEngine*/, size 0x1010)
*(u32/float*)(engine2+0x9E0) = this->fps   // same 4 bytes (likely FixedFrameRate/SmoothedFrameRateRange [?])
```
FPSVariable chain = slot 0x1801610c0 = `[S, 0, 0]` → `*(float**)S`, where S = rip target of `48 8B 3D` (+3)
(the instruction that loads the cvar's value pointer; the game reads it with `movss xmm0,[rdi+rbx]`).
FUN_180028dd0 copies the MP to +0x40 (0x180028f.. `puVar18+8 = *param_4`).

## 9. Interpolation [C]
| item | value | where |
|---|---|---|
| CameraCachePrivate.POV.Location | APlayerCameraManager+0x22D0 (3 doubles, through 0x22E7) | 0x180023e90, FUN_180024a10 |
| CameraCachePrivate.POV.Rotation | +0x22E8 (3 doubles, through 0x22FF) | same |
| PlayerController→PlayerCameraManager | +0x350 | FUN_180024a10 line 24: `GetPlayerController(world,0)+0x350` |
| PolarisCharacterActor side index | +0x7AC (int32; 0 → P1 slot +0x250/+0x258, 1 → P2 slot +0x2B0/+0x2B8) | FUN_180024a10 |
| mesh bone array source | mesh+0x950 | FUN_180024a10 |
| alpha | see below | 0x180023e90, FUN_180024230, bone path |
```
nowNs = QPC→ns (same routine as §7)
a = ((double)TG.speed(+0x58) * ((double)(nowNs - TG.lastStepTimeNs(+0x148)) / 1.0e9)) / 0.01666666753590107
alpha = (float) min(max(a, 0.0), 1.0)          // 1e9 @0x1801208e8, STEP @0x1801208f0, 1.0 @0x1801208f8
```
- Camera (0x180023e90, DoUpdateCamera listener): skipped entirely if `IsGamePaused(cameraManager)` is true. alpha is stored at +0x28.
  If flag +0x8C is set: prev(+0x90 loc, +0xA8 rot) = target; target(+0xC0, +0xD8) = POV from the camera manager; flag = 0.
  out(+0xF0) = VLerp(prev,target,alpha); out(+0x108) = RLerp(prev,target,alpha,true); both are written back to +0x22D0/+0x22E8.
- Actor (0x180024140, replaces SetActorLocationAndRotation): runs only if the TekkenGateway Player1 MP resolves
  (`FUN_180070310` → IsValid(+0xB8)) and the actor is +0x250 (state block +0x120) or +0x2B0 (+0x1B8).
  FUN_180024230 block layout: `+0 flag, +8 prevLoc, +0x20 prevRot, +0x38 tgtLoc, +0x50 tgtRot, +0x68 outLoc, +0x80 outRot`.
  It overwrites the caller's FVector/FRotator with out, then always calls the original (`DAT_18016e738`) and caches the bool at +0x344.

## 10. Fight-start hook on 0x180161140 [C]
- Game function (RVA 0x58a42a0): `mov [rsp+18],rbx; push rbp,rsi,rdi,r12-r15; lea rbp,[rsp-0xC0]; sub rsp,0x1C0; …;
  rsi=rdx; r13=rcx; cmp byte [rcx+0x50],0; call [[rcx]+0x28]`. This is a member function `(this, arg2)`. r8 is not
  read in the prologue, so the third `void*` in the hook is a harmless extra. The return type is unknown **[?]**.
- Hook: `Hook<void(void*,void*,void*)>` (FUN_1800707a0 → FUN_1800708a0(target, enableMode=1, callOriginal=1)).
  Detour FUN_180070a70: pre-signal DAT_1801718f0 → original (trampoline DAT_180171998) → post-signal DAT_1801718f8.
- Listener FUN_18006fec0 is attached to the **post** signal (FUN_18006fd20 registers on DAT_1801718f8). It ignores the
  hook arguments, and runs after the original returns:
  `if (MPValid(TG+0xB8 /*Player1*/) && MPValid(TG+0xD8 /*Player2*/)) TG.signal[+0](/*no payload*/);`
  `MPValid` = FUN_1800025e0 = `FUN_18007e9f0(copy, size 0x4000) != 0`, i.e. `*(*S+0x30)` and `*(*S+0x38)` are
  non-null and readable for 0x4000 bytes. There are no other conditions: it fires on every call of the game function
  while both players exist.
- Consumers of signal[+0]: Interpolation re-init (FUN_180024a10), plus others listed in features.md.
