#!/usr/bin/env python3
"""Offline check: run every pattern from overlay/src/DataAccess/GameAddresses.cpp against a
Polaris-Win64-Shipping.exe on disk, the way the overlay does in memory (unique hit required,
then rip-relative decode). Usage: python3 -I check_patterns.py <game exe> <GameAddresses.cpp>"""
import re, struct, sys
import pefile

exe, source = sys.argv[1], sys.argv[2]
pe = pefile.PE(exe, fast_load=True)
image = pe.get_memory_mapped_image()
base = pe.OPTIONAL_HEADER.ImageBase
print(f"{exe}\n  TimeDateStamp {pe.FILE_HEADER.TimeDateStamp}, image size {len(image):#x}")

text = open(source).read()
calls = re.findall(r'(Static|Function)\("([^"]+)",\s*((?:"[^"]*"\s*)+)(?:,\s*(\d+))?\)', text)
section_of = lambda rva: next((s.Name.rstrip(b"\0").decode() for s in pe.sections
                               if s.VirtualAddress <= rva < s.VirtualAddress + s.Misc_VirtualSize), "?")
failures = 0
for kind, name, pattern_parts, offset in calls:
    pattern = "".join(re.findall(r'"([^"]*)"', pattern_parts))
    regex = b"".join(b"." if t == "??" else re.escape(bytes([int(t, 16)])) for t in pattern.split())
    hits = [m.start() for m in re.finditer(regex, image, re.DOTALL)]
    if len(hits) != 1:
        failures += 1
        print(f"  FAIL {name:40} {len(hits)} hits")
        continue
    rva = hits[0]
    if kind == "Static":
        off = int(offset)
        target = rva + off + 4 + struct.unpack_from("<i", image, rva + off)[0]
        print(f"  ok   {name:40} match {rva:#x} -> static {target:#x} ({section_of(target)})")
    else:
        before = image[rva - 1]
        boundary = "fn start" if before in (0xCC, 0xC3, 0x90) else f"prev byte {before:#x}"
        print(f"  ok   {name:40} match {rva:#x} ({section_of(rva)}, {boundary})")
print("ALL PATTERNS RESOLVE" if not failures else f"{failures} PATTERN(S) FAILED")
sys.exit(1 if failures else 0)
