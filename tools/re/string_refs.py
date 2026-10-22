#!/usr/bin/env python3
"""Map string references to the functions that use them (functions = .pdata RUNTIME_FUNCTION ranges).
   llvm-objdump -d --no-show-raw-insn <dll> > dis.txt
   python3 -I tools/re/index_strings.py <dll> > strings.json
   python3 -I tools/re/string_refs.py <dll> dis.txt strings.json [regex-filter]
Prints "function | string ‖ string ‖ ..." - the fastest way to find which function draws a UI
label or sends a console command."""
import bisect, collections, json, re, sys
import pefile
dll, dis, strings = sys.argv[1:4]
flt = re.compile(sys.argv[4]) if len(sys.argv) > 4 else None
p = pefile.PE(dll); base = p.OPTIONAL_HEADER.ImageBase
funcs = sorted((base + e.struct.BeginAddress, base + e.struct.EndAddress) for e in p.DIRECTORY_ENTRY_EXCEPTION)
starts = [f[0] for f in funcs]
def owner(a):
    i = bisect.bisect_right(starts, a) - 1
    return funcs[i][0] if i >= 0 and a < funcs[i][1] else None
S = {int(k, 16): v for k, v in json.load(open(strings)).items()}
refs = collections.defaultdict(list)
for line in open(dis):
    m = re.match(r'\s*([0-9a-f]+):.*# 0x([0-9a-f]+)', line)
    if m and int(m.group(2), 16) in S:
        refs[owner(int(m.group(1), 16))].append(S[int(m.group(2), 16)])
for f, ss in sorted((k, v) for k, v in refs.items() if k):
    ss = list(dict.fromkeys(ss))
    if flt is None or any(flt.search(s) for s in ss):
        print(hex(f), '|', ' ‖ '.join(ss)[:600])
