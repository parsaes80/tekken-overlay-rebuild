#!/usr/bin/env python3
"""Index every NUL-terminated ASCII string (>= 3 chars) in a PE's .rdata as {hex VA: text}.
   python3 -I tools/re/index_strings.py <dll> > strings.json
docs/decompiled/rdata-strings.json is this output for the original Tekken8Overlay.dll.
Short strings (<= 8 chars) used as UI labels are often NOT here: MSVC builds them from
immediates (see decode_inline_strings.py)."""
import json, re, sys
import pefile
p = pefile.PE(sys.argv[1]); base = p.OPTIONAL_HEADER.ImageBase
rd = next(s for s in p.sections if s.Name.startswith(b'.rdata'))
data, va0 = rd.get_data(), base + rd.VirtualAddress
json.dump({hex(va0 + m.start()): m.group()[:-1].decode() for m in re.finditer(rb'[\x20-\x7e]{3,}\x00', data)},
          sys.stdout, indent=0)
