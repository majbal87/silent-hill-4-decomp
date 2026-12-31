"""Compare the game's table of data files (sf_file_table: name, size, place in sf_als_table) in three places:
the Xbox program, the PC program (work/sh4.exe, address from work/symbols.tsv), and the source file the developers left on the Xbox disc
(original/xbox-us/data/xbox_sf_files.c). Also says which of the Xbox table's names are files on the Xbox disc.
The Xbox table is found by the address of the text "rl_sdb.bin" (entry 1) standing in the data.
Usage: python3 -I tools/xbox/filetable.py [-v]      -v lists every entry that differs"""
import sys, re, struct, pathlib
R = pathlib.Path(__file__).resolve().parent.parent.parent; sys.path.insert(0, str(R / 'tools/xbox'))
from xbe import Xbe
x = Xbe()
def zx(a):
    b = x.rd(a, 64); return b[:b.index(b'\0')].decode('latin1') if a and b'\0' in b else None
nm = next(va + m.start() for n, va, vs, ra, rs, fl in x.sec for m in re.finditer(rb'(?<=\x00)rl_sdb\.bin\x00', x.b[ra:ra + rs]))
dn, dva, dvs, dra, drs, _ = next(s for s in x.sec if s[0] == '.data'); d = x.b[dra:dra + drs]
start = dva + d.find(struct.pack('<I', nm)) - 12
X = []; a = start
while True:
    p, size, idx = struct.unpack('<Iii', x.rd(a, 12)); n = zx(p)
    if n is None or not (0x1fc680 <= p < 0x20fea0): break
    X.append((n, size, idx)); a += 12
print(f'Xbox program: table at {start:#x}, {len(X)} entries, up to {a:#x}')
pb = (R / 'work/sh4.exe').read_bytes(); pe = struct.unpack_from('<I', pb, 0x3c)[0]; base = struct.unpack_from('<I', pb, pe + 52)[0]
S = [struct.unpack_from('<8sIIII', pb, pe + 24 + struct.unpack_from('<H', pb, pe + 20)[0] + 40 * i) for i in range(struct.unpack_from('<H', pb, pe + 6)[0])]
def off(v): return next(ra + v - base - va for _, vs, va, rs, ra in S if va <= v - base < va + max(vs, rs))
def zp(v):
    o = off(v); return pb[o:pb.index(b'\0', o)].decode('latin1')
pa = next(int(l.split('\t')[0], 16) for l in (R / 'work/symbols.tsv').read_text().split('\n') if l.split('\t')[1:2] == ['sf_file_table'])
P = []
for i in range(729):
    p, size, idx = struct.unpack_from('<Iii', pb, off(pa) + 12 * i); P.append((zp(p), size, idx))
print(f'PC program: table at {pa:#x}, 729 entries (the count in src/sh4/sys/storage/sf_filetable.c)')
c = (R / 'original/xbox-us/data/xbox_sf_files.c').read_text(errors='replace')
C = [(m[1], int(m[2]), int(m[3])) for m in re.finditer(r'\{\s*"([^"]*)",\s*(-?\d+),\s*(-?\d+)\s*\}', c)]
print(f'xbox_sf_files.c on the disc: {len(C)} entries; equal to the Xbox program\'s table: names {[a[0] for a in C] == [a[0] for a in X]}, sizes {[a[1] for a in C] == [a[1] for a in X]}, third number {[a[2] for a in C] == [a[2] for a in X]}')
disc = {}
for sub in ('data', 'demo', 'movie'):
    for f in (R / 'original/xbox-us' / sub).iterdir(): disc[f.name.lower()] = (sub, f.stat().st_size)
on = [(i, n, s) for i, (n, s, k) in enumerate(X) if n.lower() in disc]
print(f'Xbox table names that are files on the disc: {len(on)} of {len(X)}; of these with the size the table gives: {sum(disc[n.lower()][1] == s for i, n, s in on)}')
miss = [(i, n) for i, (n, s, k) in enumerate(X) if n.lower() not in disc]; print('  not on the disc: ' + ', '.join(f'{i}:{n}' for i, n in miss))
tn = {n.lower() for n, s, k in X}; print('  on the disc but not in the table: ' + ', '.join(sorted(f'{v[0]}/{k}' for k, v in disc.items() if k not in tn)))
px, pp = {n: (z, k) for n, z, k in X}, {n: (z, k) for n, z, k in P}; both = [n for n, z, k in X if n in pp]
print(f'Xbox against PC by name: in both {len(both)}; of these the same size {sum(px[n][0] == pp[n][0] for n in both)}, the same third number {sum(px[n][1] == pp[n][1] for n in both)}; the same order {both == [n for n, z, k in P if n in px]}')
print('  only in the Xbox table: ' + ', '.join(f'{i}:{n}' for i, (n, z, k) in enumerate(X) if n not in pp))
print('  only in the PC table: ' + ', '.join(f'{i}:{n}' for i, (n, z, k) in enumerate(P) if n not in px))
ext = lambda n: n.rsplit('.', 1)[-1].lower()
for e in sorted({ext(n) for n in both}): L = [n for n in both if ext(n) == e]; print(f'  .{e}: {len(L)} in both, same size {sum(px[n][0] == pp[n][0] for n in L)}, Xbox larger {sum(px[n][0] > pp[n][0] for n in L)}, PC larger {sum(px[n][0] < pp[n][0] for n in L)}; bytes Xbox {sum(px[n][0] for n in L)}, PC {sum(pp[n][0] for n in L)}')
if '-v' in sys.argv:
    for n in both:
        if px[n] != pp[n]: print(f'  {n}: Xbox size {px[n][0]} index {px[n][1]}, PC size {pp[n][0]} index {pp[n][1]}')
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
