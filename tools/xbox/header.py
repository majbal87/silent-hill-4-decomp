"""Print what the Xbox program's header says about how it was built, beyond tools/xbox/xbe.py's summary.
The layout of the header (which number stands at which offset) is typed in from memory of the public description of the XBE format; a field is
shown with its offset so it can be checked. Section flags: 1 writable, 2 preload, 4 executable, 8 inserted file, 0x10 head page read-only,
0x20 tail page read-only (the same public description).
Usage: python3 -I tools/xbox/header.py"""
import sys, struct, pathlib, datetime
R = pathlib.Path(__file__).resolve().parent.parent.parent; sys.path.insert(0, str(R / 'tools/xbox'))
from xbe import Xbe
x = Xbe(); d = x.b; u = lambda o, f='I': struct.unpack_from('<' + f, d, o)[0]
t = lambda v: datetime.datetime.fromtimestamp(v, datetime.timezone.utc).strftime('%Y-%m-%d %H:%M:%S UTC')
z = lambda a: d[a - x.base:d.index(b'\0', a - x.base)].decode('latin1') if a else ''
zw = lambda a: d[a - x.base:d.index(b'\0\0\0', a - x.base) + 1].decode('utf-16le', 'replace') if a else ''
print(f'0x104 loaded at {u(0x104):#x}; 0x108 size of headers {u(0x108):#x}; 0x10c size of image {u(0x10c):#x}; 0x110 size of image header {u(0x110):#x}')
print(f'0x114 time {t(u(0x114))}; 0x148 time of the PE file it was made from {t(u(0x148))}')
print(f'0x124 init flags {u(0x124):#x} (1 mount utility drive, 2 format utility drive, 4 limit to 64 MB, 8 do not set up the hard disk)')
print(f'0x130 stack commit {u(0x130):#x}; 0x134 heap reserve {u(0x134):#x}; 0x138 heap commit {u(0x138):#x}')
print(f'0x13c PE base {u(0x13c):#x}; 0x140 PE size of image {u(0x140):#x}; 0x144 PE checksum {u(0x144):#x}')
print(f'0x14c debug path {z(u(0x14c))!r}; 0x150 debug file name {z(u(0x150))!r}; 0x154 the same in 16-bit characters {zw(u(0x154))!r}')
print(f'0x15c imports other than the kernel {u(0x15c):#x}; 0x170 logo picture at {u(0x170):#x}, {u(0x174)} bytes')
n, libs, kl, xl = u(0x160), u(0x164), u(0x168), u(0x16c)
print(f'{n} library entries at {libs:#x}; kernel library entry at {kl:#x}, XAPI library entry at {xl:#x}')
for i in range(n):
    o = libs - x.base + 16 * i; nm = d[o:o + 8].rstrip(b'\0').decode(); a, b, c, f = struct.unpack_from('<4H', d, o + 8)
    print(f'  {nm:9} {a}.{b}.{c}  flags {f:#06x}: QFE {f & 0x1fff}, approved {f >> 13 & 3} (0 no, 1 possibly, 2 yes), debug build {f >> 15}')
c = x.cert - x.base
print(f'certificate: size {u(c):#x}, time {t(u(c + 4))}, title id {u(c + 8):08X}, allowed media {u(c + 0x9c):#x}, region {u(c + 0xa0):#x}, ratings {u(c + 0xa4):#x}, disc {u(c + 0xa8)}, version {u(c + 0xac)}')
T = struct.unpack('<6I', x.rd(x.tls, 24)); print(f'thread-local data (table at {x.tls:#x}): from {T[0]:#x} to {T[1]:#x}, index at {T[2]:#x}, callbacks {T[3]:#x}, zero fill {T[4]:#x}')
P = [struct.unpack_from('<II', x.rd(0xfc3160, 0x4e8), o) for o in range(0, 0x4e8, 8)]; import collections
print(f'.XTLID: {len(P)} pairs (number, address), the first is {P[0][0]:#x}, {P[0][1]:#x}; the addresses of the rest by section: ' + ', '.join(f'{k} {v}' for k, v in collections.Counter(x.where(a) for i, a in P[1:]).most_common()) + f'; lowest address in .text {min(a for i, a in P[1:] if x.where(a) == ".text"):#x}')
for nm, va, vs, ra, rs, fl in x.sec:
    print(f'  {nm:10} {va:#08x} {vs:#8x} flags {fl:#x}: ' + ' '.join(w for b, w in ((1, 'writable'), (2, 'preload'), (4, 'executable'), (8, 'inserted-file'), (0x10, 'head-read-only'), (0x20, 'tail-read-only')) if fl & b))
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
