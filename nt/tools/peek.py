"""Show a range of the DATA section of the reference: python3 -I tools/peek.py START END (rva, hex)"""
import re
import sys
from pathlib import Path
d = (Path(__file__).resolve().parents[1] / 'ref/FW_FTRIV.DLL').read_bytes()
a, b = int(sys.argv[1], 16), int(sys.argv[2], 16)
off = (lambda r: r - 0xe000 + 0xc800) if a >= 0xe000 else (lambda r: r - 0x1000 + 0x600)
p = a
while p < b:
    chunk = d[off(p):off(b)]
    m = re.match(rb'[\t\r\n\x1b -~]{3,}\0', chunk)
    if m:
        print(f'{p:x}: {m[0][:-1]!r}')
        p += m.end()
    elif len(chunk) >= 4 and p % 4 == 0:
        v = int.from_bytes(chunk[:4], 'little')
        print(f'{p:x}: {chunk[:4].hex(" ")}   {v:#x}' + (f'  -> {v - 0x400000:x}' if 0x401000 <= v < 0x412000 else ''))
        p += 4
    else:
        print(f'{p:x}: {chunk[:1]!r}')
        p += 1
