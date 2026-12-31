"""make.py: makes a reading copy of the Xbox tree's compiler (toolchain/msvc7.1, C2.DLL 13.10.3077) in toolchain/patched/xbox_log. It prints
  - the places of the stack frame, before and after the compiler sorts them (read with frame.py)
  - how the operands of + * & | ^ == != are sorted                         (read with operands.py)
More copies, made by the tools that read them when they are not there yet, stand in work/xbox/compiler: `reg` (registers.py, reg71.c: the register allocator, list REG), `il`
(stages.py, il71.c: the steps of the back end, list IL), `order` (order.py, ordlog71.c: the order of the instructions), `weights` (weights.py, reglog71.c: which value gets which
register, with its weight) and `joins` (joins.py, xjlog71.c: equal ends of branches).
They only read along; the real compiler alone proves a match. The places in C2.DLL were found by reading its instructions, or by laying them beside 7.0's (tools/compiler/make.py
and hooks.py: the routines are the same), and each is checked for its old bytes before it is changed. The way of building it is tools/compiler/hooks.py's, made for 7.0. Needs clang."""
import sys, struct, pathlib, shutil
HERE = pathlib.Path(__file__).resolve().parent; R = HERE.parent.parent.parent; BIN = R / 'toolchain/msvc7.1/Bin'; OUT = R / 'toolchain/patched/xbox_log'
sys.path.insert(0, str(R / 'tools/compiler')); sys.path.insert(1, str(R / 'tools'))
IB = 0x10700000; SEC = 0x108c8000; SECSZ = 0x60000; LOGGER = SEC + 0x48000
HOOKS = [                                                     # place, tag, lengths of the instructions that move, their bytes
    (0x10790da8, 1, [6], '81ff80000000'),                     # cmp edi, 0x80: all places are known, edi is the frame's size
    (0x107ae0bf, 2, [5], 'e9152dfeff'),                       # behind the sort, which only runs for more than 0x80 bytes
    (0x1075cd0c, 3, [5], 'e8e2d50000'),                       # the call that sorts the operands of one operation
    (0x1075cd16, 4, [5], 'e86d060000'),                       # a little behind it (the instruction next to it is jumped to and cannot move)
]
ORDER = [
    (0x107b5338, 1, [1, 7], '510fbf0d787d8a10'),              # a stretch of instructions is ready to be put in order; eax: the stretch
    (0x107b5492, 2, [2, 3], '8bd883fb01'),                    # one step is decided; eax: how many it takes
    (0x10785284, 3, [7], '8b04b538978a10'),                   # a scratch register was picked for an instruction that is cut in two; esi: which
]
REGISTERS = [
    (0x107821a7, 1, [3, 1, 1], '83ec105355'),                 # the allocation of a function begins
    (0x10782a4d, 2, [2, 3], '8be88b4014'),                    # a value is taken from the list; eax: the value
    (0x10782a1d, 3, [4, 1], '8b54242457'),                    # its register is chosen; ebp: the value
    (0x107828e4, 4, [4, 3], '8b6c24240fafc5'),                # a block was counted
    (0x10783b66, 5, [5], 'e8c40c0000'),                       # all values are known, the list is made next
    (0x107891f3, 6, [3, 4], '83ec2c8b442434'),                # a value with fewer than two mentions is set aside
    (0x107820b7, 7, [1, 1, 4], '53558b6c240c'),               # a value with exactly two mentions is looked at
]
JOINS = [
    (0x107b211d, 1, [1, 1, 1, 2], '5356578bf8'),              # the branches of a function are gone through; ecx: the function, eax: how thoroughly
    (0x107b2143, 2, [5], 'a1c8908a10'),                       # done; esi: the function
    (0x107b7291, 3, [2, 6], '85c00f854879ffff'),              # two jumps to one label were compared; eax: 0 if not joined, esi and ebx: the jumps
    (0x107b2dbe, 4, [2, 6], '85c00f8402f2ffff'),              # the jumps were compared with the code above the label
    (0x107b6c99, 5, [2, 6], None), (0x107b6ca7, 6, [2, 6], None), (0x107b3238, 7, [2, 6], None), (0x107b2050, 8, [2, 6], None), (0x107b205f, 9, [2, 6], None),
    (0x107b2086, 10, [2, 6], None), (0x107b2095, 11, [2, 6], None), (0x107b20a2, 12, [2, 6], None), (0x107b20bb, 13, [2, 6], None), (0x107b20ce, 14, [2, 6], None),
]
EXPRS = [(0x1076154c, 1, [2, 3], '8bf88b5f1c')]                  # an expression that was not there yet gets its number; eax: its record, ebp: the operation (exprs.py)
va2off = lambda va: va - IB          # in this DLL every section lies in the file where it lies in memory
REG = [                                                       # the register allocator, read with registers.py (its text says what each is)
    (0x107821a7, 0, [3, 1, 1], '83ec105355'),                 # start of the allocation of a function
    (0x10782a4d, 1, [2, 3], '8be88b4014'),                    # a value is taken from the list
    (0x10782a1d, 2, [4, 1], '8b54242457'),                    # its register was chosen
    (0x107828e4, 3, [4, 3], '8b6c24240fafc5'),                # a block was counted
    (0x1078473f, 0x111, [5], 'e8f04e0200'),                   # calls that set a value aside: no register is free for it at the start
    (0x10782ab8, 0x122, [5], 'e836670000'),                   # fewer than two references
    (0x10782b1d, 0x113, [5], 'e895f5ffff'),                   # exactly two
    (0x107a8fac, 0x114, [5], 'e883060000'),
    (0x10722d49, 0x115, [5], 'e8e6680800'),
    (0x10783432, 4, [7], '8b04857c918610'),                   # the points of the free registers are known, one is about to be chosen
    (0x107ac667, 5, [7], '010c8580068810'),                   # points against a register: a neighbor would like it
    (0x10784b52, 6, [3, 2], '6bc06403c8'),                    # points against a register: a neighbor has only this one left
    (0x1078c06b, 7, [7], '29148d80068810'),                   # points for a register: the value itself would like it
    (0x10783b66, 0x200, [5], 'e8c40c0000'),                   # the list is about to be made: every value there is
]
IL = [                                                        # the steps of the back end, read with stages.py: each place is the call of a step
    (0x107afff2, 0x01, [5], 'e84205fbff'), (0x107b0001, 0x02, [5], 'e81df9faff'), (0x107b0010, 0x03, [5], 'e81d05fcff'),
    (0x107b002b, 0x04, [5], 'e807c9fcff'), (0x107b0032, 0x05, [5], 'e857c0fcff'), (0x107b0039, 0x06, [5], 'e8544ffcff'), (0x107b0060, 0x07, [5], 'e836c9faff'),
    (0x1075f94b, 0x20, [5], 'e8ab710000'), (0x1075f959, 0x21, [5], 'e802020000'), (0x1075f96d, 0x22, [5], 'e8aa020000'), (0x1075f9a1, 0x23, [5], 'e8dccc0100'),
    (0x1075f9cb, 0x24, [5], 'e8891b0200'), (0x1075f9ed, 0x25, [5], 'e8bacb0100'), (0x1075fa07, 0x26, [5], 'e8e41b0200'), (0x1075fa28, 0x27, [5], 'e8431b0200'),
    (0x1075fa49, 0x28, [5], 'e876da0100'), (0x1075fa55, 0x29, [5], 'e86e0f0100'), (0x1075fa6f, 0x2a, [5], 'e894360100'), (0x1075fa88, 0x2b, [5], 'e826d10100'),
    (0x1075faad, 0x2c, [5], 'e8b5d00100'),
    (0x1077c0ab, 0x50, [5], 'e8201f0000'), (0x1077c0c3, 0x51, [5], 'e89f020000'), (0x1077c0dc, 0x52, [5], 'e872420000'), (0x1077c0f5, 0x53, [5], 'e8ad600000'),
    (0x107605cb, 0x10, [5], 'e828ec0000'), (0x107605fd, 0x11, [5], 'e85bb10100'), (0x10760611, 0x12, [5], 'e872e0ffff'), (0x1076062a, 0x13, [5], 'e833360000'),
    (0x10760682, 0x14, [5], 'e8ae350000'), (0x1076069c, 0x15, [5], 'e8b4dbffff'), (0x107606a2, 0x16, [5], 'e86a2a0000'), (0x107606b6, 0x17, [5], 'e8dbdaffff'),
    (0x107606bc, 0x18, [5], 'e8b0bfffff'), (0x107606c8, 0x19, [5], 'e826deffff'), (0x107606d6, 0x1a, [5], 'e8d3440000'), (0x107606ed, 0x1b, [5], 'e82af5ffff'),
    (0x107606fb, 0x1c, [5], 'e860f4ffff'),
    (0x10763d9e, 0x40, [5], 'e89a7d0100'), (0x10763dcc, 0x41, [5], 'e8c07e0100'), (0x10763dd5, 0x42, [5], 'e8d57e0100'), (0x10763ead, 0x43, [5], 'e84a140000'),
    (0x10763ede, 0x44, [5], 'e887260000'), (0x10763eef, 0x45, [5], 'e8aa220000'), (0x10763f66, 0x46, [5], 'e85b220000'), (0x10763f98, 0x47, [5], 'e85a1f0000'),
    (0x10763fa0, 0x48, [5], 'e847200000'), (0x10764049, 0x49, [5], 'e82f160000'), (0x10764050, 0x4a, [5], 'e853040000'), (0x10764063, 0x4b, [5], 'e805040000'),
    (0x107640f9, 0x4c, [5], 'e862080000'), (0x107640ff, 0x4d, [5], 'e8e6080000'),
]
def make(HOOKS=HOOKS, src='log71.c', OUT=OUT):
    from make import link            # tools/compiler/make.py: compiles for i386 and lays the sections out flat
    b = bytearray((BIN / 'c2.dll').read_bytes()); code, sym = link(HERE / src, LOGGER); assert len(code) < 0x8000
    sec = bytearray(SECSZ); sec[LOGGER - SEC:LOGGER - SEC + len(code)] = code; pos = 0
    for f, tag, lens, old in HOOKS:
        o = va2off(f); ln = sum(lens); assert b[o:o + ln].hex() == old or old is None and b[o:o + 3].hex() == '85c00f', (hex(f), b[o:o + ln].hex())
        t = bytearray(b'\x9c\x60\x8b\xc4\x83\xec\x6c\xdd\x34\x24\x50\x68' + struct.pack('<I', tag)); at = SEC + pos + len(t)
        t += b'\xe8' + struct.pack('<i', sym['logger'] - (at + 5)) + b'\x83\xc4\x08\xdd\x24\x24\x83\xc4\x6c\x61\x9d'; a = f
        for n in lens:
            r = bytes(b[va2off(a):va2off(a) + n])
            if r[0] in (0xe8, 0xe9) and n == 5: tg = a + 5 + struct.unpack('<i', r[1:])[0]; at = SEC + pos + len(t); t += r[:1] + struct.pack('<i', tg - (at + 5))
            elif r[0] == 0x0f and 0x80 <= r[1] <= 0x8f and n == 6: tg = a + 6 + struct.unpack('<i', r[2:])[0]; at = SEC + pos + len(t); t += r[:2] + struct.pack('<i', tg - (at + 6))
            else: t += r
            a += n
        at = SEC + pos + len(t); t += b'\xe9' + struct.pack('<i', f + ln - (at + 5))
        sec[pos:pos + len(t)] = t; b[o:o + 5] = b'\xe9' + struct.pack('<i', SEC + pos - (f + 5)); b[o + 5:o + ln] = b'\xcc' * (ln - 5); pos += len(t)
    pe = struct.unpack_from('<I', b, 60)[0]; so = pe + 24 + 0xe0; assert struct.unpack_from('<H', b, pe + 6)[0] == 5 and len(b) == SEC - IB
    b[so + 5 * 40:so + 6 * 40] = b'.trc\0\0\0\0' + struct.pack('<IIIIIIHHI', SECSZ, SEC - IB, SECSZ, len(b), 0, 0, 0, 0, 0xE0000060)
    struct.pack_into('<H', b, pe + 6, 6); struct.pack_into('<I', b, pe + 24 + 56, SEC - IB + SECSZ); b += sec
    OUT.mkdir(parents=True, exist_ok=True)
    for q in BIN.iterdir():
        if q.name.lower() in ('c1.dll', 'c1xx.dll', 'cl.exe', 'msobj71.dll', 'mspdb71.dll', 'msvcr71.dll', 'msvcp71.dll'): shutil.copy(q, OUT / q.name)
    for q in BIN.iterdir():
        if q.is_dir() and q.name.isdigit() and not (OUT / q.name).exists(): shutil.copytree(q, OUT / q.name)
    (OUT / 'c2.dll').write_bytes(b)
def need(name):
    """the copy `order`, `weights` or `joins`: its cl.exe, made when it is not there or its source is newer"""
    d = R / 'work/xbox/compiler' / name; src = {'order': 'ordlog71.c', 'weights': 'reglog71.c', 'joins': 'xjlog71.c', 'exprs': 'exprlog71.c'}[name]; e = d / 'c2.dll'
    if not e.exists() or e.stat().st_mtime < max((HERE / src).stat().st_mtime, pathlib.Path(__file__).stat().st_mtime): make({'order': ORDER, 'weights': REGISTERS, 'joins': JOINS, 'exprs': EXPRS}[name], src, d)
    return str((d / 'cl.exe').relative_to(R))
if __name__ == '__main__': make(); print(f'made {OUT.relative_to(R)}')
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
