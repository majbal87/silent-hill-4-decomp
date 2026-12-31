"""Read the Xbox program (default.xbe). Nothing here builds or changes anything.
  Xbe(path)  .sec: the sections as (name, address, size in memory, file offset, size in the file); .rd(address, n); .u32(address)
             .text: (address, bytes) of the section .text, where the game's own code is
             .entry, .thunk: where the program starts, and its table of kernel functions; .libs: Microsoft's libraries by name and version
             .right: is it the program this project was made from, by its checksum (SHA1)? Without a path, so with the owner's file, a wrong one is said on the error output:
             another release or a damaged copy would give results that mean nothing. A file named on purpose is only described
Usage as a program:  python3 -I tools/xbox/xbe.py [original/xbox-us/default.xbe]     describes the file. Exit status: 0 the right one, 1 another."""
import sys, os, struct, pathlib, datetime, hashlib
R = pathlib.Path(__file__).resolve().parent.parent.parent
DEFAULT = R / os.environ.get('SH4_XBOX_XBE', 'original/xbox-us/default.xbe')      # the variable: another file in its place, for tools/xbox/prove_judge.py
SHA1 = 'b1de953b8a85c99a60442ab9c3e0a5e60c8823f9'; SIZE = 3334144      # the American disc's default.xbe, built June 29, 2004
WRONG = 'NOT THE RIGHT PROGRAM: {} has {} bytes and SHA-1 {}; the American disc\'s default.xbe has {} bytes and {}. It is another release, a changed file or a damaged copy: nothing the tools say with it counts.'
_said = set()
u = lambda b, f, o: struct.unpack_from('<' + f, b, o)

class Xbe:
    def __init__(s, path=DEFAULT):
        d = s.b = pathlib.Path(path).read_bytes()
        if d[:4] != b'XBEH': raise SystemExit(f'{path}: not an Xbox program')
        h = hashlib.sha1(d).hexdigest(); s.right = h == SHA1; s.wrong = '' if s.right else WRONG.format(path, len(d), h, SIZE, SHA1)
        if not s.right and pathlib.Path(path) == DEFAULT and path not in _said: _said.add(path); print(s.wrong, file=sys.stderr, flush=True)
        s.base, s.hdr, s.image = u(d, 'I', 0x104)[0], u(d, 'I', 0x108)[0], u(d, 'I', 0x10c)[0]
        s.time, s.cert, nsec, secs = u(d, '4I', 0x114)
        entry, s.tls = u(d, 'I', 0x128)[0], u(d, 'I', 0x12c)[0]
        s.pe_time = u(d, 'I', 0x148)[0]; dbg = u(d, 'I', 0x14c)[0]; thunk = u(d, 'I', 0x158)[0]
        nlib, libs = u(d, 'II', 0x160)
        # the two addresses are scrambled with one of two keys: the shop version's or the developers' (debug)
        s.debug = not (s.base <= entry ^ 0xA8FC57AB < s.base + s.image)
        s.entry = entry ^ (0x94859D4B if s.debug else 0xA8FC57AB); s.thunk = thunk ^ (0xEFB1F152 if s.debug else 0x5B6D40B6)
        z = lambda a: d[a - s.base:d.index(b'\0', a - s.base)].decode('latin1')
        s.path = z(dbg) if dbg else ''
        s.sec = []
        for i in range(nsec):
            fl, va, vs, ra, rs, na = u(d, '6I', secs - s.base + 0x38 * i); s.sec.append((z(na), va, vs, ra, rs, fl))
        s.libs = [(d[o:o + 8].rstrip(b'\0').decode(), *u(d, '4H', o + 8)) for o in (libs - s.base + 16 * i for i in range(nlib))]
        c = s.cert - s.base
        s.cert_time, s.title_id = u(d, 'II', c + 4); s.title = d[c + 12:c + 92].decode('utf-16le').rstrip('\0')
        s.media, s.region, s.rating, s.disc, s.version = u(d, '5I', c + 0x9c)
        n, va, vs, ra, rs, fl = next(x for x in s.sec if x[0] == '.text'); s.text = (va, d[ra:ra + rs])
    def rd(s, a, n):
        for nm, va, vs, ra, rs, fl in s.sec:
            if va <= a < va + vs: return (s.b[ra + a - va:ra + min(a - va + n, rs)] + bytes(n))[:n] if a - va < rs else bytes(n)
        return b''
    def u32(s, a): return u(s.rd(a, 4), 'I', 0)[0]
    def where(s, a): return next((nm for nm, va, vs, ra, rs, fl in s.sec if va <= a < va + vs), None)

if __name__ == '__main__':
    p = pathlib.Path(sys.argv[1]) if len(sys.argv) > 1 else DEFAULT
    if not p.is_file(): sys.exit(__doc__)
    x = Xbe(p); t = lambda v: datetime.datetime.fromtimestamp(v, datetime.timezone.utc).strftime('%Y-%m-%d %H:%M:%S UTC')
    print(f'{p}: {len(x.b)} bytes, SHA-1 {hashlib.sha1(x.b).hexdigest()}: ' + ('the right one, the American disc\'s program' if x.right else 'NOT the American disc\'s program'))
    print(f'title {x.title!r}, id {x.title_id:08X}, region flags {x.region:#x} (1 North America, 2 Japan, 4 rest of the world), version {x.version}, {"debug" if x.debug else "shop"} keys')
    print(f'built {t(x.time)}, certificate {t(x.cert_time)}; made from {x.path}')
    print(f'loaded at {x.base:#x}, {x.image:#x} bytes; starts at {x.entry:#x}; kernel table at {x.thunk:#x}')
    for nm, va, vs, ra, rs, fl in x.sec: print(f'  {nm:10} {va:08x}  {vs:8x} in memory  {rs:8x} in the file  flags {fl:x}')
    print('libraries: ' + ', '.join(f'{n} {a}.{b}.{c}' for n, a, b, c, f in x.libs)); sys.exit(0 if x.right else 1)
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
