#!/bin/bash
# Decompile one or more functions of the ORIGINAL overlay DLL with REA's CLI (rea-agents).
# Each call starts REA + Ghidra (~1-2 min). Pass a Ghidra snapshot saved by an earlier REA run to
# skip re-analysis; without one, the first call analyses the whole DLL.
#
#   DLL=/path/to/Tekken8Overlay.dll tools/re/decompile.sh 0x18006c8f0 [0x... ...] > out.c
#   DLL=... SNAPSHOT=/path/to/dll.snapshot tools/re/decompile.sh 0x...
#
# Only works for addresses Ghidra knows as function entries; for lambda bodies that are only
# reached through data pointers use llvm-objdump (see docs/re-workflow.md).
: "${DLL:?set DLL to the original Tekken8Overlay.dll}"
snapshot_args=()
[[ -n "${SNAPSHOT:-}" ]] && snapshot_args=(--snapshot "$SNAPSHOT")
for a in "$@"; do
  echo "===== $a"
  timeout 900 npx -y rea-agents@6.5.0 decompile "$DLL" "$a" "${snapshot_args[@]}" --format json 2>/dev/null \
   | python3 -I -c "import json,sys; d=json.load(sys.stdin); n=d.get('normalized_result'); print(n if isinstance(n,str) else (n.get('pseudocode') if isinstance(n,dict) else json.dumps(d)[:800]))"
done
