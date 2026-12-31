"""The original libraries (docs/libraries.md): where they are, whether they are the right files, and what is built here from Microsoft's source.
  python3 -I tools/link/libs.py          says for each whether it is there and right; builds what is missing in work/libs if it can
A person brings them (docs/setting-up.md). NOTHING of them is in git: this file holds their names, sizes and checksums only.
Without them the three checks work as before (own.py, a program with your own change, does need them): find() gives None, and the link tools take the libraries' bytes from the game's program.

  unpack()    opens the two archives if they lie there and their folders do not (tools/setup.py calls it)
  find()      -> {name: path} when ALL are there and right, else None;  why() says what is missing
  take(...)   -> which members of the libraries the linker takes for a list of objects, in the order it takes them (an emulation; exact)
Where they are looked for, under toolchain/downloads:
  msvc700/[<folder>/]Vc7/lib, Vc7/PlatformSDK/lib      Visual Studio .NET 2002 (7.0.9466)
  dx81sdk/[sdk/]DXF/DXSDK/lib, .../samples/Multimedia  the DirectX 8.1 SDK (DX81SDK_FULL.exe, opened with unzip)
Built here with the compiler Konami used, Microsoft's (13.00.9466), into work/libs:
  strmbase.lib                         from the SDK's DirectShow/BaseClasses, with the settings of its project file (baseclasses.dsp, "Win32 Release")
  d3dfont.obj, d3dutil.obj, dxutil.obj from the SDK's Common/src: see SAMPLES"""
import sys, os, re, hashlib, pathlib, subprocess, shutil, functools
R = pathlib.Path(__file__).resolve().parent.parent.parent
sys.path.append(str(R / 'tools')); import setup
DOWN = R / 'toolchain/downloads'; OUT = R / 'work/libs'
W = R / 'toolchain/wibo/wibo'; BIN = R / 'toolchain/msvc7.0/Bin'
VS = 'Visual Studio .NET 2002'; DX = 'DirectX 8.1 SDK'
# name: (where from, folder under that product, bytes, SHA-256, what it gives the game)
FILES = {
    'libcmt.lib':   (VS, 'Vc7/lib', 2835338, '8815af7b9b6e0e28b77708ede25ab7ecfc4b05e1d8811f092c516cff5ce19d94', 'the C runtime, static, multi-threaded'),
    'oldnames.lib': (VS, 'Vc7/lib', 65372, '61d891d7f53dee0b38d22d6dce04374ce85e101a5a1b6c981269274979f073c5', 'old names of C runtime functions (_access for access)'),
    'kernel32.lib': (VS, 'Vc7/PlatformSDK/lib', 182168, '96bacd10af0d93868e98a9d06ebe22b72f0b2be6b74dbb5abf2095caf3618c83', 'imports'),
    'user32.lib':   (VS, 'Vc7/PlatformSDK/lib', 139502, '63be347f100033196dee223bf4772779ec4cfc6f05e081368f7649578130a40c', 'imports'),
    'gdi32.lib':    (VS, 'Vc7/PlatformSDK/lib', 80910, 'b7bf99bcb8732411b37d2233cd6ea233820b811a2628cbe23ccd11abb8d29836', 'imports'),
    'advapi32.lib': (VS, 'Vc7/PlatformSDK/lib', 150902, 'e720f1eb75e81c0219918fee6b7b7fc5dd2360e6e1c5da8d7440e4c82c0348ba', 'imports'),
    'ole32.lib':    (VS, 'Vc7/PlatformSDK/lib', 78144, 'ab8b125800130de625f68dab1df2d236fa6c6ac94b64b0bd4564431285a262a2', 'imports'),
    'oleaut32.lib': (VS, 'Vc7/PlatformSDK/lib', 84486, 'edf7ae847586021b64175fd8b501119b78cc5a3ca148462bd4389df84ade2b75', 'imports that only code of strmbase asks for which the linker then removes: nothing of it is in the game, but the link stops without it'),
    'winmm.lib':    (VS, 'Vc7/PlatformSDK/lib', 46562, '64e7af332c3c9f8a8337630b2536761323b8f6b23a76e7bf068d58a3a06796e1', 'imports'),
    'imm32.lib':    (VS, 'Vc7/PlatformSDK/lib', 19946, '0aba49fc6d97141302aafbc4ff51d65dbf178f1da8a284732171fe4edc647c07', 'imports'),
    'uuid.lib':     (VS, 'Vc7/PlatformSDK/lib', 1265694, '89bc37c453ac94b903478c4901ea41dacb61b3b6c7972dfcfd0e8309abfd526b', 'identifiers of Windows\' interfaces'),
    'd3d8.lib':     (DX, 'lib', 2466, '5f410143bdc4fd43a2de62f03837aae135009952c08a1dfef19dcf2d898e75f7', 'imports'),
    'dinput8.lib':  (DX, 'lib', 19978, '1aefd62d9df8a26aa312817bd98b2fc3340477b238c918fc9edc04f7498a5b34', 'imports, and the tables of mouse, keyboard and joystick data'),
    'dsound.lib':   (DX, 'lib', 4042, '3149b985832bd620623630ac45a7dee69aa9fb61cba3a2991f438c360d2da449', 'imports'),
    'd3dx8.lib':    (DX, 'lib', 2150226, '39a8e21889a7c1f0b966f04a9e7d392de14ddebb3e091dfa1e5ce3e19564fc28', 'D3DX 8, with libpng, zlib and the JPEG library inside'),
    'dxguid.lib':   (DX, 'lib', 104752, '73a147b9ff6e4527e543e9a436cb244adcdae4ad89b89df51a0634f9a8c13682', 'identifiers of DirectX\'s interfaces'),
    'strmiids.lib': (DX, 'lib', 262536, '7026a267078cf2a4b98f6b0abaff33cb9a0f2a65a65f98dcbc829dcd2dc74e55', 'identifiers of DirectShow\'s interfaces'),
}
BASECLASSES = 'samples/Multimedia/DirectShow/BaseClasses'
# strmbase: the settings of baseclasses.dsp, "Win32 Release", and its files in the order of baseclasses.mak. The library is made as the
# project makes it: strmiids.lib goes into it, and the headers are precompiled (dllentry.cpp makes streams.pch, the others use it). That
# changes no function, but the order of the functions in each file: with it renbase.cpp, amfilter.cpp, ctlutil.cpp and wxlist.cpp have
# theirs in the game's order, without it not.
# /Ob1 is not in the project file and the game's bytes demand it: the project is one of Visual C++ 6, where /O2 put only functions
# marked inline into their callers; this compiler's /O2 puts in any (CBaseRenderer::SignalTimerFired is a function of its own in the
# game, at 0x5af1f0). Visual Studio .NET writes /Ob1 when it converts such a project. With it every function of the stretch is found,
# without it 24 are not (tools/link/lib_match.py work/libs/strmbase.lib 5aefc0 5b54f0).
STRMBASE_FLAGS = ['/nologo', '/MT', '/W3', '/Gi', '/GX', '/O2', '/Ob1', '/DNDEBUG', '/DWIN32', '/D_MBCS', '/D_LIB', '/D_WIN32_DCOM', '/DWINVER=0x400', '/c']
STRMBASE_SRC = 'amextra amfilter amvideo combase cprop ctlutil ddmm dllentry dllsetup mtype outputq pstream pullpin refclock renbase schedule seekpt source strmctl sysclock transfrm transip videoctl vtrans winctrl winutil wxdebug wxlist wxutil'.split()
sha = lambda p: hashlib.sha256(pathlib.Path(p).read_bytes()).hexdigest()

def roots():
    """{product: its folder} for what is unpacked under toolchain/downloads"""
    out = {}
    for d in [DOWN / 'msvc700', *sorted((DOWN / 'msvc700').glob('*/'))] if (DOWN / 'msvc700').is_dir() else []:
        if (d / 'Vc7/lib').is_dir(): out[VS] = d; break
    for d in (DOWN / 'dx81sdk/sdk/DXF/DXSDK', DOWN / 'dx81sdk/DXF/DXSDK', DOWN / 'dx81sdk/DXSDK', DOWN / 'dx81sdk'):
        if (d / 'lib').is_dir(): out[DX] = d; break
    return out

SDK_ZIP = 'dx81sdk/DX81SDK_FULL.exe', '73f6791e0ae7f8a1d74f71d8ebe517a79c0cbf03fd344424696fd7a3816d2d02'       # an archive that opens itself: any unzip reads it, nothing is run
SDK_PARTS = ('DXF/DXSDK/lib/', 'DXF/DXSDK/include/', 'DXF/DXSDK/samples/Multimedia/Common/', 'DXF/DXSDK/samples/Multimedia/DirectShow/BaseClasses/')
def unpack():
    """-> [what was done or is wrong]: toolchain/downloads/dx81sdk/DX81SDK_FULL.exe and toolchain/downloads/msvc700/*.tar.gz, only the parts that are used.
    Nothing is unpacked before it is known to be right: the SDK by its checksum, an archive of the disc (there is no one such file) by its libraries' checksums."""
    import tarfile, zipfile, zlib
    broken = (tarfile.TarError, zipfile.BadZipFile, EOFError, OSError, zlib.error)
    out = []; have = roots(); bad = lambda n: n.startswith('/') or '..' in n.split('/')
    f = DOWN / SDK_ZIP[0]
    if f.exists() and (DX not in have or not (have[DX] / SAMPLES_DIR).is_dir()):
        if sha(f) != SDK_ZIP[1]: out.append(f'{f.relative_to(R)}: another file than the {DX} used here, or not all of it; it was not unpacked. Download it again (docs/setting-up.md, "The original libraries"). SHA-256 {sha(f)}, wanted {SDK_ZIP[1]}')
        else:
            with zipfile.ZipFile(f) as z: z.extractall(f.parent / 'sdk', [n for n in z.namelist() if n.startswith(SDK_PARTS) and not bad(n)])
            out.append(f'unpacked {f.relative_to(R)}')
    for f in [] if VS in have else sorted((DOWN / 'msvc700').glob('*.tar.gz')) if (DOWN / 'msvc700').is_dir() else []:
        try:
            with tarfile.open(f) as z:
                M = [m for m in z if not bad(m.name) and m.isfile() and re.search(r'(^|/)Vc7/(lib|include|atlmfc/include|PlatformSDK)/', m.name, re.I)]; right = set()
                for m in M:
                    for n, (prod, sub, size, digest, what) in FILES.items():
                        if prod == VS and m.size == size and ('/' + m.name.lower()).endswith(f'/{sub}/{n}'.lower()) and hashlib.sha256(z.extractfile(m).read()).hexdigest() == digest: right.add(n)
                lacks = [n for n, x in FILES.items() if x[0] == VS and n not in right]
                if not lacks: z.extractall(f.parent, M)
        except broken as e: out.append(f'{f.relative_to(R)}: cannot be opened as an archive or not to its end ({e}); download it again'); continue
        out.append(f'unpacked {f.relative_to(R)}' if not lacks else f'{f.relative_to(R)}: not unpacked, because these files are not in it as the game was linked with them: {", ".join(lacks)}')
    return out

def member(folder, name):
    """the file of that name in the folder, capitals or not (Kernel32.Lib)"""
    if not folder.is_dir(): return None
    return next((p for p in folder.iterdir() if p.name.lower() == name), None)

_state = None
def state():
    """[(name, 'ok' | 'missing' | 'wrong', path or None, what to say)] for every library, what is built here last"""
    global _state
    if _state is not None: return _state
    Rt = roots(); out = []
    for name, (prod, sub, size, digest, what) in FILES.items():
        p = member(Rt[prod] / sub, name) if prod in Rt else None
        if p is None: out.append((name, 'missing', None, f'{name} ({prod}, {sub}): {what}'))
        elif p.stat().st_size != size or sha(p) != digest: out.append((name, 'wrong', None, f'{p.relative_to(R)}: another file than the one the game was linked with, so it is not used ({p.stat().st_size:,} bytes; wanted {size:,}, SHA-256 {digest[:16]}...)'))
        else: out.append((name, 'ok', p, f'{name}: {what}'))
    ok = {n: p for n, s, p, w in out if s == 'ok'}
    try: p, msg = build_strmbase(Rt.get(DX), Rt.get(VS), ok.get('strmiids.lib'))
    except OSError as e: p, msg = None, f'strmbase.lib could not be built: {e}'
    out.append(('strmbase.lib', 'ok' if p else 'missing', p, msg))
    for f in SAMPLES:
        try: p, msg = build_sample(Rt.get(DX), Rt.get(VS), f)
        except OSError as e: p, msg = None, f'{f}.obj could not be built: {e}'
        out.append((f + '.obj', 'ok' if p else 'missing', p, msg))
    _state = out; return out

def find():
    S = state()
    return {n: p for n, s, p, w in S} if all(s == 'ok' for n, s, p, w in S) else None

def why(): return [w for n, s, p, w in state() if s != 'ok']

@functools.lru_cache(None)
def trusted():   # compiler and wibo are the right files: nothing else is started
    return setup.compiler()[0] == 'ok' and setup.wibo_file()[0] == 'ok'
ADVAPI = pathlib.Path(__file__).resolve().parent / 'advapi32.c'          # see there
def compiler(vs):
    """CL.EXE, or None: the compiler is the project's own (toolchain/msvc7.0); the headers of the classes and samples are Visual Studio .NET 2002's"""
    cl = next((p for p in BIN.iterdir() if p.name.lower() == 'cl.exe'), None) if BIN.is_dir() else None
    return cl if vs is not None and trusted() else None

def stamp_of(cl, flags, *files):
    h = hashlib.sha256(' '.join(flags).encode() + sha(cl).encode())
    for p in files: h.update(p.name.lower().encode() + p.read_bytes())
    return h.hexdigest()

def build_strmbase(dx, vs, strmiids):
    """-> (path or None, what to say). Compiled once; again when the sources, the settings or the compiler change."""
    what = 'strmbase.lib: the DirectShow base classes, built here from the SDK\'s source'; cl = compiler(vs)
    if dx is None or not (dx / BASECLASSES).is_dir(): return None, f'strmbase.lib: the DirectShow base classes\' source is not there ({DX}, {BASECLASSES})'
    if cl is None or strmiids is None: return None, 'strmbase.lib: needs the compiler and wibo (toolchain/), the headers of Visual Studio .NET 2002 and strmiids.lib'
    files = sorted(p for p in (dx / BASECLASSES).iterdir() if p.suffix.lower() in ('.cpp', '.h')); inc = ['.', dx / 'include', vs / 'Vc7/include', vs / 'Vc7/PlatformSDK/Include']
    now = stamp_of(cl, STRMBASE_FLAGS + STRMBASE_SRC, strmiids, ADVAPI, *files)
    D = OUT / 'strmbase'; lib = OUT / 'strmbase.lib'; stamp = D / 'stamp'
    if lib.exists() and stamp.exists() and stamp.read_text() == now: return lib, what
    shutil.rmtree(D, ignore_errors=True); D.mkdir(parents=True); lib.unlink(missing_ok=True)
    for p in files: shutil.copyfile(p, D / p.name)
    for cmd in ([W, cl, '/nologo', '/c', '/O1', f'/I{ADVAPI.parent}', '/Foadvapi32.obj', '/TcZ:' + str(ADVAPI).replace('/', '\\')],
                [W, BIN / 'LINK.EXE', '/NOLOGO', '/DLL', '/NOENTRY', '/NODEFAULTLIB', '/EXPORT:CryptAcquireContextA=_CryptAcquireContextA@20', '/EXPORT:CryptGenRandom=_CryptGenRandom@12', '/EXPORT:CryptReleaseContext=_CryptReleaseContext@8', '/OUT:ADVAPI32.dll', 'advapi32.obj']):
        p = subprocess.run(cmd, cwd=D, capture_output=True, text=True, errors='replace')
        if p.returncode: return None, 'strmbase.lib: the stand-in ADVAPI32.dll could not be built: ' + (p.stdout + p.stderr).strip()[-300:]
    for f in sorted(STRMBASE_SRC, key=lambda f: f != 'dllentry'):        # one after the other: a small job
        p = subprocess.run([W, cl, *STRMBASE_FLAGS, ('/Yc' if f == 'dllentry' else '/Yu') + 'streams.h', '/Fpstreams.pch', *[f'/I{i}' for i in inc], f'/Fo{f}.obj', f + '.cpp'], cwd=D, capture_output=True, text=True, errors='replace')
        if p.returncode or not (D / (f + '.obj')).exists(): return None, f'strmbase.lib: {f}.cpp does not compile: ' + (p.stdout + p.stderr).strip()[-300:]
    shutil.copyfile(strmiids, D / 'strmiids.lib')       # LIB.EXE is given files of its own folder only
    p = subprocess.run([W, BIN / 'LIB.EXE', 'strmiids.lib', '/nologo', '/out:STRMBASE.lib', '/nodefaultlib', *[f + '.obj' for f in STRMBASE_SRC]], cwd=D, capture_output=True, text=True, errors='replace')
    if p.returncode or not (D / 'STRMBASE.lib').exists(): return None, 'strmbase.lib: LIB.EXE gave no library: ' + (p.stdout + p.stderr).strip()[-300:]
    if not any('strmiids' in n.lower() for n, d, off in members((D / 'STRMBASE.lib').read_bytes())): return None, 'strmbase.lib: LIB.EXE left strmiids.lib out of it'
    shutil.copyfile(D / 'STRMBASE.lib', lib); stamp.write_text(now)
    return lib, what

def build_sample(dx, vs, f):
    """one of the SDK's sample files (SAMPLES) -> (path of its object or None, what to say)"""
    what = f'{f}.obj: {f}.cpp of the SDK\'s framework for samples, compiled here; the linker removes it, but it changes the order of things'; cl = compiler(vs)
    if dx is None or not (dx / SAMPLES_DIR / 'src' / (f + '.cpp')).exists(): return None, f'{f}.obj: {f}.cpp is not there ({DX}, {SAMPLES_DIR}/src)'
    if cl is None: return None, f'{f}.obj: needs the compiler and wibo (toolchain/) and the headers of Visual Studio .NET 2002'
    src = dx / SAMPLES_DIR / 'src'; inc = [dx / SAMPLES_DIR / 'include', dx / 'include', vs / 'Vc7/include', vs / 'Vc7/PlatformSDK/Include']
    now = stamp_of(cl, SAMPLES_FLAGS, src / (f + '.cpp'), *sorted((dx / SAMPLES_DIR / 'include').iterdir())); o = OUT / (f + '.obj'); stamp = OUT / (f + '.stamp')
    if o.exists() and stamp.exists() and stamp.read_text() == now: return o, what
    OUT.mkdir(parents=True, exist_ok=True); stamp.unlink(missing_ok=True); o.unlink(missing_ok=True)          # the stamp first: broken off here, it would speak for another object
    p = subprocess.run([W, cl, *SAMPLES_FLAGS, *[f'/I{i}' for i in inc], f'/Fo{o}', f + '.cpp'], cwd=src, capture_output=True, text=True, errors='replace')
    if p.returncode or not o.exists(): return None, f'{f}.obj: {f}.cpp does not compile: ' + (p.stdout + p.stderr).strip()[-300:]
    stamp.write_text(now); return o, what

# Three more files of Microsoft's stood in Konami's link, and nothing of them but traces is in the game: d3dfont.cpp, d3dutil.cpp and
# dxutil.cpp, the DirectX 8.1 SDK's framework for sample programs. The linker removed all their functions, but what they ask for shows
# (docs/final-link.md, "The SDK's sample files"): asinf (d3dutil), then strncpy (dxutil) as the last names our objects ask the C runtime
# for, MulDiv (d3dfont) as the last of KERNEL32, and the number 2^32 (dxutil) between our last file's constants and the C runtime's.
# Compiled here from the SDK's source like strmbase, and given to the linker behind our last file.
SAMPLES_DIR = 'samples/Multimedia/Common'; SAMPLES = ['d3dfont', 'd3dutil', 'dxutil']
SAMPLES_FLAGS = ['/nologo', '/O2', '/GS', '/W0', '/c']

# Names that Konami's objects asked the libraries for in functions the linker then removed, and that no object of ours asks for at that
# place (docs/final-link.md, "What the libraries tell"). The order of the libraries' code, of the import names and of the import address
# table shows them; the functions are not known. An object with nothing but these names is linked behind the file named: it gives no byte,
# it only makes the linker meet the names where Konami's did. (file, names, what is known)
REMOVED = [('src/pc/d3d_device.c', ['__isnan', '_sprintf', '__imp__OutputDebugStringA@4', '__imp__QueryPerformanceCounter@4', '__imp__InterlockedExchange@8', '__imp__QueryPerformanceFrequency@4'],
            'named somewhere from the last functions of d3d_device.c on to programFolder in input.cpp. Sure: sprintf, the two of the performance counter, and '
            'something of the C runtime\'s ieeemisc.obj (__isnan stands for _isnan, _finite, _copysign ...). Two more of KERNEL32 beside them follow from the address table; that they are these two is likely'),
           ('src/pc/frame_time.c', ['__allmul'], 'a 64-bit multiplication, named somewhere from sound.cpp to WinMain in main.c'),
           ('src/pc/options.c', ['__imp__SetThreadPriority@8', '__imp__GetCurrentThread@0'], 'named somewhere from the end of movie_graph.cpp to the first functions of main.c')]
# Konami's version of the three sample files named one function of GDI32 fewer than the 8.1 SDK's (the address table again: with one fewer
# of the 14 that nothing else names, all its 144 entries stand right, with all 14 they do not). Which one is not known; this one is left
# out, because it is as long as another name of the file, which goes in its place.
FEWER = ('d3dfont.obj', b'__imp__ExtTextOutA@32', b'__imp__DeleteObject@4')

# The order in which the linker went through the libraries when Konami linked, as far as the game shows it (docs/final-link.md,
# "The libraries on the command line"). What fixes each place:
#   kernel32, user32, gdi32, advapi32, ole32, d3d8, winmm, dinput8, dsound, imm32      the order of the import directory
#   kernel32 before libcmt     the first batch of KERNEL32's names in the table of import names has none that only the C runtime uses
#   gdi32 before d3dx8         the import address table: with D3DX before it 12 of its 144 entries stand right, behind it 113 (user32: 52)
#   libcmt, then d3dx8         the C runtime's code stands first behind the game's (0x575de0), D3DX's behind it (0x581f40 on)
#   d3dx8, d3d8, dinput8, dsound, strmbase, imm32    their code and jump stubs stand in this order (0x581f40 to 0x5b54f6)
#   oleaut32                   nothing of it is in the game; code of strmbase that the linker removes asks for two of its functions
#   dinput8, dxguid, strmiids, strmbase, uuid      the constants their members bring stand in this order (0x5d1e54, 0x5d2274, 0x5d23a4, 0x5d2594, 0x5d29cc).
#                              So strmiids.lib stood on the command line itself, though strmbase.lib holds a copy of it
#   oldnames                   leaves no trace that was found
# Not fixed: where libcmt stands between kernel32 and d3dx8, d3dx8 between gdi32 and d3d8, dxguid and strmiids among dsound; whether the list was a command line,
# default libraries or both.
ORDER = ['kernel32.lib', 'libcmt.lib', 'user32.lib', 'gdi32.lib', 'advapi32.lib', 'ole32.lib', 'oleaut32.lib', 'd3dx8.lib', 'd3d8.lib', 'winmm.lib',
         'dinput8.lib', 'dxguid.lib', 'dsound.lib', 'strmiids.lib', 'strmbase.lib', 'imm32.lib', 'uuid.lib', 'oldnames.lib']

# A file of ours that stands on Microsoft's headers which are not in the project: it is compiled with a header of ours that declares what it
# needs (include/pc_dshow_base.h). Where the real ones are here, it is compiled with them: the code is the same, and the object also has the
# functions of those headers that nobody calls, as Konami's had (the linker removes them, but they change the order of things).
REAL_HEADERS = {'src/pc/movie_graph.cpp': ('pc_dshow_base.h', '#include <streams.h>\n#include <atlbase.h>\n')}

def with_headers(F, src, flags):
    """the object of a file of ours (in the frozen copy F) compiled with Microsoft's own headers -> its path; None if src is no such file"""
    if src not in REAL_HEADERS: return None
    from coff import lock
    name, text = REAL_HEADERS[src]; Rt = roots(); dx, vs = Rt[DX], Rt[VS]; cl = compiler(vs); o = F / 'obj' / (src.rsplit('.', 1)[0] + '.real.obj'); stamp = o.with_suffix('.stamp')
    now = stamp_of(cl, [text, *flags], F / src, *sorted(p for p in (F / 'include').rglob('*') if p.is_file()))
    if o.exists() and stamp.exists() and stamp.read_text() == now: return o
    H = OUT / 'headers'; H.mkdir(parents=True, exist_ok=True); (H / name).write_text(text); stamp.unlink(missing_ok=True); o.unlink(missing_ok=True)          # the stamp first, as in build_sample
    inc = [H, F / 'include', dx / BASECLASSES, dx / 'include', vs / 'Vc7/atlmfc/include', R / 'toolchain/msvc7.0/Include']
    p = subprocess.run([W, cl, '/nologo', '/c', *flags, *[f'/I{i}' for i in inc], f'/Fo{o}', src], cwd=F, capture_output=True, text=True, errors='replace', pass_fds=lock()['pass_fds'])
    if p.returncode or not o.exists(): raise SystemExit(f'{src} does not compile with Microsoft\'s own headers in place of {name}: ' + (p.stdout + p.stderr).strip()[-400:])
    stamp.write_text(now); return o

class Archive:
    """one library file: .dir {public name: offset of the member that defines it}, member(offset) -> (name, bytes)"""
    def __init__(s, name, path):
        s.name = name; b = s.b = pathlib.Path(path).read_bytes(); s.dir = {}
        if b[:8] != b'!<arch>\n' or b[8:9] != b'/': raise SystemExit(f'{path}: not a library file')
        d = b[68:68 + int(b[56:66])]; n = int.from_bytes(d[:4], 'big'); names = d[4 + 4 * n:].split(b'\0')
        for i in range(n): s.dir.setdefault(names[i].decode('latin1'), int.from_bytes(d[4 + 4 * i:8 + 4 * i], 'big'))      # the first member that defines a name counts
        s.names = {off: n for n, d_, off in members(b)}
    def member(s, off):
        return s.names[off], s.b[off + 60:off + 60 + int(s.b[off + 48:off + 58])]

def members(b):
    """the members of a library file: (name, bytes, offset of the member's header)"""
    if b[:8] != b'!<arch>\n': return
    p = 8; long = b''
    while p + 60 <= len(b):
        h = b[p:p + 60]; n = h[:16].decode('latin1').rstrip(); size = int(h[48:58]); d = b[p + 60:p + 60 + size]; off = p; p += 60 + size + (size & 1)
        if n == '//': long = d; continue
        if n in ('/', ''): continue
        if n[0] == '/': n = re.split(rb'[\0\n]', long[int(n[1:]):], 1)[0].decode('latin1')
        yield n.rstrip('/'), d, off

def objects(M):
    """what the linker is given in front of the libraries, for take(): our objects in link order, REMOVED, the samples"""
    from coff import Obj; from mkobj import obj_bytes
    out = []
    for un in [un for un in M.order if not un.lib] + M.samples:
        out.append((un, un.obj)); out += [(f'removed code behind {after}', Obj('', obj_bytes([], [(n, 0, 0, 2) for n in names]))) for after, names, what in REMOVED if after == un.rel]
    return out

def sample(L, name):
    """the bytes of a sample file's object, without the function that Konami's version did not name (FEWER)"""
    b = L[name].read_bytes()
    if name == FEWER[0]:
        if b.count(FEWER[1] + b'\0') != 1: raise SystemExit(f'{name}: {FEWER[1].decode()} is not named once in it')
        b = b.replace(FEWER[1] + b'\0', FEWER[2] + b'\0')
    return b

def import_of(d):
    """a member that is an import record (20 bytes, the name, the DLL) -> (dll, function's name or number, the name objects know it by)"""
    sym, dll = d[20:].split(b'\0')[:2]; sym = sym.decode('latin1'); num = int.from_bytes(d[16:18], 'little'); kind = int.from_bytes(d[18:20], 'little') >> 2 & 7
    return dll.decode('latin1'), num if kind == 0 else sym.lstrip('_?@').split('@')[0] if kind == 3 else sym[1:] if kind == 2 else sym, sym

class Taken:
    """one member the linker takes: .lib (library file), .member (its name in it), .off, .data (its bytes), .name (the name that was missing),
    .asker (who asked for it first: an object of the list, or an earlier Taken; None: the entry point), 
    .turn (0: the first time through the libraries, 1 ...), for an import .imp (dll, function name or number, the name objects know it by)"""
    __slots__ = 'lib member off data name asker turn imp obj'.split()

def take(objects, L, entry='_WinMainCRTStartup', read=None):
    """What LINK.EXE takes out of the libraries, in its order: ([Taken], [names nobody defines]). objects: [(who, coff.Obj)] in command-line order; L: find().
    The rule (E: the order equals the linker's in every link compared, tools/link/konami.py checks it each time): the missing names stand
    in one list, in the order in which the objects first name them (each object's symbol table from the start), the program's entry last.
    The libraries are gone through in their order, each from the start of the list: a name it defines brings the member in, whose own
    missing names join the end of the list at once. When all libraries are done and something came in, again from the first."""
    from coff import Obj
    A = [Archive(n, L[n]) for n in ORDER]; have = set(); listed = set(); todo = []; seen = set(); out = []
    def names(who, o):
        for y in o.symbols:
            if y and y.cls == 2 and (y.sec != 0 or y.value): have.add(y.name)          # defined, or room given (a global without a value)
        for y in o.symbols:
            if y and y.cls == 2 and y.sec == 0 and not y.value and y.name not in listed: listed.add(y.name); todo.append((y.name, who))
    for who, o in objects: names(who, o)
    if entry not in listed: listed.add(entry); todo.append((entry, None))
    again = True; turn = -1
    while again:
        again = False; turn += 1
        for a in A:
            i = 0
            while i < len(todo):
                name, asker = todo[i]; i += 1
                off = None if name in have else a.dir.get(name)
                if off is None or (a.name, off) in seen: continue
                seen.add((a.name, off)); again = True; t = Taken(); t.lib = a.name; t.off = off; t.member, t.data = a.member(off); t.name = name; t.asker = asker; t.turn = turn; t.imp = None; t.obj = None; out.append(t)
                if t.data[:4] == b'\0\0\xff\xff':          # an import: a record of 20 bytes, the name, the DLL
                    t.imp = import_of(t.data); dll, f, sym = t.imp; have.update((sym, '__imp_' + sym))
                    d = '__IMPORT_DESCRIPTOR_' + dll.rsplit('.', 1)[0]
                    if d not in listed: listed.add(d); todo.append((d, t))
                else: t.obj = Obj(f'{a.name}({t.member})', t.data); names(t, t.obj)
    return out, [n for n, who in todo if n not in have]

if __name__ == '__main__':
    if set(sys.argv[1:]) - {'--short'}: print('not understood. The first lines of tools/link/libs.py say how it is used', file=sys.stderr); sys.exit(2)
    for l in unpack(): print(l)
    S = state(); all_ = find() is not None
    if '--short' in sys.argv and all_: print(f'ok       all {len(S)} of Microsoft\'s original libraries are here: {len(FILES)} library files as Microsoft made them, and what is built from Microsoft\'s source, in work/libs (not libs/, which is for the decompiled source)'); sys.exit(0)
    if '--short' in sys.argv:
        bad = [w for n, s, p, w in S if s != 'ok']; print(f'missing  {len(bad)} of {len(S)} (python3 -I tools/link/libs.py lists them)'); [print('wrong    ' + w) for n, s, p, w in S if s == 'wrong']; sys.exit(1)
    for n, s, p, w in S: print(f'{s:8} {w}' + (f'   ({p.relative_to(R)})' if p else ''))
    print('\n' + ('All the original libraries are here: the link tools use them.' if all_ else 'Not all libraries are here: the link tools take the libraries\' bytes from the game\'s program. docs/setting-up.md says where they come from.'))
    sys.exit(0 if all_ else 1)
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
