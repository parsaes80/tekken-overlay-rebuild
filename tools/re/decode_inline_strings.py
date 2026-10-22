#!/usr/bin/env python3
"""Recover short strings that MSVC built from integer immediates (e.g. `local_x = 0x656e6f4e`
is "None") from REA/Ghidra pseudocode, in source order, alongside normal string literals.
   python3 -I tools/re/decode_inline_strings.py docs/decompiled/0x180069d80.c
This is how the dropdown option names (Low/Medium/.../TSR) and "Enab"+"led" were found."""
import re, sys
for path in sys.argv[1:]:
    out = []
    for line in open(path):
        for lit in re.findall(r'"([^"]{2,})"', line):
            out.append('"%s"' % lit[:40])
        for h in re.findall(r'= (?:\([^)]*\))?0x([0-9a-f]{4,16});', line):
            h = h if len(h) % 2 == 0 else '0' + h
            t = bytes.fromhex(h)[::-1].rstrip(b'\0')
            if len(t) >= 2 and all(32 <= c < 127 for c in t):
                out.append('<%s>' % t.decode())
    print('==', path); print('  ', ' '.join(out))
