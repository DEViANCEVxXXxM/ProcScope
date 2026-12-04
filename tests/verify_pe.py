#!/usr/bin/env python3
"""Check the native PE headers and import allowlist, without executing the EXE."""
import struct
import sys
import xml.etree.ElementTree as ET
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
for i in range(n):
    flags=u32(sections+i*40+36)
    require(flags & 0xa0000000 != 0xa0000000, 'no writable/executable section')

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
require({3,14,24} <= types, 'icon and manifest resource types')
# Walk the resource directory by numeric type/name, then language.
def resource_entry(directory, ident=None):
    q=resource_root+directory
    for i in range(u16(q+12)+u16(q+14)):
        k,v=struct.unpack_from('<II', b, q+16+8*i)
        if ident is None or k==ident:
            return v
    raise SystemExit('FAIL: missing resource entry')
t=resource_entry(0,24)
require(t & 0x80000000, 'manifest type directory')
m=resource_entry(t & 0x7fffffff,1)
require(m & 0x80000000, 'manifest id 1 directory')
l=resource_entry(m & 0x7fffffff)
require(not(l & 0x80000000), 'manifest leaf')
mrva,mlen=struct.unpack_from('<II',b,resource_root+l)
manifest=ET.fromstring(b[offset(mrva):offset(mrva)+mlen])
level=manifest.find('.//{urn:schemas-microsoft-com:asm.v3}requestedExecutionLevel')
require(level is not None and level.attrib=={'level':'asInvoker','uiAccess':'false'}, 'asInvoker manifest')
dpi=manifest.find('.//{http://schemas.microsoft.com/SMI/2016/WindowsSettings}dpiAwareness')
require(dpi is not None and dpi.text=='PerMonitorV2','PerMonitorV2 manifest')
root = Path(__file__).resolve().parents[1]
source_manifest = ET.fromstring((root/'resources/ProcScope.manifest').read_bytes())
identity = '{urn:schemas-microsoft-com:asm.v1}assemblyIdentity'
require(manifest.find(identity).attrib == source_manifest.find(identity).attrib,
        'embedded manifest identity matches source')

def resource_bytes(kind, ident):
    t = resource_entry(0, kind)
    m = resource_entry(t & 0x7fffffff, ident)
    l = resource_entry(m & 0x7fffffff)
    rva, length = struct.unpack_from('<II', b, resource_root+l)
    return b[offset(rva):offset(rva)+length]

# Compare actual image payloads, not merely the presence of icon resource types.
ico = (root/'resources/ProcScope.ico').read_bytes()
group = resource_bytes(14, 101)
require(group[:6] == ico[:6], 'original icon group header')
for i in range(struct.unpack_from('<H', ico, 4)[0]):
    entry, image = 6+16*i, 6+14*i
    require(group[image:image+12] == ico[entry:entry+12], 'original icon image metadata')
    length, start = struct.unpack_from('<II', ico, entry+8)
    ident = struct.unpack_from('<H', group, image+12)[0]
    require(resource_bytes(3, ident) == ico[start:start+length], 'original icon pixels')
# IMAGE_LOAD_CONFIG_DIRECTORY64.DependentLoadFlags, independently checked by SDK CI.
lcrva,lcsize=struct.unpack_from('<II',b,o+112+10*8)
require(lcrva!=0 and lcsize>=0x50, 'load config directory')
lc=offset(lcrva)
require(u32(lc)>=0x50 and u32(lc)<=lcsize,'load config size')
require(u16(lc+0x4e)==0x800,'System32-only dependent load flags')
print('PASS: W^X, embedded asInvoker/PerMonitorV2 manifest, DependentLoadFlags=0x800')
print('PASS: embedded manifest identity and every original ICO image match source')
print(f'PASS: PE32+ AMD64 GUI, ASLR/NX, no CLR, expected imports; {len(b)} bytes')
