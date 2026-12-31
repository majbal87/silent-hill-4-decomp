"""hooks.py: five more reading copies of the compiler, made by make.py into toolchain/patched/:
  bin_xj   prints what the branch optimiser does after register allocation: jump threading, label merging and the merging of
           equal ends of branches ("cross-jumping")                                   (xjlog.c; read with xj.py)
  bin_ord  prints how the operands of + * & | ^ == != are sorted                      (ordlog.c; read with operands.py)
  bin_il   prints the compiler's own instructions of a function at the borders of its stages  (illog.c; read with stages.py)
  bin_expr prints the table of distinct expressions, on whose numbers float operands are ordered  (exprlog.c; read with exprs.py)
  bin_tie  prints the 64 lists of constants and addresses on which the ties hang                   (tielog.c; read with ties.py)
Unlike the four older copies these get a new section (.trc) at the end of C2.DLL for the logger and its storage; at each hooked
address the first instructions (5 bytes or more, listed below with their lengths and old bytes) move into a small stub that first
calls `logger(tag, registers)`. The registers as pushad left them: r[0]=edi r[1]=esi r[2]=ebp r[3]=esp-4 r[4]=ebx r[5]=edx r[6]=ecx r[7]=eax.
They only read along: the real compiler alone proves a match. Addresses are those of C2.DLL 13.00.9466."""
import struct, pathlib, shutil
HERE = pathlib.Path(__file__).resolve().parent
IB = 0x10700000; SEC = 0x108ac000; SECSZ = 0x200000; LOGGER = SEC + 0x48000   # the logger's own storage: fixed addresses from 0x109ac000
XJ = [
    (0x1075632d, 0x1, [1, 1, 1, 2], '5356578bf8'),
    (0x10756f08, 0x2, [7], '833d945f891002'),
    (0x10779cff, 0x3, [3, 5], '83ec64a118648910'),
    (0x10755fcc, 0x4, [3, 4], '83ec108b542414'),
    (0x10756129, 0x100, [2, 6], '85c00f8589fcffff'),
    (0x10756138, 0x101, [2, 6], '85c00f84edfeffff'),
    (0x10756240, 0x102, [2, 2, 1], '85c0751553'),
    (0x1075624a, 0x103, [2, 6], '85c00f843cfdffff'),
    (0x10755e84, 0x104, [2, 2, 2], '85c074148b2b'),
    (0x1075616e, 0x105, [2, 6], '85c00f84b7feffff'),
    (0x10755ed6, 0x106, [2, 6], '85c00f8541ffffff'),
    (0x10755ee5, 0x107, [2, 6], '85c00f8532ffffff'),
    (0x10755f0c, 0x108, [2, 6], '85c00f85adfeffff'),
    (0x10755f1b, 0x109, [2, 6], '85c00f85a5feffff'),
    (0x10755f28, 0x10a, [2, 6], '85c00f85a7feffff'),
    (0x10755f3e, 0x10b, [2, 6], '85c00f85d9feffff'),
    (0x10755f51, 0x10c, [2, 6], '85c00f85c6feffff'),
    (0x10755f86, 0x10d, [2, 6], '85c00f8591feffff'),
    (0x10755db5, 0x10e, [5], 'e9e0010000'),
    (0x10755d1e, 0x10f, [8], 'c744241401000000'),
    (0x1075627d, 0x110, [4, 8], '8b6c2410c744241401000000'),
    (0x107560ab, 0x111, [2, 6], '85c00f8594000000'),
    (0x10755e10, 0x112, [2, 6], '85c00f8415020000'),
]
ORD = [
    (0x1070ef5b, 0x1, [5], 'e8fb210000'),
    (0x1070ef60, 0x2, [3, 2], '894528eba9'),
    (0x107bb3bf, 0x3, [5], 'e8f6d2faff'),
    (0x1070d76e, 0x4, [5], 'e8e8390000'),
    (0x10741397, 0x6, [5], 'e8bffdfcff'),
]
IL = [
    (0x107bb3bf, 0x1, [5], 'e8f6d2faff'),
    (0x107bb3ce, 0x2, [5], 'e81ba2f7ff'),
    (0x107bb3dd, 0x3, [5], 'e89c24f7ff'),
    (0x107bb3f8, 0x4, [5], 'e8c00ff6ff'),
    (0x107bb3ff, 0x5, [5], 'e89213f6ff'),
    (0x107bb406, 0x6, [5], 'e888ecf9ff'),
    (0x1076873d, 0x10, [5], 'e89b7f0000'),
    (0x1076876f, 0x11, [5], 'e81641fdff'),
    (0x10768783, 0x12, [5], 'e8f845faff'),
    (0x1076879c, 0x13, [5], 'e8fe41fdff'),
    (0x107687f1, 0x14, [5], 'e8f4d1fcff'),
    (0x10768809, 0x15, [5], 'e80a3cfaff'),
    (0x1076880f, 0x16, [5], 'e8bfd4fcff'),
    (0x10768816, 0x17, [5], 'e84836faff'),
    (0x1076881c, 0x18, [5], 'e8f134faff'),
    (0x10768824, 0x19, [5], 'e84d46faff'),
    (0x10768832, 0x1a, [5], 'e853d3fcff'),
    (0x10768846, 0x1b, [5], 'e88ac3faff'),
    (0x1073ca7e, 0x40, [5], 'e8ba040000'),
    (0x1073caac, 0x41, [5], 'e83c030000'),
    (0x1073cab5, 0x42, [5], 'e815fbffff'),
    (0x1073cb94, 0x43, [5], 'e831e9ffff'),
    (0x1073cbc5, 0x44, [5], 'e850d1ffff'),
    (0x1073cbd6, 0x45, [5], 'e8a3c9ffff'),
    (0x1073cc52, 0x46, [5], 'e808c4ffff'),
    (0x1073cc84, 0x47, [5], 'e897aeffff'),
    (0x1073cc8c, 0x48, [5], 'e8a39fffff'),
    (0x1073cd2b, 0x49, [5], 'e8119bffff'),
    (0x1073cd3f, 0x4a, [5], 'e8fe93ffff'),
    (0x1073cdd4, 0x4b, [5], 'e8148bffff'),
]
EXPR = [
    (0x107bb3bf, 0x3, [5], 'e8f6d2faff'),
    (0x10706e34, 0x1, [2, 3], '8bf88b5f1c'),
]
TIE = [
    (0x10721e55, 0x1, [1, 1, 1, 2], '51535533c0'),
    (0x107181ae, 0x2, [1, 2, 1, 1], '5f8bc65e5b'),
]

def build(make, name, src, hooks, verbose=False):
    b = bytearray((make.BIN / 'C2.DLL').read_bytes())
    code, sym = make.link(HERE / src, LOGGER); assert len(code) < 0x8000, len(code)
    sec = bytearray(SECSZ); sec[LOGGER - SEC:LOGGER - SEC + len(code)] = code; pos = 0
    if verbose: sec[0x109ac404 - SEC] = 1
    for f, tag, lens, old in hooks:
        o = make.va2off(f); ln = sum(lens); assert b[o:o + ln].hex() == old, hex(f)
        t = bytearray(b'\x9c\x60\x8b\xc4\x83\xec\x6c\xdd\x34\x24\x50\x68' + struct.pack('<I', tag))   # pushfd; pushad; mov eax,esp; sub esp,108; fnsave [esp]; push eax; push tag
        at = SEC + pos + len(t); t += b'\xe8' + struct.pack('<i', sym['logger'] - (at + 5))
        t += b'\x83\xc4\x08\xdd\x24\x24\x83\xc4\x6c\x61\x9d'                                        # add esp,8; frstor [esp]; add esp,108; popad; popfd
        a = f
        for n in lens:                                                                                  # the moved instructions; jumps and calls get their new distance
            r = bytes(b[make.va2off(a):make.va2off(a) + n]); tg = None
            if r[0] in (0xe8, 0xe9) and n == 5: op, tg = r[:1], a + 5 + struct.unpack('<i', r[1:])[0]
            elif r[0] == 0xeb and n == 2: op, tg = b'\xe9', a + 2 + struct.unpack('<b', r[1:])[0]
            elif 0x70 <= r[0] <= 0x7f and n == 2: op, tg = bytes([0x0f, r[0] + 0x10]), a + 2 + struct.unpack('<b', r[1:])[0]
            elif r[0] == 0x0f and 0x80 <= r[1] <= 0x8f and n == 6: op, tg = r[:2], a + 6 + struct.unpack('<i', r[2:])[0]
            if tg is None: t += r
            else: at = SEC + pos + len(t); t += op + struct.pack('<i', tg - (at + len(op) + 4))
            a += n
        at = SEC + pos + len(t); t += b'\xe9' + struct.pack('<i', f + ln - (at + 5))
        sec[pos:pos + len(t)] = t; b[o:o + 5] = b'\xe9' + struct.pack('<i', SEC + pos - (f + 5)); b[o + 5:o + ln] = b'\xcc' * (ln - 5); pos += len(t)
    pe = struct.unpack_from('<I', b, 60)[0]; so = pe + 24 + 0xe0; assert struct.unpack_from('<H', b, pe + 6)[0] == 5
    b[so + 5 * 40:so + 6 * 40] = b'.trc\0\0\0\0' + struct.pack('<IIIIIIHHI', SECSZ, SEC - IB, SECSZ, len(b), 0, 0, 0, 0, 0xE0000060)
    struct.pack_into('<H', b, pe + 6, 6); struct.pack_into('<I', b, pe + 24 + 56, SEC - IB + SECSZ); b += sec
    d = make.OUT / name; d.mkdir(parents=True, exist_ok=True)
    for q in ('C1.DLL', 'CL.EXE', 'CL.EXE.CONFIG', 'msobj10.dll', 'mspdb70.dll', 'MSVCR70.DLL'): shutil.copy(make.BIN / q, d / q)
    (d / 'C2.DLL').write_bytes(b); return b

def all(make):
    import hashlib
    for name, src, hooks, v in (('bin_xj', 'xjlog.c', XJ, False), ('bin_xjv', 'xjlog.c', XJ, True), ('bin_ord', 'ordlog.c', ORD, False), ('bin_il', 'illog.c', IL, False), ('bin_expr', 'exprlog.c', EXPR, False), ('bin_tie', 'tielog.c', TIE, False)):
        print(f'toolchain/patched/{name}: C2.DLL {hashlib.sha256(build(make, name, src, hooks, v)).hexdigest()[:16]}')
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
