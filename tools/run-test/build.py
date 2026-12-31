"""Builds rooms_watch.exe, the test with the running game (what it does and how to use it: the first lines of rooms_watch.c).
  python3 -I tools/run-test/build.py             -> build/run-test/rooms_watch.exe
  python3 -I tools/run-test/build.py --test      and runs it with a pretended game (pretended_game.c) in both tests; prints the text files
It needs the project's compiler and wibo (tools/setup.py) and Microsoft's Kernel32.Lib and User32.Lib from toolchain/downloads/msvc700
(docs/libraries.md). Then it starts the program under wibo with /list, which only prints the table of places, and compares that table with
tools/link/room_reach.py. The test itself needs Windows or Wine. Exit status 0: built, and the tables agree."""
import sys, re, subprocess, pathlib, shutil
R = pathlib.Path(__file__).resolve().parent.parent.parent; OUT = R / 'build/run-test'; OUT.mkdir(parents=True, exist_ok=True)
W = R / 'toolchain/wibo/wibo'; B = R / 'toolchain/msvc7.0/Bin'
sys.path.append(str(R / 'tools')); from setup import need; need('toolchain')
tool = lambda n: next(p for p in B.iterdir() if p.name.lower() == n)
libs = {p.name.lower(): p for p in (R / 'toolchain/downloads/msvc700').rglob('*') if p.name.lower() in ('kernel32.lib', 'user32.lib')}
if len(libs) != 2: sys.exit('Kernel32.Lib and User32.Lib are not in toolchain/downloads/msvc700 (docs/libraries.md)')
def run(*a):
    p = subprocess.run([str(x) for x in (W, *a)], cwd=R, capture_output=True, text=True, errors='replace'); return p.returncode, (p.stdout + p.stderr).strip()
exe = OUT / 'rooms_watch.exe'; obj = OUT / 'rooms_watch.obj'; exe.unlink(missing_ok=True)
rel = lambda p: str(p.relative_to(R))
c, t = run(tool('cl.exe'), '/nologo', '/c', '/O2', '/W3', '/Itoolchain/msvc7.0/Include', f'/Fo{rel(obj)}', 'tools/run-test/rooms_watch.c')
if c or 'warning' in t: print(t)
if c: sys.exit('the compiler refused it')
c, t = run(tool('link.exe'), '/NOLOGO', '/SUBSYSTEM:WINDOWS,4.0', '/ENTRY:start', '/NODEFAULTLIB', '/INCREMENTAL:NO', f'/OUT:{rel(exe)}', rel(obj), *(rel(p) for p in libs.values()))
if c or not exe.exists(): sys.exit('the linker refused it: ' + t)
obj.unlink()
c, t = run(exe, '/list')
have = [(int(a, 16), int(n)) for a, n in re.findall(r'^\s*([0-9a-f]+)\s+(\d+)  ', t, re.M)]
src = (R / 'tools/link/room_reach.py').read_text(); want = [(int(a, 16), int(n)) for a, n in re.findall(r'\((0x[0-9a-f]+), (\d+)\)', src[src.index('ROOMS = ['):src.index('LO, HI')])]
print(f'{rel(exe)}: {exe.stat().st_size:,} bytes; {t.splitlines()[-1] if t else "it printed nothing"}')
if have != want or c: sys.exit('its table of places is not the one of tools/link/room_reach.py')
print('its table of places is the one of tools/link/room_reach.py')

if '--test' in sys.argv:
    # What must stand in the text file of each test: (words, how often at least)
    WANT = {'/marks': ['1092250 holds 00000007', '13d2af8 (+256): c50006cd is now 12345678', '6e8dec (+0): c5000008 is now 00000001', 'TOUCHED: 13d2af8', 'who called: 4fbb99', 'it has READ 6e8dc0', '2 of 53 places were used'],
            '/break': ['13d2af8 (+256): 00000000 is now 12345678', 'TOUCHED: 6e8dec', 'touched 200 times by the same', 'small places and the ends', '13d29f8, 8476 bytes'],
            '/hold 13d2af8 6e8dec': ['TOUCHED: 13d2af8', 'the instruction that ends at 4fb4f0 touched 6e8dec', '2 of 53 places were used']}
    T = OUT / 'test'; shutil.rmtree(T, ignore_errors=True); T.mkdir(); bad = 0
    for src, o in (('rooms_watch.c', 'a.obj'), ('pretended_game.c', 'b.obj')):         # _KERNEL32_: the functions of Windows are called by their plain names, so ours can stand for them
        c, t = run(tool('cl.exe'), '/nologo', '/c', '/W3', '/D_KERNEL32_', '/Itoolchain/msvc7.0/Include', f'/Fo{rel(T / o)}', f'tools/run-test/{src}')
        if c: sys.exit(t)
    c, t = run(tool('link.exe'), '/NOLOGO', '/SUBSYSTEM:WINDOWS,4.0', '/ENTRY:start', '/NODEFAULTLIB', '/FORCE:MULTIPLE', f'/OUT:{rel(T / "test.exe")}', rel(T / 'a.obj'), rel(T / 'b.obj'), *(rel(p) for p in libs.values()))
    for how, want in WANT.items():
        for p in T.glob('rooms_watch-*.txt'): p.unlink()
        p = subprocess.run([str(W), 'test.exe', *how.split()], cwd=T, capture_output=True, text=True, errors='replace'); txt = ''.join(q.read_text() for q in T.glob('rooms_watch-*.txt'))
        gone = [w for w in want if w not in txt]; faults = sorted(set(re.findall(r'FAULT: .*', p.stdout))); bad += bool(gone or faults or p.returncode)
        print(f'{how}: ' + ('as wanted' if not gone and not faults and not p.returncode else f'WRONG. missing: {gone}; {faults}; exit status {p.returncode}'))
        if gone: print(txt)
    shutil.rmtree(T); sys.exit(1 if bad else 0)
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
