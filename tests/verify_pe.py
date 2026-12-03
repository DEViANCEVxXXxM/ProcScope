#!/usr/bin/env python3
"""Check the native PE headers and import allowlist, without executing the EXE."""
import struct
import sys
from pathlib import Path

b = Path(sys.argv[1]).read_bytes()

def require(condition, message):
    if not condition:
        raise SystemExit('FAIL: ' + message)

def u16(o): return struct.unpack_from('<H', b, o)[0]
def u32(o): return struct.unpack_from('<I', b, o)[0]

require(b[:2] == b'MZ', 'DOS header')
p = u32(0x3c)
require(b[p:p+4] == b'PE\0\0', 'PE signature')
require(u16(p+4) == 0x8664, 'AMD64 machine')
n = u16(p+6)
o = p+24
require(u16(o) == 0x20b, 'PE32+')
require(u16(o+68) == 2, 'Windows GUI subsystem')
require(u16(o+70) & 0x160 == 0x160, 'ASLR, high-entropy VA and NX flags')
require(u32(o+108) >= 16, 'data directories')
require(u32(o+112+14*8) == 0, 'no CLR header')
require(u32(o+112+2*8) != 0 and u32(o+116+2*8) > 0, 'native icon resources present')
sections = o+u16(p+20)

def offset(rva):
    for i in range(n):
        s = sections+i*40
        va, rawsize, raw = u32(s+12), u32(s+16), u32(s+20)
        if va <= rva < va+rawsize:
            return raw+rva-va
    raise SystemExit('FAIL: unmapped RVA')

rva, size = u32(o+120), u32(o+124)
require(rva != 0 and size >= 20, 'import directory')
imports = set()
for i in range(size//20):
    q = offset(rva+i*20)
    if b[q:q+20] == bytes(20):
        break
    name = offset(u32(q+12))
    imports.add(b[name:b.index(b'\0', name)].decode('ascii').lower())
else:
    raise SystemExit('FAIL: unterminated import table')
expected = {'kernel32.dll', 'user32.dll', 'gdi32.dll', 'pdh.dll', 'iphlpapi.dll', 'dwmapi.dll', 'dxgi.dll', 'powrprof.dll', 'shell32.dll', 'advapi32.dll'}
require(imports == expected, f'unexpected import set: {imports}')
# Inspect root resource entries, require RT_ICON (3) and RT_GROUP_ICON (14).
resource_root=offset(u32(o+112+2*8))
count=u16(resource_root+12)+u16(resource_root+14)
types={u32(resource_root+16+i*8) for i in range(count)}
require({3,14} <= types, 'icon resource types')
print(f'PASS: PE32+ AMD64 GUI, ASLR/NX, no CLR, expected imports; {len(b)} bytes')
