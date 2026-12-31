"""Show a piece of the Xbox program (or, with --pc, of work/sh4.exe) as bytes and as text, 16 bytes a line.
Usage: python3 -I tools/xbox/peek.py [--pc] <address> [bytes, default 0x100]"""
import sys, struct, pathlib
R = pathlib.Path(__file__).resolve().parent.parent.parent; sys.path.insert(0, str(R / 'tools/xbox'))
pc = '--pc' in sys.argv; A = [a for a in sys.argv[1:] if a != '--pc']
if not A: sys.exit(__doc__)
a = int(A[0], 16); n = int(A[1], 0) if len(A) > 1 else 0x100
if pc:
    b = (R / 'work/sh4.exe').read_bytes(); pe = struct.unpack_from('<I', b, 0x3c)[0]; base = struct.unpack_from('<I', b, pe + 52)[0]; o = pe + 24 + struct.unpack_from('<H', b, pe + 20)[0]; d = bytes(n)
    for i in range(struct.unpack_from('<H', b, pe + 6)[0]):
        nm, vs, va, rs, ra = struct.unpack_from('<8sIIII', b, o + 40 * i)
        if va <= a - base < va + max(vs, rs): q = a - base - va; d = (b[ra + q:ra + min(q + n, rs)] + bytes(n))[:n]
else:
    from xbe import Xbe
    d = Xbe().rd(a, n)
for i in range(0, len(d), 16):
    r = d[i:i + 16]; print(f'{a + i:08x}  {r.hex(" "):47}  {"".join(chr(c) if 32 <= c < 127 else "." for c in r)}')
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
