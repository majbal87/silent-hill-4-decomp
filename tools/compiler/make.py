"""make.py: makes the four reading copies of the compiler from the real one (toolchain/msvc7.0/Bin), in toolchain/patched/:
  bin_dump     prints what the instruction scheduler chooses in every step       (logger.c; read with dump.py)
  bin_reg      prints what the register allocator works with                     (reglog.c; read with rl.py)
  bin_inl      prints what the inliner decides                                   (inllog.c; read with il.py)
  bin_nosched  the scheduler switched off: the instructions in the order before scheduling  (ccx.sh, presched() of dump.py)
Usage: python3 -I tools/compiler/make.py      (needs clang: the loggers are compiled for i386 and laid into the unused end of C2.DLL's .text)
They only read along: the real compiler alone proves a match. The addresses are those of C2.DLL 13.00.9466 and of no other version;
every place is checked for its old bytes before it is changed."""
import sys, struct, subprocess, pathlib, shutil, tempfile, hashlib
HERE = pathlib.Path(__file__).resolve().parent; R = HERE.parent.parent; BIN = R / 'toolchain/msvc7.0/Bin'; OUT = R / 'toolchain/patched'
sys.path.append(str(HERE.parent)); from setup import need; need('toolchain')
CAVE = 0x1084b810; ROOM = 0x7f0   # unused bytes behind the last function
va2off = lambda va: va - 0x10701000 + 0x1000
call = lambda at, to: b'\xe8' + struct.pack('<i', to - (at + 5))

def link(src, base):
    """compile src with clang for i386 and lay its sections out flat at base; returns (bytes, symbols)"""
    with tempfile.TemporaryDirectory() as d:
        o = pathlib.Path(d) / 'log.o'
        subprocess.run(['clang', '-target', 'i386-unknown-linux-gnu', '-Os', '-ffreestanding', '-fno-pic', '-fno-stack-protector', '-fno-builtin',
                        '-fno-asynchronous-unwind-tables', '-mno-sse', '-c', str(src), '-o', str(o)], check=True)
        e = o.read_bytes()
    shoff, = struct.unpack_from('<I', e, 0x20); shentsize, shnum, shstrndx = struct.unpack_from('<HHH', e, 0x2e)
    S = [struct.unpack_from('<IIIIIIIIII', e, shoff + i * shentsize) for i in range(shnum)]
    names = e[S[shstrndx][4]:S[shstrndx][4] + S[shstrndx][5]]
    nm = lambda off, tab=names: tab[off:tab.index(b'\0', off)].decode()
    addr = {}; blob = bytearray()
    for i, s in enumerate(S):
        if s[1] == 1 and (s[2] & 2) and s[5]:           # PROGBITS, ALLOC
            while len(blob) % max(1, min(s[8], 4)): blob.append(0x90 if not blob else 0)
            addr[i] = base + len(blob); blob += e[s[4]:s[4] + s[5]]
        elif s[1] == 8 and s[5]: raise SystemExit('bss not supported: ' + nm(s[0]))
    symtab = next(s for s in S if s[1] == 2); strtab = S[symtab[6]]
    strs = e[strtab[4]:strtab[4] + strtab[5]]
    syms = [struct.unpack_from('<IIIBBH', e, symtab[4] + k * 16) for k in range(symtab[5] // 16)]
    sval = lambda k: addr[syms[k][5]] + syms[k][1]
    glob = {nm(s[0], strs): addr[s[5]] + s[1] for s in syms if s[5] in addr and s[0]}
    for s in S:
        if s[1] != 9 or s[7] not in addr: continue      # REL for a loaded section
        for k in range(s[5] // 8):
            off, info = struct.unpack_from('<II', e, s[4] + k * 8); t = info & 0xff; sym = info >> 8
            p = addr[s[7]] + off; bo = p - base; a, = struct.unpack_from('<i', blob, bo)
            if t == 1: v = sval(sym) + a                # R_386_32
            elif t in (2, 4): v = sval(sym) + a - p     # R_386_PC32, PLT32
            else: raise SystemExit(f'relocation type {t}')
            struct.pack_into('<I', blob, bo, v & 0xffffffff)
    return bytes(blob), glob

def patch(b, va, old, new):
    o = va2off(va); assert b[o:o + len(old)] == old, (hex(va), b[o:o + len(old)].hex()); assert len(new) == len(old)
    b[o:o + len(new)] = new

def lay(b, at, code):   # into the unused end of .text, which is then declared as used
    o = va2off(at); assert at - CAVE + len(code) <= ROOM and not any(b[o:o + len(code)]), len(code); b[o:o + len(code)] = code
    pe = struct.unpack_from('<I', b, 60)[0]; so = pe + 24 + struct.unpack_from('<H', b, pe + 20)[0]
    assert b[so:so + 5] == b'.text'; struct.pack_into('<I', b, so + 8, 0x14b000)

def dump(b):
    code, sym = link(HERE / 'logger.c', CAVE + 0x30); s = bytearray()
    s += bytes.fromhex('ff742404'); s += call(CAVE + len(s), 0x1075f7be)      # push [esp+4]; the real choice of this step
    s += bytes.fromhex('60ff35cc57891050')                                    # pushad; push [step]; push eax (how many were chosen)
    s += call(CAVE + len(s), sym['logger']); s += bytes.fromhex('83c40861c20400')   # add esp,8; popad; ret 4
    assert len(s) <= 0x30; lay(b, CAVE, bytes(s)); lay(b, CAVE + 0x30, code)
    patch(b, 0x1075f6be, call(0x1075f6be, 0x1075f7be), call(0x1075f6be, CAVE))

def reg(b):
    code, sym = link(HERE / 'reglog.c', CAVE); lay(b, CAVE, code)
    patch(b, 0x1072311b, bytes.fromhex('83ec105355'), call(0x1072311b, sym['stubF']))                 # start of the allocation of a function
    patch(b, 0x10723005, bytes.fromhex('8be88b4014'), call(0x10723005, sym['stubA']))                 # a lifetime is taken from the list
    patch(b, 0x107230b6, bytes.fromhex('8b54242457'), call(0x107230b6, sym['stubB']))                 # its register was chosen
    patch(b, 0x10725dc4, bytes.fromhex('8b6c24240fafc5'), call(0x10725dc4, sym['stubC']) + b'\x90\x90')   # a block was counted
    for at, name, target in ((0x10725668, 'stubX1', 0x1074f745), (0x10726e64, 'stubX2', 0x1072a0f7), (0x10726ee4, 'stubX3', 0x10726fca),
                             (0x1074eaac, 'stubX4', 0x1074f745), (0x107ad6ab, 'stubX5', 0x1074f745), (0x10723368, 'stubH', 0x1072550c)):
        patch(b, at, call(at, target), call(at, sym[name]))                                           # calls that set a lifetime aside

def inl(b):
    code, sym = link(HERE / 'inllog.c', CAVE); lay(b, CAVE, code)
    for at, name, target in ((0x1077154b, 'stubN', 0x107715e6), (0x10768904, 'stubE', 0x1076fc15), (0x10773d7b, 'stubE', 0x1076fc15),
                             (0x10773c2f, 'stubC', 0x10773c48), (0x10771405, 'stubP', 0x10773f1b), (0x10771463, 'stubP', 0x10773f1b)):
        patch(b, at, call(at, target), call(at, sym[name]))
    patch(b, 0x1077178a, bytes.fromhex('a1a8f58610'), call(0x1077178a, sym['stubT']))
    patch(b, 0x1077181c, bytes.fromhex('3b05a4f58610'), call(0x1077181c, sym['stubW']) + b'\x90')

def nosched(b):   # the jump taken once a stretch is seen to have two instructions (`cmp esi,2; jge`): without it no stretch is put into a new order
    patch(b, 0x10760a21, bytes.fromhex('0f8dbffeffff'), b'\x90' * 6)

if __name__ == '__main__':
    for name, f in (('bin_dump', dump), ('bin_reg', reg), ('bin_inl', inl), ('bin_nosched', nosched)):
        b = bytearray((BIN / 'C2.DLL').read_bytes()); f(b); d = OUT / name; d.mkdir(parents=True, exist_ok=True)
        for q in ('C1.DLL', 'CL.EXE', 'CL.EXE.CONFIG', 'msobj10.dll', 'mspdb70.dll', 'MSVCR70.DLL'): shutil.copy(BIN / q, d / q)
        (d / 'C2.DLL').write_bytes(b); print(f'toolchain/patched/{name}: C2.DLL {hashlib.sha256(b).hexdigest()[:16]}')
    import sys; sys.path.insert(0, str(HERE)); import hooks; hooks.all(sys.modules[__name__])
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
