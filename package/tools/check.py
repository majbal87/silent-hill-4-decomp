"""Builds one of Konami's five small programs from package/konami and compares it with the one in the game's folder.
  python3 -I package/tools/check.py                    all of them
  python3 -I package/tools/check.py CheckSpec          one: compiles, compares every function, links, compares the whole file
  python3 -I package/tools/check.py CheckSpec -d CheckCPU [-a]    that function's instructions beside the original's: what differs (-a: all)
  ... -v     also every place where the linked files differ, with both sides' bytes
Exit code 0: every byte of the file is the original's, apart from what is listed as given.

How it is checked:
  1. The sources are compiled with the original compiler into work/konami/<program> (programs.py names the options).
  2. Every function with a line `// PC 0x...` above it is compared with the original's bytes at that address, link addresses left out.
  3. The objects, Microsoft's libraries and the resources go to Microsoft's linker of that time, as Konami's did. The file that comes out
     is compared with the original byte for byte: code, constants, variables, imports, exports, addresses, headers.
Given, because no link of today can make it, and always counted: the time of Konami's link (the same 4 bytes in the header, the debug
record's entry and the table of exports), the .pdb's identifier (16 bytes; the linker asks Windows for a new one, here a stand-in
RPCRT4.dll hands it the original's), places changed after Konami (`edits` in programs.py) and, in programs with a checksum, that sum, worked
out again when all this is in place."""
import sys, os
if os.name == 'nt' and __name__ == '__main__' and not hasattr(sys, 'sh4_windows'): import subprocess, pathlib; sys.exit(subprocess.run([sys.executable, '-I', pathlib.Path(__file__).resolve().parents[2] / 'tools/windows.py', *sys.argv]).returncode)   # on Windows: through tools/windows.py
import sys, os, re, struct, subprocess, pathlib, shutil, difflib
R = pathlib.Path(__file__).resolve().parent.parent.parent
sys.path[:0] = [str(R / 'tools/link'), str(pathlib.Path(__file__).resolve().parent)]
import coff, libs, whole
import resources
from coff import Obj, plain
from programs import PROGRAMS
try: os.nice(15)
except OSError: pass          # it has the lowest priority already
WIBO = R / 'toolchain/wibo/wibo'
LINK = ['/NOLOGO', '/INCREMENTAL:NO', '/DEBUG', '/OPT:REF', '/OPT:ICF', '/SUBSYSTEM:WINDOWS', '/MACHINE:X86', '/MAP:out.map']
u = lambda b, f, o: struct.unpack_from('<' + f, b, o)

class Failed(Exception): pass

class File(coff.Exe):
    """one of the programs, read: .b its bytes, .base, .at(offset in the file) -> address"""
    def __init__(s, path):
        b = pathlib.Path(path).read_bytes(); s.pe = u(b, 'I', 60)[0]; s.base = coff.BASE = u(b, 'I', s.pe + 52)[0]      # coff.py was written for the game, which lies at 0x400000
        super().__init__(path)
    def dir(s, i): return u(s.b, 'II', s.pe + 24 + 96 + 8 * i)
    def at(s, o):
        for nm, va, rs, ro, fl, vs in s.sec:
            if ro <= o < ro + rs: return va + o - ro
    def places_of_time(s):
        """where the time of the link stands in the file"""
        out = [('header', s.pe + 8)]
        for i, off, what in ((0, 4, 'table of exports'), (6, 4, 'debug entry')):
            if s.dir(i)[0]: out.append((what, s.off(s.base + s.dir(i)[0]) + off))
        return out

def original(p):
    """the program in the game's folder. .now is the file as it is, .b as Konami built it: the later changes (`edits`) are taken back"""
    n = PROGRAMS[p]['file']; w = next((q for q in (R / 'original/gog-v7' / n, R / 'work/package' / n) if q.is_file()), None)
    if w is None: raise Failed(f'{n} of the game is not here: python3 -I tools/setup.py --game "<the folder with SILENT HILL 4.exe>" copies it from your game')
    f = File(w); b = bytearray(f.b)
    for a, k, w, what in edits(p):
        if f.rd(a, len(w)) != w: raise Failed(f'{f.name}: {a:#x} does not hold {w.hex()}')
        b[f.off(a):f.off(a) + len(k)] = k
    f.b = bytes(b); return f
edits = lambda p: [(a, bytes.fromhex(k), bytes.fromhex(w), what) for a, k, w, what in PROGRAMS[p].get('edits', [])]
folder = lambda p: R / 'work/konami' / p
sources = lambda p: R / 'package/konami' / p

def linked_as(p):
    """the path under which the link is made here: Konami's own, but wibo takes c: for this Mac's own files, so there it is x:"""
    out = PROGRAMS[p]['out']; return 'x' + out[1:] if out[0] in 'cC' else out

def tools(version):
    """{the parts of Visual Studio that a program was made with: path}, include folders and library folders"""
    Rt = libs.roots(); vs, dx = Rt.get(libs.VS), Rt.get(libs.DX)
    if vs is None or dx is None: raise Failed('the libraries of Visual Studio .NET 2002 and the DirectX 8.1 SDK are needed (docs/libraries.md)')
    for d in [f'toolchain/msvc{version}/Bin'] + ['toolchain/downloads/msvc710/Vc7/lib'] * (version == '7.1'):
        if not (R / d).is_dir(): raise Failed(f'{d} is not there: python3 -I tools/setup.py --fetch brings it (START-HERE.md, "What you need from the second repository")')
    T = {p.name.lower(): p for p in (R / f'toolchain/msvc{version}/Bin').iterdir()}
    if version == '7.0': inc = [vs / 'Vc7/atlmfc/include', dx / 'include', vs / 'Vc7/include', vs / 'Vc7/PlatformSDK/Include']; lib = [vs / 'Vc7/lib', vs / 'Vc7/atlmfc/lib', vs / 'Vc7/PlatformSDK/lib', dx / 'lib']
    else:                               # Visual Studio .NET 2003 lies in two places: compiler, headers, ATL and MFC in one, the C runtime and the imports of Windows in the other
        v = R / 'toolchain/msvc7.1'; w = R / 'toolchain/downloads/msvc710/Vc7'; inc = [v / 'MFC/include', v / 'Include', vs / 'Vc7/PlatformSDK/Include']; lib = [w / 'lib', v / 'MFC/lib', w / 'PlatformSDK/Lib']
    return T, inc, lib

def run(cmd, D, what, quiet=''):
    p = subprocess.run([str(c) for c in cmd], cwd=D, capture_output=True, text=True, errors='replace')
    if p.returncode: raise Failed(f'{what}: ' + '\n'.join(l for l in (p.stdout + p.stderr).splitlines() if re.search(r'error|fatal', l))[:3000] + ('' if 'error' in p.stdout + p.stderr else p.stdout + p.stderr))
    return p.stdout + p.stderr

def stand_in(D, dll, source, exports):
    """a DLL of ours in D, for a function of Windows that Microsoft's compiler asks for and wibo does not have"""
    if (D / dll).exists(): return
    B = R / 'toolchain/msvc7.0/Bin'; o = pathlib.Path(source).stem + '.obj'
    run([WIBO, B / 'CL.EXE', '/nologo', '/c', '/O1', f'/Fo{o}', '/TcZ:' + str(source).replace('/', '\\')], D, dll)
    run([WIBO, B / 'LINK.EXE', '/NOLOGO', '/DLL', '/NOENTRY', '/NODEFAULTLIB', *[f'/EXPORT:{e}' for e in exports], f'/OUT:{dll}', o], D, dll)
    for f in (dll[:-3] + 'lib', dll[:-3] + 'exp', o): (D / f).unlink()          # or the linker would take our ole32.lib for Windows'

def compile_all(p):
    """-> [(source, object)] in the linker's order; the one that makes the precompiled header is compiled first"""
    C = PROGRAMS[p]; T, inc, lib = tools(C['cl']); D = folder(p); D.mkdir(parents=True, exist_ok=True)
    stand_in(D, 'ole32.dll', R / 'package/tools/ole32.c', ['StringFromGUID2=_StringFromGUID2@12', 'CLSIDFromString=_CLSIDFromString@8'])
    stand_in(D, 'ADVAPI32.dll', R / 'tools/link/advapi32.c', ['CryptAcquireContextA=_CryptAcquireContextA@20', 'CryptGenRandom=_CryptGenRandom@12', 'CryptReleaseContext=_CryptReleaseContext@8'])
    for s in sorted(C['sources'], key=lambda s: s != 'stdafx.cpp'):
        o = D / (pathlib.Path(s).stem + '.obj'); o.unlink(missing_ok=True)
        pch = [f"/Y{'c' if s == 'stdafx.cpp' else 'u'}stdafx.h", f'/Fp{p}.pch'] if C.get('pch') else []
        log = run([WIBO, T['cl.exe'], '/nologo', '/c', *C['flags'], *pch, f'/I{sources(p)}', *[f'/I{i}' for i in inc], f'/Fo{o.name}', 'Z:' + str(sources(p) / s).replace('/', '\\')], D, s)
        for l in log.splitlines():
            if 'warning' in l: print('   ' + l[-200:])
    return [(s, D / (pathlib.Path(s).stem + '.obj')) for s in C['sources']]

def link(p, objects):
    """Microsoft's linker, with everything as Konami had it -> the file"""
    C = PROGRAMS[p]; T, inc, lib = tools(C['cl']); D = folder(p); g = original(p); out = linked_as(p); here = D / out.replace('\\', '/')
    here.parent.mkdir(parents=True, exist_ok=True); [f.unlink() for f in here.parent.iterdir()]
    for q in C.get('needs', []):          # the table of imports of another program of ours, made by its link
        l = folder(q) / linked_as(q).replace('\\', '/').replace('.dll', '.lib')
        if not l.exists(): build(q)
        shutil.copyfile(l, D / l.name)
    res = [compile_resources(p, g)] if 'resources' in C else []
    rec = g.b.find(b'RSDS'); whole.identifier(D, g.b[rec + 4:rec + 20])
    log = run([WIBO, T['link.exe'], *LINK, *C['link'], f'/OUT:{out}', '/PDB:' + out.rsplit('.', 1)[0] + '.pdb', *[f'/LIBPATH:{l}' for l in lib], *[o.name for s, o in objects], *res, *[l + '.lib' for l in C['libs']]], D, 'the linker')
    for l in log.splitlines():
        if re.search(r'warning|error', l) and not re.search('LNK4044|LNK4099', l): print('   ' + l[:200])      # LNK4099: libcmt.pdb is not here, it would only say more in our .pdb; LNK4044: said by LIB.EXE, which the linker calls for the table of exports and which takes paths with / for options
    f = File(here); b = bytearray(f.b); given = []
    for (what, o), (w, k) in zip(f.places_of_time(), g.places_of_time()): b[o:o + 4] = g.b[k:k + 4]; given.append((o, 4, f'the time of the link: {what}'))
    if 'resources' in C and any(k[0] == 24 for k in resources.entries(g)): b = new_resources(f, b, g, given)          # a manifest: somebody put it in later (drc.dll has none)
    k = b.find(b'RSDS'); given.append((k + 4, 16, 'the identifier of the .pdb'))
    if out != C['out']: b[k + 24:k + 25] = C['out'][:1].encode(); given.append((k + 24, 1, 'the drive letter in the .pdb\'s path'))
    if u(g.b, 'I', g.pe + 88)[0]: struct.pack_into('<I', b, f.pe + 88, checksum(b, f.pe + 88))
    for a, k, w, what in edits(p): given.append((f.off(a), len(w), f'{a:#x} {what}')); b[f.off(a):f.off(a) + len(w)] = w
    here.write_bytes(b); return File(here), given

def compile_resources(p, g):
    """the resource script with the pictures from the player's copy -> <program>.res. RC.EXE of 2002 for all: that of 2003 asks for a function of Windows that wibo does not have"""
    C = PROGRAMS[p]; T, inc, lib = tools('7.0'); D = folder(p); P = resources.pictures(resources.entries(g), D); P and print('   from the player\'s copy: ' + ', '.join(f'{f.name} ({n:,})' for f, n in P))
    run([WIBO, T['rc.exe'], '/l', '0x409', '/d', 'NDEBUG', *[f'/i{i}' for i in (sources(p), *inc)], f'/fo{p}.res', 'Z:' + str(sources(p) / C['resources']).replace('/', '\\')], D, C['resources'])
    if not (D / f'{p}.res').exists(): raise Failed(f"{C['resources']}: RC.EXE made nothing of it")
    return f'{p}.res'

def new_resources(f, b, g, given):
    """what somebody did with UpdateResource after Konami (resources.py): today's manifest put in, the section written anew, the file filled up"""
    E = resources.entries(f); G = resources.entries(g); M = [k for k in G if k[0] == 24]; E = {k: v for k, v in E.items() if k[0] != 24}
    for k in M: E[k] = G[k]; given.append((0, len(G[k]), 'the manifest, put in after Konami'))
    name, va, rs, ro, fl, vs = f.sec[-1]; at = f.dir(2)[0]; new = resources.lay_out(E, at); up = lambda n: n + -n % 0x1000; b = b[:ro] + new + (b'PADDINGXXPADDING' * 256)[:-len(new) % 0x1000]; h = f.pe + 24
    if name != '.rsrc': raise Failed('the resources are not the last section')
    s = f.pe + 24 + u(b, 'H', f.pe + 20)[0] + 40 * (len(f.sec) - 1); struct.pack_into('<IIII', b, s + 8, len(new), at, up(len(new)), ro)
    struct.pack_into('<I', b, h + 8, sum(up(x[2]) for x in f.sec[1:-1]) + up(len(new))); struct.pack_into('<I', b, h + 56, up(at + len(new))); struct.pack_into('<I', b, h + 96 + 8 * 2 + 4, len(new))
    return b

def build(p): return link(p, compile_all(p))

def checksum(b, at):
    """the sum in a program's header: all 16-bit words with the carry put back, without the sum itself, and the file's length"""
    s = sum(struct.unpack(f'<{len(b) // 2}H', b[:len(b) // 2 * 2])) - sum(u(b, 'HH', at))
    while s >> 16: s = (s & 0xffff) + (s >> 16)
    return s + len(b)

# ---------------------------------------------------------------- function by function
def functions(o):
    """{name in the source: [(code, links)]} of an object"""
    out = {}
    for x in o.sections:
        if x.kind() != '.text' or not x.data: continue
        fs = [y for y in o.syms_in(x.num) if y.is_func()]
        for i, y in enumerate(fs):
            end = fs[i + 1].value if i + 1 < len(fs) else len(x.data); rel = [(a - y.value, o.symbols[k].name, t) for a, k, t in x.relocs if y.value <= a < end]; code = x.data[y.value:end]
            last = max([r[0] + 4 for r in rel] + [0])
            while len(code) > last and code[-1] in (0x90, 0xcc): code = code[:-1]
            out.setdefault(plain(y.name), []).append((code, rel))
    return out

MARK = re.compile(r'//\s*PC(?:-EDITED)? (0x[0-9a-fA-F]+)[^\n]*\n([^\n(]*?)([\w:~]+|\w+::operator[^\s(]+)\s*\(')
def marked(path): return [(int(a, 16), n) for a, q, n in MARK.findall(path.read_text(errors='replace'))]

def compare_functions(p, objects):
    """-> [(address, name, size, same?)], printed"""
    g = original(p); out = []
    for s, o in objects:
        F = functions(Obj(o))
        for a, n in marked(sources(p) / s):
            best = None
            for name in F:
                if name == n or name.endswith('::' + n) or n.endswith('::' + name):
                    for code, rel in F[name]:
                        m = {i for r in rel for i in range(r[0], r[0] + 4)}; w = g.rd(a, len(code)); d = sum(1 for i in range(len(code)) if i not in m and (i >= len(w) or code[i] != w[i]))
                        if best is None or d < best[0]: best = (d, len(code))
            if best is None: print(f'MISSING    {a:#x} {n} ({s})'); out.append((a, n, 0, False)); continue
            out.append((a, n, best[1], not best[0])); print(f"{'MATCH    ' if not best[0] else 'DIFFERENT'}  {a:#x} {n}  {best[1]} bytes" + (f', {best[0]} of them other' if best[0] else ''))
    return out

# ---------------------------------------------------------------- the whole file
def runs(x, y):
    i = 0; n = min(len(x), len(y))
    while i < n:
        if x[i] == y[i]: i += 1; continue
        j = last = i
        while j < n and j - last < 4:
            if x[j] != y[j]: last = j
            j += 1
        yield i, last + 1; i = last + 1
def compare_files(p, f, given, verbose):
    g = original(p); g.b = g.now; diff = sum(1 for x, y in zip(f.b, g.b) if x != y) + abs(len(g.b) - len(f.b))
    if len(g.b) != len(f.b): print(f'   the file has {len(f.b):,} bytes, the original {len(g.b):,}')
    for (nm, va, rs, ro, fl, vs), h in zip(g.sec, f.sec):
        d = sum(1 for x, y in zip(f.b[h[3]:h[3] + h[2]], g.b[ro:ro + rs]) if x != y)
        if d or vs != h[5]: print(f'   {nm}: {vs:#x} bytes, ours {h[5]:#x}; {d} of them other')
        if verbose:
            for i, j in list(runs(g.b[ro:ro + rs], f.b[h[3]:h[3] + h[2]]))[:verbose]: print(f'      {va + i:#x}..{va + j:#x}  original {g.b[ro + i:ro + min(j, i + 24)].hex()}  ours {f.b[h[3] + i:h[3] + min(j, i + 24)].hex()}')
    if verbose:
        for i, j in runs(g.b[:g.sec[0][3]], f.b[:f.sec[0][3]]): print(f'      header {i:#x}..{j:#x}  original {g.b[i:min(j, i + 24)].hex()}  ours {f.b[i:min(j, i + 24)].hex()}')
    print(f"{'EQUAL' if not diff else 'DIFFERENT'}: {PROGRAMS[p]['file']}, {len(g.b):,} bytes, {diff:,} differ. Given: " + ', '.join(f'{w} ({k})' for o, k, w in given))
    return diff

# ---------------------------------------------------------------- side by side
def listing(b, base, D):
    """instructions of a stretch of code, addresses inside it relative to its start"""
    t = D / 'piece.bin'; t.write_bytes(b); src = D / 'piece.s'
    src.write_text('.text\n' + '\n'.join('.byte ' + ','.join(map(str, b[i:i + 32])) for i in range(0, len(b), 32)) + '\n')
    subprocess.run(['xcrun', 'clang', '-target', 'i386-pc-win32', '-c', '-o', 'piece.obj', 'piece.s'], cwd=D, check=True)
    out = []
    for l in subprocess.run(['xcrun', 'llvm-objdump', '-d', '--no-show-raw-insn', '--x86-asm-syntax=intel', 'piece.obj'], cwd=D, capture_output=True, text=True).stdout.splitlines():
        m = re.match(r'\s*([0-9a-f]+):\s+(.*)', l)
        if m: out.append((int(m[1], 16), re.sub(r'\s*<.*', '', re.sub(r'\s+', ' ', m[2]))))
    return out
def side_by_side(p, objects, want, everything):
    g = original(p); D = folder(p)
    for s, o in objects:
        F = functions(Obj(o))
        for a, n in marked(sources(p) / s):
            if n != want: continue
            code, rel = next(c for name in F if name == n or name.endswith('::' + n) or n.endswith('::' + name) for c in F[name]); at = {r[0]: r for r in rel}; L = []
            w = g.rd(a, len(code) + 64); ours = listing(code, 0, D); theirs = listing(w, 0, D); names = {}
            stop = next((i for i, (x, t) in enumerate(theirs) if x >= len(code) - 24 and t in ('nop', 'int3') and re.match(r'ret|jmp', theirs[i - 1][1])), len(theirs)); theirs = theirs[:stop]
            for i, (x, t) in enumerate(ours):
                for r in rel:
                    if x <= r[0] < (ours[i + 1][0] if i + 1 < len(ours) else len(code)): names[x] = plain(r[1])
            jump = lambda t: re.sub(r'^(j\w+|call|loop\w*) (0x[0-9a-f]+|-?\d+)$', r'\1 ...', t)
            A = [(x, re.sub(r'0x[0-9a-f]+(?!.*0x)', 'LINK', t) if x in names and not re.match(r'(call|jmp) 0x|(call|jmp) \d', t) else jump(t)) for x, t in ours]
            B = [(x, re.sub(r'0x[0-9a-f]+', lambda m: 'LINK' if g.secname(int(m[0], 16)) else m[0], jump(t))) for x, t in theirs]
            sm = difflib.SequenceMatcher(None, [t for x, t in A], [t for x, t in B], autojunk=False)
            for op, i1, i2, j1, j2 in sm.get_opcodes():
                if op == 'equal':
                    if everything:
                        for k in range(i2 - i1): print(f'  {ours[i1 + k][0]:4x} {ours[i1 + k][1] + ("  ; " + names[ours[i1 + k][0]] if ours[i1 + k][0] in names else ""):62.62} {a + theirs[j1 + k][0]:x} {theirs[j1 + k][1]}')
                    continue
                for k in range(max(i2 - i1, j2 - j1)):
                    l = f'{ours[i1 + k][0]:4x} {ours[i1 + k][1]}' + ('  ; ' + names[ours[i1 + k][0]] if ours[i1 + k][0] in names else '') if i1 + k < i2 else ''
                    r = f'{a + theirs[j1 + k][0]:x} {theirs[j1 + k][1]}' if j1 + k < j2 else ''
                    print(f'* {l:62.62}   {r}')
            return
    raise Failed(f'no function {want} with a line // PC above it')

def main():
    A = sys.argv[1:]; V = 30 if '-v' in A else 0; every = '-a' in A; want = A[A.index('-d') + 1] if '-d' in A else None
    P = [a for a in A if a in PROGRAMS] or list(PROGRAMS); bad = 0
    for p in P:
        print(f'---- {PROGRAMS[p]["file"]}')
        try:
            objects = compile_all(p)
            if want: side_by_side(p, objects, want, every); continue
            fs = compare_functions(p, objects); print(f'{sum(1 for x in fs if x[3])} of {len(fs)} functions match, {sum(x[2] for x in fs if x[3]):,} bytes')
            f, given = link(p, objects); bad += bool(compare_files(p, f, given, V)) + any(not x[3] for x in fs)
        except (Failed, whole.Failed) as e: print(f'NO RESULT: {e}'); bad += 1
    return bad > 0

if __name__ == '__main__': sys.exit(main())
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
