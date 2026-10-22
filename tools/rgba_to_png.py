#!/usr/bin/env python3
"""Convert the UI preview's raw RGB dump (+ .txt with "W H") to PNG using only the stdlib."""
import struct, sys, zlib
src, dst = sys.argv[1], sys.argv[2]
w, h = map(int, open(src + '.txt').read().split())
raw = open(src, 'rb').read()
rows = b''.join(b'\x00' + raw[y * w * 3:(y + 1) * w * 3] for y in range(h))
chunk = lambda tag, data: struct.pack('>I', len(data)) + tag + data + struct.pack('>I', zlib.crc32(tag + data) & 0xffffffff)
png = b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', w, h, 8, 2, 0, 0, 0)) + chunk(b'IDAT', zlib.compress(rows, 9)) + chunk(b'IEND', b'')
open(dst, 'wb').write(png)
print('wrote', dst, w, 'x', h)
