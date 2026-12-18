#!/usr/bin/env python3
"""Decompile functions of the ORIGINAL overlay DLL with REA's CLI (rea-agents) and print the pseudocode.
Each address starts REA + Ghidra (~1-2 min). A Ghidra snapshot saved by an earlier REA run skips the
re-analysis; without one, the first address analyses the whole DLL.

   python3 -I tools/re/decompile.py <Tekken8Overlay.dll> 0x18006c8f0 [0x... ...] > out.c
   python3 -I tools/re/decompile.py --snapshot <dll.snapshot> <Tekken8Overlay.dll> 0x...

Only works for addresses Ghidra knows as function entries; for lambda bodies that are only reached
through data pointers use llvm-objdump (see docs/re-workflow.md)."""
import argparse, json, subprocess

parser = argparse.ArgumentParser(description="Decompile functions of the original Tekken8Overlay.dll with REA.")
parser.add_argument("--snapshot", help="Ghidra snapshot from an earlier REA run")
parser.add_argument("dll", help="the original Tekken8Overlay.dll")
parser.add_argument("addresses", nargs="+", help="function entry addresses, e.g. 0x18006c8f0")
args = parser.parse_args()

for address in args.addresses:
    print(f"===== {address}", flush=True)
    command = ["npx", "-y", "rea-agents@6.5.0", "decompile", args.dll, address, "--format", "json"]
    if args.snapshot:
        command += ["--snapshot", args.snapshot]
    try:
        output = subprocess.run(command, capture_output=True, text=True, timeout=900).stdout
        result = json.loads(output)
    except subprocess.TimeoutExpired:
        print("REA did not finish within 15 minutes")
        continue
    except json.JSONDecodeError:
        print(output[:800])
        continue
    normalized = result.get("normalized_result")
    if isinstance(normalized, str):
        print(normalized)
    elif isinstance(normalized, dict) and normalized.get("pseudocode"):
        print(normalized["pseudocode"])
    else:
        print(json.dumps(result)[:800])
