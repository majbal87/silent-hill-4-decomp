"""The resources of the two window programs (sh4check.exe, SH4Config.exe). Nothing to run here; check.py uses it.

  pictures(p, g, D)   writes the icons and bitmaps, which are Konami's drawings and stay out of git, from the player's copy into D/res;
                      the resource script (package/konami/<program>/<program>.rc) names them there
  entries(...)        reads the resources of a program: {(type, name, language): bytes}
  lay_out(E, at)      the resource section as Windows' UpdateResource writes it

Why lay_out: after Konami had linked the two programs, somebody put another manifest into them (it names settings of Windows 10) with
Windows' own function for that, UpdateResource. It writes the whole section anew: the tables level by level, then the contents sorted by
type, name and language, each on a 4-byte line, with the letters "PA" of its filler "PADDINGXXPADDING" in the gaps, and every code page 1252."""
import struct
u = lambda b, f, o: struct.unpack_from('<' + f, b, o)

def entries(g):
    """{(type, name, language): bytes} of a program (check.File), read from its resource section"""
    base = g.base + g.dir(2)[0]; b = g.rdz(base, g.dir(2)[1]); out = {}
    def name(v):
        if not v >> 31: return v
        o = v & 0x7fffffff; return b[o + 2:o + 2 + 2 * u(b, 'H', o)[0]].decode('utf-16le')
    def walk(d, path):
        na, ni = u(b, 'HH', d + 12)
        for i in range(na + ni):
            n, p = u(b, 'II', d + 16 + 8 * i)
            if p >> 31: walk(p & 0x7fffffff, path + (name(n),))
            else: va, size = u(b, 'II', p); out[path + (name(n),)] = g.rdz(g.base + va, size)
    walk(0, ()); return out

def pictures(E, D):
    """the pictures of a program's resources as files: res/bitmap<number>.bmp, res/icon<number>.ico"""
    (D / 'res').mkdir(exist_ok=True); done = []
    for (t, n, l), d in E.items():
        if n in range(30000, 32768): continue          # MFC's own: they come from Microsoft's afxres.rc
        if t == 2:
            size, w, h, planes, bits, how, bytes_, x, y, used, imp = u(d, 'IiiHHIIiiII', 0); colors = used or (1 << bits if bits <= 8 else 0)
            f = D / f'res/bitmap{n}.bmp'; f.write_bytes(b'BM' + struct.pack('<IHHI', 14 + len(d), 0, 0, 14 + size + 4 * colors) + d); done.append((f, len(d)))
        if t == 14:
            k = u(d, 'H', 4)[0]; I = [u(d, 'BBBBHHIH', 6 + 14 * i) for i in range(k)]; at = 6 + 16 * k; head = d[:6]; body = b''
            for w, h, c, r, planes, bits, size, id_ in I:
                x = next(v for (t2, n2, l2), v in E.items() if t2 == 3 and n2 == id_); head += struct.pack('<BBBBHHII', w, h, c, r, planes, bits, len(x), at + len(body)); body += x
            f = D / f'res/icon{n}.ico'; f.write_bytes(head + body); done.append((f, len(body)))
    return done

def lay_out(E, at, code_page=1252, major=4):
    """the section's bytes for resources E {(type, name, language): bytes} (all names numbers), if it stands at `at` in memory (from the program's start)"""
    keys = sorted(E); types = sorted({k[0] for k in keys}); names = sorted({k[:2] for k in keys}); D = {}; pos = 16 + 8 * len(types)
    for t in types: D[(t,)] = pos; pos += 16 + 8 * sum(1 for n in names if n[0] == t)
    for n in names: D[n] = pos; pos += 16 + 8 * sum(1 for k in keys if k[:2] == n)
    for k in keys: D[k] = pos; pos += 16
    table = lambda kids: struct.pack('<IIHHHH', 0, 0, major, 0, 0, len(kids)) + b''.join(struct.pack('<II', k[-1], D[k] | (0 if len(k) == 3 else 1 << 31)) for k in kids)
    out = table([(t,) for t in types]) + b''.join(table([n for n in names if n[0] == t]) for t in types) + b''.join(table([k for k in keys if k[:2] == n]) for n in names)
    heads = b''; body = b''
    for k in keys:
        heads += struct.pack('<IIII', at + pos + len(body), len(E[k]), code_page, 0); body += E[k]; body += b'PA'[:-len(body) % 4] if -len(body) % 4 <= 2 else b'PAD'
    return out + heads + body
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
