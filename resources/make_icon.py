"""Rebuild the native icon resources using Python stdlib (optional dev step)."""
from pathlib import Path
from struct import pack, unpack_from
import zlib, sys
root = Path(__file__).resolve().parent

def dib(n):
    # Geometric brand mark, hard edges, lime accent on dark background.
    colors = [(16,18,16), (199,255,69), (237,239,233)]
    pixels = bytearray()
    for y in reversed(range(n)):
        for x in range(n):
            a,b = (x+.5)*32/n, (y+.5)*32/n
            i=0
            if 3 <= a < 7 and 4 <= b < 28: i=1
            # P shape and slash, enough visual weight at 16px.
            if (10 <= a < 14 and 6 <= b < 27) or (14 <= a < 24 and (6 <= b < 10 or 15 <= b < 19)) or (20 <= a < 24 and 10 <= b < 15): i=2
            if 25 <= a < 29 and 22 <= b < 27: i=1
            r,g,bl=colors[i];pixels += bytes((bl,g,r,255))
    mask = bytes(((n+31)//32)*4*n)
    return pack('<IiiHHIIiiII',40,n,n*2,1,32,0,len(pixels),0,0,0,0)+pixels+mask
def png(n):
    raw=dib(n)[40:40+n*n*4]; rows=[]
    for y in reversed(range(n)):
        row=raw[y*n*4:(y+1)*n*4]
        rows.append(b"\x00"+bytes(c for i in range(0,len(row),4) for c in (row[i+2],row[i+1],row[i],row[i+3])))
    def chunk(kind,data):
        return pack('>I',len(data))+kind+data+pack('>I',zlib.crc32(kind+data)&0xffffffff)
    return b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',pack('>IIBBBBB',n,n,8,6,0,0,0))+chunk(b'IDAT',zlib.compress(b''.join(rows),9))+chunk(b'IEND',b'')
sizes=(16,32,48,64); data=[dib(n) if n<=32 else png(n) for n in sizes]
header=pack('<HHH',0,1,len(sizes));off=6+16*len(sizes); entries=b''
for n,d in zip(sizes,data):
    entries+=pack('<BBBBHHII',n,n,0,0,1,32,len(d),off);off+=len(d)
if '--resources-only' in sys.argv:
    # Keep the approved ICO byte-for-byte when only the manifest changes.
    ico = (root/'ProcScope.ico').read_bytes()
    header = ico[:6]
    entries = [unpack_from('<BBBBHHII', ico, 6+16*i) for i in range(unpack_from('<H', ico, 4)[0])]
    sizes = [e[0] or 256 for e in entries]
    data = [ico[e[7]:e[7]+e[6]] for e in entries]
else:
    (root/'ProcScope.ico').write_bytes(header+entries+b''.join(data))
# Standard Win32 .res record: numeric type/name; DWORD alignment.
def record(t,i,d,flags=0x1030):
    return pack('<IIHHHHIHHII',len(d),32,0xffff,t,0xffff,i,0,flags,0,0,0)+d+bytes((-len(d))%4)
res=record(0,0,b'',0)
group=header
for i,(n,d) in enumerate(zip(sizes,data),1):
    res+=record(3,i,d)
    group+=pack('<BBBBHHIH',n,n,0,0,1,32,len(d),i)
res+=record(14,101,group)
res+=record(24,1,(root/'ProcScope.manifest').read_bytes())
(root/'ProcScope.res').write_bytes(res)
