"""Builds the PC version from src/ and include/ with a compiler of today, for 32-bit Windows. A trial, not the proof: the program is another one than the game's file.
  python3 -I port/modern-compiler/build.py        makes work/port/modern-compiler/sh4-modern.exe
  ... --clang <program>      this clang compiles; without it the one that is found first (on a Mac: Apple's)
  ... --jobs <n>             how many files at once; 4 if nothing is said
clang compiles the game and Microsoft's DirectShow base classes. Microsoft's linker of 2002 puts them together with the C runtime and the libraries of 2002, as tools/link/own.py does: that linker and those libraries
are here already. It needs what README.md's command for the PC version brings (tools/setup.py --fetch --game ...), and your own copy of the game, from which the icon, the mouse pointer and the texts of errors are taken.
It reads the project's source as it stands and changes nothing in it. All that it makes lies in work/port/modern-compiler.
Exit status: 0 it is built; 1 something is missing or was refused, and the lines above say what; 2 the command was not understood."""
import sys, os, re, argparse, pathlib, shutil, struct, subprocess, concurrent.futures as cf
HERE = pathlib.Path(__file__).resolve().parent; R = HERE.parents[1]; OUT = R / 'work/port/modern-compiler'
sys.path += [str(R / 'tools'), str(R / 'tools/link')]; import setup, libs

HEADERS = R / 'toolchain/msvc7.0/Include'; OLD = R / 'toolchain/msvc7.0/Bin'
WIBO = [] if os.name == 'nt' else [R / 'toolchain/wibo/wibo']          # runs Microsoft's old programs where there is no Windows
LIBS = ['libcmt', 'd3dx8', 'd3d8', 'dinput8', 'dxguid', 'dsound', 'strmiids', 'kernel32', 'user32', 'gdi32', 'advapi32', 'dshow', 'oleaut32', 'winmm', 'imm32', 'uuid', 'oldnames']
NOT_NEEDED = ['outputq.cpp', 'winutil.cpp', 'wxdebug.cpp']          # of the base classes: clang refuses these three as they are, and the game takes nothing from them
FLAGS = ['-target', 'i686-pc-windows-msvc', '-fms-extensions', '-fms-compatibility', '-fms-compatibility-version=13.00', '-fasm-blocks', '-nostdinc', '-O2', '-ffp-contract=off', '-fno-strict-aliasing', '-fwrapv',
         '-ffunction-sections', '-fno-addrsig', '-w', '-Wno-incompatible-function-pointer-types', '-Wno-int-conversion', '-Wno-implicit-function-declaration', '-Wno-implicit-int', '-Wno-incompatible-pointer-types', '-Wno-return-mismatch']
C, CPP = ['-std=gnu89'], ['-std=gnu++98', '-Xclang', '-fno-wchar']          # the compiler of 2002 had no wchar_t of its own
# /stack: when a game is saved, clang's program has two pieces of 694,308 bytes on the stack at once; the usual 1 MB is too small, and the program would stop
LINK = ['/nologo', '/incremental:no', '/nodefaultlib', '/subsystem:windows', '/base:0x400000', '/fixed', '/opt:ref', '/opt:icf', '/stack:0x400000', '/map:sh4-modern.map', '/out:sh4-modern.exe']

def stop(*lines): print('\n'.join(lines), file=sys.stderr); raise SystemExit(1)
def run(*cmd, **k):
    p = subprocess.run([str(c) for c in cmd], capture_output=True, text=True, errors='replace', **k)
    if p.returncode: stop(f'FAILED: {" ".join(pathlib.Path(str(c)).name for c in cmd[:2])} ended with {p.returncode}', (p.stderr + p.stdout)[:6000])
    return p.stdout + p.stderr

def missing(clang, dx):
    """-> [what is missing, in plain words]"""
    M = []; again = 'README.md, "Build it": python3 -I tools/setup.py --fetch --game "<the folder with SILENT HILL 4.exe>" brings it'
    if not clang: M.append('clang. On a Mac: xcode-select --install; or name one with --clang')
    if not dx or not (dx / 'include').is_dir() or not (dx / libs.BASECLASSES).is_dir(): M.append(f'the DirectX 8.1 SDK, toolchain/downloads/dx81sdk. {again}')
    if not (R / 'work/sh4.exe').is_file(): M.append(f'work/sh4.exe, the program of your own copy of the game. {again}')
    M += [f'{what}' for state, what in (setup.compiler(), setup.wibo_file()) if state != 'ok']
    if not M and not libs.find(): M += [f'{w}. {again}' for w in libs.why()]
    return M

def one_word(src, dst, line, old, new):
    """copies a header of Microsoft's with one word more in one line: clang wants it, the compiler of 2002 did not"""
    L = src.read_text(encoding='latin-1').split('\n')
    if len(L) < line or old not in L[line - 1]: stop(f'WRONG: line {line} of {src} is not the one this script knows: "{old}" does not stand in it')
    L[line - 1] = L[line - 1].replace(old, new, 1); dst.write_text('\n'.join(L), encoding='latin-1')

def compile_all(what, jobs, clang, n):
    """jobs: (file, object, arguments, folder to start in) -> stops if one is refused"""
    def one(j):
        f, o, args, cwd = j; p = subprocess.run([clang, *FLAGS, *map(str, args), '-c', '-o', str(o), str(f)], cwd=cwd, capture_output=True, text=True, errors='replace')
        return f, p.returncode, p.stderr
    with cf.ThreadPoolExecutor(n) as x: D = list(x.map(one, jobs))
    bad = [(f, e) for f, c, e in D if c]
    print(f'{what}: {len(D) - len(bad)} of {len(D)} files compiled', flush=True)
    if bad: stop(*(f'FAILED: {f}\n{e[:1500]}' for f, e in bad[:10]), f'{len(bad)} files were refused' if len(bad) > 10 else '')

def constructors_writable(obj):
    """-> how many entries the object has for the list of functions that run before the game starts (section .CRT$XCU). clang calls the section read-only, the C runtime of 2002 calls its part of the list writable,
    and the old linker joins only what is called the same: without this change the entries lie somewhere else, and nobody runs them"""
    b = bytearray(obj.read_bytes()); n, = struct.unpack_from('<H', b, 2); entries = 0
    for i in range(n):
        at = 20 + 40 * i; size, = struct.unpack_from('<I', b, at + 16); flags, = struct.unpack_from('<I', b, at + 36)
        if b[at:at + 8] == b'.CRT$XCU': struct.pack_into('<I', b, at + 36, flags | 0x80000000); entries += size // 4
    if entries: obj.write_bytes(b)
    return entries

def link(clang):
    L = libs.find()
    for n in LIBS:
        if n != 'dshow': shutil.copyfile(L[n + '.lib'], OUT / (n + '.lib'))
    (OUT / 'dshow.lib').write_bytes(L['ole32.lib'].read_bytes().replace(b'ole32', b'dshow'))          # GOG's version takes COM's functions from its own dshow.dll
    (OUT / 'handler.c').write_text('/* clang asks for the newer name of the handler of C++ exceptions */\n__attribute__((naked)) void __CxxFrameHandler3(void) { __asm__("jmp ___CxxFrameHandler"); }\n')
    run(clang, *FLAGS, '-c', '-o', OUT / 'handler.obj', OUT / 'handler.c')
    entries = sum(constructors_writable(f) for d in ('obj', 'base-obj') for f in (OUT / d).glob('*.obj'))
    # the names in files: Windows takes no command as long as this one
    (OUT / 'base.txt').write_text('\n'.join(['/nologo', '/out:base.lib', *('base-obj\\' + f.name for f in sorted((OUT / 'base-obj').glob('*.obj')))])); run(*WIBO, OLD / 'LIB.EXE', '@base.txt', cwd=OUT)
    (OUT / 'link.txt').write_text('\n'.join([*LINK, *('obj\\' + f.name for f in sorted((OUT / 'obj').glob('*.obj'))), 'handler.obj', 'resources.obj', 'base.lib', *(n + '.lib' for n in LIBS)]))
    said = run(*WIBO, OLD / 'LINK.EXE', '@link.txt', cwd=OUT)
    for l in said.splitlines():
        if l.strip() and not ('LNK4089' in l and 'OLEAUT32' in l): print('the linker says:', l.strip())          # OLEAUT32: only code that is left out in the end asks for it
    e = OUT / 'sh4-modern.exe'; b = e.read_bytes()
    # clang marks its exception tables 0x19930522, a later form of the same thing; the C runtime of 2002 takes only 0x19930520 and else ends the program (libs/pc/LIBCMT/frame.cpp)
    new, old = struct.pack('<I', 0x19930522), struct.pack('<I', 0x19930520); e.write_bytes(b.replace(new, old)); print(f'exception tables given the mark of 2002: {b.count(new)}')
    # do the constructors stand in the list now? The runtime runs what lies between its names __xc_a and __xc_z
    at = {n: int(a, 16) for n, a in re.findall(r'\s(___xc_[az])\s+([0-9a-f]{8})', (OUT / 'sh4-modern.map').read_text(errors='replace'))}; pe, = struct.unpack_from('<I', b, 60); head = pe + 24 + struct.unpack_from('<H', b, pe + 20)[0]; there = 0
    for i in range(struct.unpack_from('<H', b, pe + 6)[0]):
        va, size, raw = struct.unpack_from('<3I', b, head + 40 * i + 12); first = at['___xc_a'] - 0x400000 - va
        if 0 <= first < size: there = sum(v != 0 for v in struct.unpack_from(f'<{(at["___xc_z"] - at["___xc_a"]) // 4}I', b, raw + first))
    if there != entries + 1: stop(f'FAILED: {entries} constructors of the game, and one of the C runtime, must run before the start, and the list in the program has {there}')          # one: the runtime's own
    print(f'constructors that run before the start: {entries} of the game')

def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter); p.add_argument('--clang', default='clang'); p.add_argument('--jobs', type=int, default=4); a = p.parse_args()
    if a.jobs < 1: p.error('--jobs: one at least')
    clang = shutil.which(a.clang); dx = libs.roots().get(libs.DX); M = missing(clang, dx)
    if M: stop('Nothing was built. Missing:', *('  ' + m for m in M))
    print(run(clang, '--version').split('\n')[0], flush=True); shutil.rmtree(OUT, ignore_errors=True)
    for d in ('obj', 'inc', 'base', 'base-obj'): (OUT / d).mkdir(parents=True)
    one_word(HEADERS / 'xstring', OUT / 'inc/xstring', 1286, '(basic_string<', '(typename basic_string<'); microsoft = ['-isystem', OUT / 'inc', '-isystem', HEADERS]
    S = sorted(f.relative_to(R).as_posix() for f in (R / 'src').rglob('*') if f.suffix in ('.c', '.cpp'))
    compile_all('the game', [(f, OUT / 'obj' / (f[4:].replace('/', '__') + '.obj'), [*(CPP if f.endswith('.cpp') else C), '-DGOG_EDITS', '-Iinclude', *microsoft], R) for f in S], clang, a.jobs)
    for f in (dx / libs.BASECLASSES).iterdir():
        if f.suffix.lower() in ('.h', '.cpp') and f.name.lower() not in (*NOT_NEEDED, 'ctlutil.h'): shutil.copyfile(f, OUT / 'base' / f.name)
    one_word(dx / libs.BASECLASSES / 'ctlutil.h', OUT / 'base/ctlutil.h', 278, ' operator=(LONG)', ' int operator=(LONG)')
    compile_all('the DirectShow base classes', [(f.name, OUT / 'base-obj' / (f.stem + '.obj'), [*CPP, '-DWIN32', '-DNDEBUG', '-D_WIN32_WINNT=0x0400', '-I.', '-isystem', dx / 'include', *microsoft], OUT / 'base')
                                                for f in sorted((OUT / 'base').glob('*.cpp'))], clang, a.jobs)
    print(run(sys.executable, '-I', HERE / 'resources.py', R / 'work/sh4.exe', OUT / 'resources.obj').strip(), flush=True)
    link(clang); e = OUT / 'sh4-modern.exe'; print(f'BUILT: {e.relative_to(R)}, {e.stat().st_size:,} bytes. How to start it: port/README.md')

if __name__ == '__main__': main()
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
