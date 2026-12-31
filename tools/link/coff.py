"""Shared parts of the link tools: read a compiler object file (COFF), read the game's program (PE).
Nothing here builds or changes anything.
  Obj(path)   .sections: list of Sec (name, data, size, align, flags, relocs, comdat selection, number)
              Obj(name, bytes) reads an object that is a member of a library file
              .symbols : list of Sym or None (None fills the places of auxiliary records, so indexes stay the compiler's)
  imports(exe, address) the import tables of a program
  insert_pieces(bytes, new) an object with more pieces in it (removed.tsv)
  Exe(path)   .sec: the sections as (name, address, real size, file offset, flags); .rd(address, n); .u32(address)
              Exe() without a path is the game's program AS KONAMI BUILT IT: the places changed by hand later hold Konami's bytes
              again (tools/hand-edits.tsv, the same table tools/match.py uses). .now is the file as it is today, .edits the table.
Usage as a program:  python3 -I tools/link/coff.py file.obj     prints sections and symbols."""
import sys
if __name__=='__main__' and len(sys.argv)<2: sys.exit(__doc__)
import struct, pathlib, sys, zlib
u = lambda b, f, o: struct.unpack_from('<' + f, b, o)
R = pathlib.Path(__file__).resolve().parent.parent.parent
import os as _os
WORK = R / ('work/link' + ('-' + _os.environ['SH4_LINK'] if _os.environ.get('SH4_LINK') else ''))   # a folder of your own: SH4_LINK=name
BASE = 0x400000
_lock = None
def lock():
    """One run at a time in WORK: two would write over each other's objects, and one could take the other's for its own. A second run waits here until the first has ended, and so
    does the next one after a run was killed whose build.py still works. -> what subprocess.run needs so that a tool started from here shares the lock."""
    global _lock
    import fcntl
    if _lock is None:
        WORK.mkdir(parents=True, exist_ok=True); f = WORK / 'lock'; fd = _os.environ.get('SH4_LOCK', '')
        try: mine = fd.isdigit() and f.exists() and _os.path.samestat(_os.fstat(int(fd)), f.stat())          # the tool that started this one has it already
        except OSError: mine = False
        _lock = int(fd) if mine else _os.open(f, _os.O_RDWR | _os.O_CREAT, 0o644)
        try: fcntl.flock(_lock, fcntl.LOCK_EX | fcntl.LOCK_NB)
        except BlockingIOError:
            print(f'(another run of the link tools is at work in {WORK.relative_to(R)}; waiting for its end)', file=sys.stderr, flush=True); fcntl.flock(_lock, fcntl.LOCK_EX)
    return dict(pass_fds=(_lock,), env={**_os.environ, 'SH4_LOCK': str(_lock)})
crc = lambda d: zlib.crc32(d, 0xffffffff) ^ 0xffffffff        # the checksum the compiler writes for a section, and the linker into the .pdb

class Sec:
    __slots__ = 'num name data size align flags relocs sel assoc comdat_sym'.split()
    def kind(s):   # .text, .data, .rdata, .bss ... without the $ part
        return s.name.split('$')[0]
    def __repr__(s): return f'<{s.num} {s.name} {s.size:#x} al{s.align} sel{s.sel}>'

class Sym:
    __slots__ = 'idx name value sec type cls naux aux'.split()
    def is_func(s): return s.type == 0x20
    def __repr__(s): return f'<{s.name} sec{s.sec} +{s.value:#x} cls{s.cls}>'

class Obj:
    def __init__(s, path, b=None):          # b: the object's bytes, when it is a member of a library file and not a file of its own
        s.path = pathlib.Path(path); b = s.b = s.path.read_bytes() if b is None else b
        mach, n, ts, sp, ns, opt, ch = u(b, 'HHIIIHH', 0)
        st = sp + 18 * ns
        def lname(raw):
            if raw[:1] == b'/': return b[st + int(raw[1:].rstrip(b'\0')):].split(b'\0', 1)[0].decode('latin1')
            return raw.rstrip(b'\0').decode('latin1')
        s.sections = []
        for i in range(n):
            nm, vs, va, rs, ro, rp, lp, nr, nl, fl = u(b, '8s6I2HI', 20 + opt + 40 * i)
            x = Sec(); x.num = i + 1; x.name = lname(nm); x.size = rs; x.flags = fl
            x.data = b[ro:ro + rs] if ro and not fl & 0x80 else None     # None: uninitialised (.bss)
            a = fl >> 20 & 15; x.align = 1 << (a - 1) if a else 1
            x.relocs = [u(b, 'IIH', rp + 10 * j) for j in range(nr)]      # (offset, symbol index, type) 6 = DIR32, 7 = DIR32NB, 0x14 = REL32
            x.sel = 0; x.assoc = 0; x.comdat_sym = None
            s.sections.append(x)
        s.symbols = []; i = 0
        while i < ns:
            e = b[sp + 18 * i: sp + 18 * i + 18]
            nm = e[:8].rstrip(b'\0').decode('latin1') if e[:4] != b'\0' * 4 else b[st + u(e, 'I', 4)[0]:].split(b'\0', 1)[0].decode('latin1')
            v, sec, t, cl, ax = u(e, 'IhHBB', 8)
            y = Sym(); y.idx = i; y.name = nm; y.value = v; y.sec = sec; y.type = t; y.cls = cl; y.naux = ax
            y.aux = b[sp + 18 * (i + 1): sp + 18 * (i + 1 + ax)]
            s.symbols.append(y); s.symbols += [None] * ax
            if cl == 3 and ax and sec > 0 and v == 0 and nm == s.sections[sec - 1].name:   # the section's own record: COMDAT facts
                ln, nr2, nl2, chk, num, sel = u(y.aux, 'IHHIHB', 0)
                s.sections[sec - 1].sel = sel if s.sections[sec - 1].flags & 0x1000 else 0; s.sections[sec - 1].assoc = num
            i += 1 + ax
        for y in s.symbols:     # the name a COMDAT section goes by: the first other symbol in it
            if y and y.sec > 0:
                x = s.sections[y.sec - 1]
                if x.sel and x.comdat_sym is None and not (y.cls == 3 and y.name == x.name): x.comdat_sym = y
    def syms_in(s, secnum):
        return sorted((y for y in s.symbols if y and y.sec == secnum and not (y.cls == 3 and y.naux and y.name == s.sections[secnum - 1].name)), key=lambda y: (y.value, y.idx))

class Exe:
    def __init__(s, path=None):
        b = s.b = s.now = pathlib.Path(path or R / 'work/sh4.exe').read_bytes()
        pe = u(b, 'I', 60)[0]; n = u(b, 'H', pe + 6)[0]; so = pe + 24 + u(b, 'H', pe + 20)[0]; s.sec = []
        for i in range(n):
            nm, vs, va, rs, ro = u(b, '8s4I', so + 40 * i); fl = u(b, 'I', so + 40 * i + 36)[0]
            # this program's header was rewritten by an unpacking tool: 'raw size' holds the real size of the bytes in the file
            s.sec.append((nm.rstrip(b'\0').decode(), BASE + va, min(rs, vs), ro, fl, vs))
        s.edits = []          # (address, Konami's bytes, today's bytes, 'sure' | 'inferred', what)
        if path is None:      # the game: take the changes by hand back. A table that does not fit the file stops everything.
            b = bytearray(b)
            for l in (R / 'tools/hand-edits.tsv').read_text().splitlines():
                if not l.startswith('0x'): continue
                q = l.split('\t'); a = int(q[0], 16); k, w = bytes.fromhex(q[1]), bytes.fromhex(q[2]); o = s.off(a)
                if o is None or len(k) != len(w) or b[o:o + len(w)] != w: raise SystemExit(f'tools/hand-edits.tsv: {a:#x} does not hold {w.hex()} in work/sh4.exe')
                b[o:o + len(k)] = k; s.edits.append((a, k, w, q[3] if len(q) > 3 else '', q[4] if len(q) > 4 else ''))
            s.b = bytes(b)
    def off(s, a):
        for nm, va, rs, ro, fl, vs in s.sec:
            if va <= a < va + rs: return ro + a - va
        return None
    def rd(s, a, n):
        o = s.off(a); return s.b[o:o + n] if o is not None else b''
    def rdz(s, a, n):
        """like rd, but where the file leaves out zero bytes at a section's end (.data1 here) they are given as zeros"""
        d = s.rd(a, n)
        if d and len(d) < n and any(va <= a and a + n <= va + vs for nm, va, rs, ro, fl, vs in s.sec if nm != '.data'): d += bytes(n - len(d))
        return d
    def u32(s, a): return u(s.rd(a, 4), 'I', 0)[0]
    def secname(s, a):
        for nm, va, rs, ro, fl, vs in s.sec:
            if va <= a < va + vs: return nm
        return None

IMPDIR = 0x5d3524               # the game's import directory
def imports(e, dirva):
    """the import tables of a program (Exe): [(dll, [(name or None, hint or number, address of the entry, address of the name)])] in the directory's order"""
    out = []; i = 0
    while True:
        ilt, ts, fwd, name, iat = u(e.b, '5I', e.off(dirva) + 20 * i)
        if not (ilt or name or iat): return out
        dll = e.b[e.off(BASE + name):].split(b'\0', 1)[0].decode(); fs = []; j = 0
        while True:
            v = u(e.b, 'I', e.off(BASE + ilt) + 4 * j)[0]
            if not v: break
            if v & 0x80000000: fs.append((None, v & 0xffff, BASE + iat + 4 * j, None))
            else: o = e.off(BASE + v); fs.append((e.b[o + 2:].split(b'\0', 1)[0].decode(), u(e.b, 'H', o)[0], BASE + iat + 4 * j, BASE + v))
            j += 1
        out.append((dll, fs)); i += 1

def insert_pieces(b, new):
    """the bytes of an object with more shared pieces in it (COMDAT, "any"): new [(section number it goes in front of, section name, its bytes,
    its public name)]; a number behind the last section: at the end. Everything else stays as the compiler wrote it, with the numbers moved on."""
    mach, n, ts, sp, ns, opt, ch = u(b, 'HHIIIHH', 0); h0 = 20 + opt; st = sp + 18 * ns; k = 40 * len(new)
    heads = [bytearray(b[h0 + 40 * i:h0 + 40 * i + 40]) for i in range(n)]; strtab = bytearray(b[st:]); syms = bytearray(b[sp:st])
    for h in heads:
        for o in (20, 24, 28):      # where its bytes, links and line numbers stand in the file
            if u(h, 'I', o)[0]: struct.pack_into('<I', h, o, u(h, 'I', o)[0] + k)
    new = sorted(new, key=lambda x: x[0]); moved = lambda num: num + sum(1 for x in new if x[0] <= num)
    i = 0
    while i < ns:
        sec, = u(syms, 'h', 18 * i + 12); cl, ax = syms[18 * i + 16], syms[18 * i + 17]
        if sec > 0: struct.pack_into('<h', syms, 18 * i + 12, moved(sec))
        if sec > 0 and cl == 3 and ax and u(syms, 'I', 18 * i + 8)[0] == 0 and syms[18 * i + 18 + 14] == 5: struct.pack_into('<H', syms, 18 * i + 18 + 12, moved(u(syms, 'H', 18 * i + 18 + 12)[0]))      # goes with another section
        i += 1 + ax
    def nm8(s):
        s = s.encode('latin1')
        if len(s) <= 8: return s.ljust(8, b'\0')
        o = len(strtab); strtab.extend(s + b'\0'); return struct.pack('<II', 0, o)
    data = bytearray(); at = sp + k; out = []; add = bytearray(); j = 0
    for num in range(1, n + 2):
        while j < len(new) and (new[j][0] == num or num == n + 1):
            q, name, d, pub = new[j]; j += 1; code = name.startswith('.text'); out.append(struct.pack('<8sIIIIIIHHI', name.encode(), 0, 0, len(d), at + len(data), 0, 0, 0, 0, 0x60501020 if code else {1: 0x40101040, 8: 0x40401040}.get(len(d), 0x40301040)))
            data += d; add += nm8(name) + struct.pack('<IhHBB', 0, len(out), 0, 3, 1) + struct.pack('<IHHIHB3x', len(d), 0, 0, crc(d), 0, 2) + nm8(pub) + struct.pack('<IhHBB', 0, len(out), 0x20 if code else 0, 2, 0)
        if num <= n: out.append(bytes(heads[num - 1]))
    struct.pack_into('<I', strtab, 0, len(strtab))
    return struct.pack('<HHIIIHH', mach, n + len(new), ts, sp + k + len(data), ns + len(add) // 18, opt, ch) + b[20:h0] + b''.join(out) + b[h0 + 40 * n:sp] + bytes(data) + bytes(syms) + bytes(add) + bytes(strtab)

def plain(n):   # the compiler's name -> the name used in the source (same rule as tools/match.py)
    if n.startswith('?'):
        special = {'?0': '{c}', '?1': '~{c}'}
        if n[1:3] in special and '$' not in n.split('@@')[0]:
            q = n[3:].split('@@')[0].split('@'); return '::'.join(q[::-1]) + '::' + special[n[1:3]].format(c=q[0])
        q = n[1:].split('@@')[0]
        return n if '?' in q or '$' in q else '::'.join(q.split('@')[::-1])
    if n.startswith('@'): return n[1:].split('@')[0]
    n = n.split('@')[0]; return n[1:] if n.startswith('_') else n

if __name__ == '__main__':
    o = Obj(sys.argv[1])
    for x in o.sections:
        print(f'{x.num:3} {x.name:10} size {x.size:#7x} align {x.align:2} flags {x.flags:#010x} relocs {len(x.relocs):4} comdat {x.sel} {x.comdat_sym.name if x.comdat_sym else ""}')
    if '-s' in sys.argv:
        for y in o.symbols:
            if y: print(f'{y.idx:4} sec {y.sec:3} +{y.value:#7x} type {y.type:#x} cls {y.cls} {y.name}')
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
