# Tekken8Overlay.dll: memory access layer (signature scanning, pointer descriptors, pattern cache)

Image base 0x180000000. Function names are Ghidra `FUN_` addresses from /tmp/rea/dll.c. Class names come from RTTI.
Confidence tags: **[C]** confirmed from code, **[L]** likely, **[?]** uncertain or inferred.

---

## 0. Key finding up front

* **Tekken8Overlay.dll does NOT read `MemoryDescriptors.yaml` or `memory-addresses-cache.yaml`.** [C]
  Neither file name appears in the DLL. The strings `StructOffsets`, `Addresses` and `PlayerLocation` are also absent. The only YAML files it references are `Tekken8OverlaySettings.yaml` and `PatternsCache.yaml`. All byte patterns are **hard-coded string literals**: 47 distinct ones (`strings` on the DLL; Player1 and Player2 share one), at dll_strings.txt lines 4954-5081. Descriptor objects are constructed by per-descriptor CRT static initialisers (0x180032a70…0x180037f50) and resolved inside `FUN_180038790` (6261 bytes), which is called from the overlay ctor, not from CRT init.
* `MemoryDescriptors.yaml` looks like an author-side / legacy description of the same data. Its numbers follow exactly the same grammar as the hard-coded descriptor vectors (section 3), so it is still a valid spec for a rebuild. **Its patterns are not identical to the ones the DLL uses.** Example: the DLL fails on `44 89 ?? ?? ?? ?? ?? 8B 86 ?? ?? ?? ?? 25`, while the YAML has `44 89 A6 ...`.
* `memory-addresses-cache.yaml` (top key `1676352537` = 2023-02-14, with the `pattern,offset,Decode4BytesRelativeIPPositive` key format) belongs to **Tekken7Overlay.dll**. That DLL contains the string `memory-addresses-cache.yaml`, an embedded `structOffsets:` YAML that uses `"Decode4BytesRelativeIPPositive"` / `"DecodeFoundAddressAsAddress"`, and the source path `...\Tekken7Overlay\data-access\game-memory\memory-addresses.cpp`. The Tekken 8 DLL never uses this file. [C]
  The decode-mode strings are not present in Tekken8Overlay.dll's string table. Grep found nothing. [C]

---

## 1. Key functions (Tekken8Overlay.dll)

| Address | Role |
|---|---|
| 0x180038170 | Overlay main object ctor. Calls `FUN_180038790()` (resolve everything), then checks two "resolved OK" flags and shows "Game changed..." if either failed. |
| 0x180038790 | Giant initializer. Builds all descriptors / StructWithDynamicOffsets globals (hard-coded patterns), and at the end calls `BytePatternsCache::Save` (0x1800413b0). |
| 0x1800106e0 | `BytePatternsCache` singleton getter (lazy `make_shared`). Globals DAT_18016e180 (ptr) / DAT_18016e188 (ctrl block). |
| 0x180010ce0 | `BytePatternsCache` ctor: reads the exe TimeDateStamp and loads PatternsCache.yaml. |
| 0x1800116d0 | `BytePatternsCache::LoadSection`: fills `map<string,uint64>` from `root[to_string(timestamp)]`. |
| 0x1800413b0 | `BytePatternsCache::Save`: rewrites PatternsCache.yaml. |
| 0x180015710 / 0x1800151c0 | `map::contains(pattern)` / `map::operator[](pattern)` (node value at node+0x40). |
| 0x18000fd20 | `OffsetFromBytePatternWithOffsetJumps::Resolve` (vf0). Pattern + RIP-relative jumps, yields an **address**. |
| 0x180041e20 | `OffsetFromBytePatternDirect4ByteJumps::Resolve` (vf0). Pattern + direct int32 reads, yields an **offset** (struct field). |
| 0x18007eb80 | Jump-chain evaluator for WithOffsetJumps (contains debug cout "ActualOffset:", "DereferencedOffset:"). |
| 0x180042750 | Jump-chain evaluator for Direct4ByteJumps (IsBadReadPtr-guarded). |
| 0x180010800 | `FindUniquePattern(moduleEntry, pattern)`: scan, throw `ScanMemoryError` on 0 or >1 hits. |
| 0x1800e9a10 | `MemoryCommando::Memory::MemoryManager` ctor. Creates `MemoryManagerInternal` (0x260 bytes) and `MemoryScannerInternal` (0x890 bytes). |
| 0x1800e9c20 / 0x1800e9c30 | MemoryManager: get main module entry / get module entry by (wide) name. |
| 0x1800e9c40 | Thunk into scanner vtbl+0x38: `ScanModule(out vec, MODULEENTRY32W, pattern string)`. |
| 0x1800fa5c0 | MemoryScannerInternal vf7: parse pattern, then vf12. |
| 0x18010c450 | Pattern compiler (string to vector<{idx,byte}> plus length). |
| 0x180116570 / 0x180116a40 | Split by space / token to byte (throws "Pattern member: X has more than 2 characters in it."). |
| 0x1800fa1c0 | Scanner vf12: get module base/size, then vf15 over [base, base+size). |
| 0x1800f87d0 | Scanner vf15: enumerate regions with VirtualQuery, then BMH search each region. |
| 0x1800fab70 | Region enumerator (MEM_COMMIT, not NOACCESS/GUARD). |
| 0x18010b280 | Boyer-Moore-Horspool search inside one region. |
| 0x180116410 | Bad-character shift lookup. |
| 0x18010bae0 | Toolhelp32 module enumeration (`CreateToolhelp32Snapshot(TH32CS_SNAPMODULE=8, pid)`, Module32FirstW/NextW). |
| 0x1800ea570 | Toolhelp32 process enumeration (`CreateToolhelp32Snapshot(4 = SNAPTHREAD, 0)`) [?]. Process lookup in 0x18010…: `CreateToolhelp32Snapshot(2 = SNAPPROCESS)`. |
| 0x1800f79d0 / 0x1800f8b90 | MemoryManagerInternal read/write helpers using IsBadReadPtr ("Won't be able to read address ... because IsBadReadPtr returned:"). |
| 0x18003ff50 etc. | StructWithDynamicOffsetsNew field resolvers. Log WARN at StructWithDynamicOffsetsNew.h:155 (0x9b). |
| 0x180006ce0, 0x18003f6f0, 0x18000a800 | vf0 of ObjectPointerDescriptor, FunctionPointerDescriptor, MultiPointerPartDescriptor / FieldMultiPointerPartDescriptor. |

---

## 2. Pattern scanner (MemoryCommando)

### 2.1 What is scanned [C]
* The target is a **module image range** `[modBaseAddr, modBaseAddr + modBaseSize)` taken from a `MODULEENTRY32W` (fields at +0x18 and +0x20, name at +0x30).
* Descriptor object field +0x08 is a `std::string moduleName`, length at +0x18.
  * If it is empty, the descriptor uses `MemoryManager::GetMainModule` (0x1800e9c20, called with a null name). That is the process's main module, Polaris-Win64-Shipping.exe.
  * Otherwise the name is converted to UTF-16 (0x18007e670) and looked up with Toolhelp32 `Module32FirstW/NextW` (0x18010bae0). Failures throw `Module32Exception` / `CreateToolhelp32SnapshotException` ("Couldn't find a module with the specified name in the modules list.").
* Within that range, `FUN_1800fab70` walks memory with VirtualQuery (vtbl+0x80 of MemoryManagerInternal). It keeps regions where `State == MEM_COMMIT (0x1000)` and `(Protect & (PAGE_NOACCESS|PAGE_GUARD) /*0x101*/) == 0`.
  * **All committed, readable sections are scanned: headers, .text, .rdata, .data.** It is not limited to .text.
  * Each region is clipped to the module range.
* Memory is read **directly in-process** through pointers. There is no ReadProcessMemory in the scan path.

### 2.2 Pattern syntax [C]
* Tokens are separated by single spaces.
* A token of exactly `??` is a wildcard.
* Any other token is parsed with `strtol(tok, 16)`. A token longer than 2 characters throws ("Pattern member: X has more than 2 characters in it."). A single `?` or garbage throws `invalid stoi argument`.
* The compiled form is `vector<struct{uint32 index; uint32 byte;}>` for **non-wildcard positions only**, plus `uint32 patternLength` (total token count) at +0x1c.

### 2.3 Algorithm [C]
This is Boyer-Moore-Horspool with a 256-entry `int64` bad-character table (0x800 bytes, built in `FUN_180115e90`). Comparison runs from the **last defined byte backwards**. Wildcards always match. Every match is appended, so the scan collects *all* hits.
```
vector<uintptr_t> ScanModule(MODULEENTRY32W m, string pat):
  P = compile(pat)                       // defined bytes + length L
  hits = []
  for region in VirtualQueryRegions(m.base, m.base+m.size):
      if region.State!=MEM_COMMIT or region.Protect&0x101: continue
      lo = max(region.Base, m.base); hi = min(region.Base+region.Size-1, m.base+m.size)
      hits += BMH(lo, hi, P)             // returns absolute addresses
  return hits

BMH(base, end, P):  n = end-base; pos = 0
  while pos + L - 1 <= n:
     if all(P.defined[k].byte == base[pos+P.defined[k].idx] for k from last to first):
         emit(base+pos)
     shift = badchar[ base[pos + L - 1] ]  (computed relative to wildcard positions; min 1)
     pos += max(shift,1)
```
A reimplementation can use any correct wildcard search. The results must be identical, so collect every hit.

### 2.4 Uniqueness [C]
`FUN_180010800`:
* 0 hits: throws `ScanMemoryError("Couldn't find byte pattern", pattern)`.
* More than 1 hit: throws `ScanMemoryError("Found more than 1 address for pattern", pattern)`.
* Exactly 1 hit: returns that hit (the start of the match).

### 2.5 Threading [L]
Scanning is synchronous and single-threaded: no CreateThread or std::thread in the scan path. The whole resolution runs inside `FUN_180038790` on the thread that builds the overlay object. Log timestamps show each failing pattern costing about 0.2–0.45 s, consistent with sequential full-image scans.

---

## 3. Descriptor grammar and decoding

Both pattern-based descriptor classes share the same layout:
```
+0x00 vtable
+0x08 std::string moduleName   (empty => main exe)
+0x28 std::string pattern      (empty => result is module base)
+0x48 std::vector<int64> jumps (the numbers after the pattern in YAML)
```
Resolve(descr):
1. `base` = module base.
2. If `pattern` is empty, return base. (This explains `Player1: 0` / `[]` entries [?].)
3. `match` = `cache.contains(pattern) ? base + cache[pattern] : FindUniquePattern(module, pattern)`.
4. `cache[pattern] = match - base`. **The cache stores the RVA of the match start (pattern start), not the decoded result.**
5. `jumps.insert(begin, match)`. The list is now `[match, j1, ..., jn]`. This insertion is into the member vector, so it persists. Resolve is only called once per descriptor. [L]
6. Evaluate with the class-specific chain.

### 3.1 OffsetFromBytePatternWithOffsetJumps (RIP-relative; addresses), 0x18007eb80 [C]
```
list = [match, j1, ..., j_{n-1}, extra]
size 0 -> 0
size 1 -> match
size 2 -> match + extra
size >=3:
   p = match
   for i in 1 .. size-2:   p = p + j_i + 4 + *(int32*)(p + j_i)     // rel32 decode, sign-extended
   return p + extra
```
**Formula:** `target = matchAddr + off + 4 + rel32(matchAddr + off)`. This assumes the rel32 is the **last 4 bytes of the instruction**, which is true for `48 8B 05/0D/15/35/3D`, `48 89 05`, `4C 89 35`, `48 8D 05`, `E8`, `E9` and similar. For instructions with a trailing immediate (for example `80 3D rel32 imm8`) the result would be off by the immediate size.
* Multiple middle jumps chain: each one decodes a new rel32 relative to the previous target. Example: follow an `E8` call, then a `48 8B 05` inside the callee.
* This is the same as Tekken 7's "Decode4BytesRelativeIPPositive".

### 3.2 OffsetFromBytePatternDirect4ByteJumps (struct offsets), 0x180042750 [C]
```
size 1 -> match (if !IsBadReadPtr(match, sz))
size 2 -> match + extra
size >=3:
   v = match
   for i in 1 .. size-2:
       if IsBadReadPtr(v + j_i, 4): return 0
       v = (int64)*(int32*)(v + j_i)                                   // plain disp32 read
   return v + extra     (then IsBadReadPtr(result, sz); called with sz=0 => always passes)
```
So `StructOffsets: Field: [pattern, 0x3, 0]` means `fieldOffset = *(int32*)(match + 3) + 0`. That reads the disp32 of e.g. `0F 10 81 disp32` (movups xmm0,[rcx+disp32]).
* `AlreadyAttacked: [pattern, 0x18, -1]`: the pattern has `80 B9 disp32 imm8` at +0x16, so +0x18 is the disp32 and the field is `disp - 1`. The extra value is a **signed additive correction** (the game compares a byte one below the field the overlay wants [?]).
* `-1` has no special meaning. It is just int64 arithmetic.

### 3.3 Multi-pointer chains (Addresses section) [L]
An entry like `Player2: [[pat, 0x3, 0], 0x0, 0x38, 0]` has two parts:
* **Inner list** `[pat, 0x3, 0]`: an `OffsetFromBytePatternWithOffsetJumps` producing the static address `S = match + 3 + 4 + rel32`.
* **Outer offsets** `[0x0, 0x38, 0]`: these become `MultiPointerPartDescriptor` objects. Their vtables appear about 140 times; FieldMultiPointerPartDescriptor appears once. They are evaluated with the classic Cheat-Engine semantics, guarded by IsBadReadPtr (`FUN_1800f79d0`, `FUN_180042750`-style loops):
```
addr = S
for k in outer[0 .. n-2]:  addr = *(uintptr*)(addr + k)   // deref after add
final = addr + outer[n-1]                                   // last offset added, not dereferenced
```
Worked example:
* `GEngine: [[pat,3,0], 0x0, 0x0]` gives `*(S+0) + 0`, which is the value of the GEngine global (UEngine*).
* `InputLag: [[pat,3,0]]` (no outer offsets) gives the static address itself.

This matches the Tekken 7 YAML semantics and the debug strings "CurrentMultiPointerOffset / CurrentPointer / Updated Pointer At The End". Exact deref order is **[L]**: I did not trace every MultiPointerPartDescriptor vfunc. Verify against one live entry (Player2 → +0x38 should give the second APlayer-like object).

### 3.4 Function entries `[pattern]` [C/L]
`FunctionPointerDescriptor` (vf0 0x18003f6f0) and `ObjectPointerDescriptor` (vf0 0x180006ce0) wrap a pattern with no jumps (size 1). The result is the match address itself, which is the function start.
* The entry `#FindOrLoadClassFunctionPtr: [pat, 0x1, 0x0]` (E8 call) is the size-3 form: it follows the call's rel32 to reach the callee.
* On failure, FunctionPointerDescriptor logs at PointerDescriptors.h:246 "Couldn't find byte pattern: <pat>" (the ScanMemoryError message plus pattern).

---

## 4. PatternsCache.yaml

### 4.1 Top-level key = exe PE TimeDateStamp [C]
`FUN_180010ce0`:
```
h = GetModuleHandleA(NULL)                         // Polaris-Win64-Shipping.exe
this->timestamp(+0x70) = *(uint32*)(h + *(int32*)(h+0x3C) + 8)   // IMAGE_NT_HEADERS.FileHeader.TimeDateStamp
```
The keys decode to plausible build dates for each Tekken 8 patch: 1772611321 = 2026-03-04, then 03-21, 04-09, 05-14, 08-04, 2026-08-26.

### 4.2 Layout [C]
```yaml
<TimeDateStamp decimal>:
  "<pattern string exactly as in code>": <uint64 RVA of match start relative to module base>
```
Only the `pattern: value` format is used. The `pattern,offset,DecodeMode: value` format is the Tekken 7 cache (section 0).

Values are RVAs. Example: `0F 10 81 ?? ?? 00 00 33 C0 0F 28 0D: 25624256` = 0x186FDC0. The cached RVA is **pre-decode**, so a cache hit still re-reads the rel32/disp from live memory.

### 4.3 Lifecycle [C]
1. **First access to the cache singleton** (during the first descriptor Resolve in `FUN_180038790`):
   * The path is `<assets dir>\PatternsCache.yaml`. The assets dir comes from `FUN_18007f4a0`; "Failed to find assets folder." is shown on error.
   * The file is opened as fstream with mode `in|out|app` (0xb), so it is created if missing.
   * It is parsed with `YAML::Load`. A parse failure throws.
   * Only `root[to_string(timestamp)]` is copied into `std::map<string,uint64>` at +0x60. The whole YAML root node is kept (+0x48/+0x50).
2. **Validation:** none beyond the timestamp key. There is no checksum and no re-verification that the bytes at base+RVA still match the pattern. A stale entry under the same timestamp would be trusted blindly. A new game build has a new TimeDateStamp, gets a fresh empty section, and everything is rescanned.
3. **Lookup:** `contains(pattern)`. On a miss, run the full scan.
4. **Store:** after *every* successful resolve, `cache[pattern] = match - base`.
5. **Save (`FUN_1800413b0`)**, called once at the end of `FUN_180038790`:
   * Opens the file with mode `out` (truncate).
   * Sets `root[ts][pattern] = rva` for every map entry.
   * Emits the whole root. **Older timestamp sections are therefore preserved**, which is why the file accumulates six build sections.
   * Patterns that failed are not written.

### 4.4 Pseudo-code
```
class BytePatternsCache {
  wstring path; YAML::Node root; map<string,uint64> m; uint32 ts;
  ctor(){ ts = PE_TimeDateStamp(GetModuleHandle(0)); path = assets/"PatternsCache.yaml";
          root = YAML::LoadFile(path /*create if missing*/);
          for (k,v) in root[to_string(ts)]: m[k.as<string>()] = v.as<uint64>(); }
  void Save(){ for (k,v) in m: root[to_string(ts)][k]=v; ofstream(path,trunc) << root; }
};
uintptr ResolvePattern(module, pat){
  base = module.base;
  if (cache.m.count(pat)) a = base + cache.m[pat]; else a = FindUnique(module, pat);
  cache.m[pat] = a - base; return a;
}
```

---

## 5. "Game changed, now the Overlay has to be updated." [C]

`FUN_180038170`:
```
FUN_180038790();       // resolve all globals; individual failures are caught and logged as WARN
if (DAT_1801610e0 == 1 && DAT_1801610c0 != 0) { create UnrealEngineGateway(&DAT_1801610e0, ...); hook rendering ... }
else { MessageBoxA(0,"Game changed, now the Overlay has to be updated.", ...);
       thunk_FUN_1800ebd00(); CreateThread(FUN_18003ea60, hModule) /* unload self (FreeLibraryAndExitThread) [L] */ }
```
* `DAT_1801610e0` and `DAT_1801610c0` are the resolved slots of the **GEngine** descriptor (0x1801710f0, pattern
  `48 89 05 ?? ?? ?? ?? 48 85 C9 74 05 E8 ?? ?? ?? ?? 48 8D 4D F8`, jumps [3,0], outer [0,0], initialiser
  0x180033f80) and the **FPSVariable** descriptor (0x1801710d0) [C]. Each slot is a `{u8 valid; vector<...>}` MultiPointer.
* Only GEngine (`DAT_1801610e0`) is passed to the UnrealEngineGateway ctor. `FUN_18003b5d0` checks the GEngine MP
  (readable 0x1010 bytes) and `FUN_18003b6a0` the FPSVariable MP (readable 4 bytes); both gate WaitForGameReady
  (0x18003a070) and the Boot-level check (0x18003a3c0).
* **Only failure of these core descriptors triggers the message box and self-unload.** Failure of Player struct-offset patterns only logs warnings.

---

## 6. StructWithDynamicOffsetsNew and safe reads

* Each struct type (Player, etc.) has static per-field globals: `{bool resolved; int64 offset}`. Example: `DAT_180171600` (flag) / `_DAT_18016e2e0` (offset) in `FUN_18003ff50`. [C]
* Each field is resolved once in `FUN_180038790` using an `OffsetFromBytePatternDirect4ByteJumps`. The call to `FUN_18000a870` wraps Resolve in try/catch and returns `optional<int64>` or an error string. [C]
* On success, `flag = 1; offset = value`.
* On failure, `flag = 0`, and two lines are logged:
  * `LOG(WARN)` at **PointerDescriptors.h:246**, from the catch handler `Catch@18000a8d0`.
  * `LOG(WARN)` at **StructWithDynamicOffsetsNew.h:155** (`FUN_1800867b0(2 /*WARN*/, file, 0x9b, msg)`).

  That is why every failing pattern appears twice in the log. [C]
* Field accessors check the flag and then read `*(T*)(object + offset)`. When the flag is 0 the feature is unavailable or reads default to 0. [L]
* **Safe reads use IsBadReadPtr:**
  * Object-pointer validity checks: `IsBadReadPtr(obj, 0x298)` and `IsBadReadPtr(obj, 0x28)` before touching player / UObject structures (dll.c 19119, 20925, 38628…).
  * `MemoryManagerInternal::Read` (0x1800f8b90 / vf3) and the IsBadWritePtr write helper log "Won't be able to read address X because IsBadReadPtr returned: N" and "Won't be able to write byte sequence of size ...". [C]
  * A reimplementation should use SEH or VirtualQuery instead, because IsBadReadPtr is racy.

---

## 7. Hook<Sig, N> (brief) [L]

`TekkenOverlayCommon::DataAccess::Hook<Signature, Index>` objects are created via make_shared. RTTI instances include:
* `AGameModeBase*,float` (index 1, GameMode tick)
* `APlayerCameraManager*,float` (1)
* `FMinimalViewInfo*,EAspectRatioAxisConstraint,void*,void*` (5)
* `AActor::SetActorLocationAndRotation` (1)
* `USkeletalMeshComponent::PerformAnimationProcessing` (2)
* `InputLag*,int` (0)

Each Hook holds a target obtained from a FunctionPointerDescriptor (pattern → function start) and the detour. It uses a MinHook-style `MH_CreateHook/EnableHook`; the trampoline is stored in a static slot indexed by N, which is why N is a template parameter. I did not trace this further in this pass.

---

## 8. Log analysis: what fails on the current game build

Every session in the original overlay's `tekken-overlay.log` logs the same **5 failing patterns**, each twice (PointerDescriptors.h:246 and StructWithDynamicOffsetsNew.h:155). Nothing else is warned. "Game changed" never appears, so the core UE pointers resolve fine.

| Failing pattern (hard-coded in DLL) | Probable field [?] (by similarity to MemoryDescriptors.yaml) |
|---|---|
| `89 8E ?? ?? 00 00 48 8D 8E ?? ?? 00 00 E8 ?? ?? ?? ?? 48 8D 8E ?? ?? ?? ?? E8 ?? ?? ?? ?? 8B 86` | Player.AttackType |
| `4C 89 AE ?? ?? ?? ?? 44 89 AE ?? ?? ?? ?? 66 44 89 AE ?? ?? ?? ?? 44 89 AE` | Player.CanMove (YAML now uses `48 C7 86 ...` variant) |
| `89 86 ?? ?? ?? ?? 48 C7 86 ?? ?? ?? ?? ?? ?? ?? ?? 89 BE` | Player.CurrentMoveTotalFrames |
| `44 89 ?? ?? ?? ?? ?? 8B 86 ?? ?? ?? ?? 25` | Player.HitOutcome (YAML has `44 89 A6`; the DLL wildcard variant matches 0 times, or the error text is the 0-hit one) |
| `44 88 B6 ?? ?? ?? ?? 48 C7 86` | some byte-sized Player flag (not in YAML) |

All of them are **StructWithDynamicOffsets field patterns** for the Player struct. **Consequence:**
* The overlay still loads, and graphics/performance features work: stage simplification, FPS unlock, FOV and similar. These depend on GEngine/GObjects/function patterns, which still resolve. The PatternsCache section for the latest build `1787726436` is populated.
* Player-state features that read those fields will silently show nothing or wrong values: frame data / frame advantage, attack type, hit outcome, "can move" state. Those features are disabled or show 0.

The message is "Couldn't find byte pattern", not "more than 1", so the instruction sequences changed in a game patch.

**Fix for the rebuild:** load patterns from an external YAML (MemoryDescriptors.yaml grammar), so updated signatures can be dropped in without recompiling.

---

## 9. Reimplementation checklist

1. Get main-module base/size from `GetModuleHandle(NULL)` + PE SizeOfImage. This is equivalent to the Toolhelp entry.
2. Read TimeDateStamp and load `PatternsCache.yaml[ts]` into `map<string,uint64>`.
3. For each descriptor:
   * Use the cached RVA, or scan all committed non-guard regions of the module with the wildcard search.
   * Require exactly 1 hit.
   * Store the RVA.
4. Decode:
   * Address descriptors: `p = p + off + 4 + *(int32*)(p+off)` per jump, then `+ extra`. Then the multi-pointer deref chain.
   * Struct-offset descriptors: `*(int32*)(match+off) + extra`.
   * Function descriptors: match address (or the E8 decode if an offset is given).
5. Mark per-field resolved flags. Warn on failure. Abort (MessageBox + unload) only if the core UE pointers fail.
6. Save the cache, preserving other timestamp sections.

Open items [?]:
* ~~Exact identity of DAT_1801610e0 / DAT_1801610c0~~: resolved, GEngine / FPSVariable (section 5).
* Exact MultiPointerPartDescriptor deref order (verify live).
* The Hook internals.
* The field mapping for the 5 failing patterns. This needs cross-referencing the string xrefs inside FUN_180038790 to the field globals.
