"""Runs a tool of this project on Windows itself, without a Linux inside it and without wibo:
  python -I tools/windows.py <tool.py> [its arguments]          for example   python -I tools/windows.py tools/show.py 0x00421a10
  python -I tools/windows.py --llvm                             brings llvm-objdump.exe, see below
The tools that README.md names come here by themselves: python -I tools/setup.py ... is enough.
The tools were written on a Mac. They are not changed for Windows; this file gives them, before they start, what they expect, and changes nothing that they decide:
- paths: '/folder/file' without a drive letter, which Windows takes for the drive it stands on; os.path and pathlib work as on a Mac. A path on another drive is reached through
  a link in work/windows/drives.
- the compilers: they are Windows programs, so they are started directly. Where a command says toolchain/wibo/wibo, that word is left out.
- text files end their lines as on a Mac, and are UTF-8.
- rsync (copying a folder), nice (lower priority), fcntl (one run at a time), symbolic links (a folder: a junction, a file: a hard link), a file in /tmp: done with what Windows has.
- /tmp is the folder \\tmp of the project's drive, made when it is needed and removed at the end if it is empty. Other temporary files lie in work/windows/tmp.
- msvcr71.dll and msvcp71.dll, which the compiler of the Xbox version (7.1) asks for and its archive does not hold: stand-ins are built in work/windows with the compiler of 2002. The first
  passes everything on to MSVCR70.DLL, which lies beside that compiler; the second is tools/windows_msvcp71.cpp.
- the identifier in the program's debug record: on a Mac a stand-in RPCRT4.dll hands the linker the game's own (tools/link/whole.py). Windows always takes its own RPCRT4.dll, so
  here the same 16 bytes are put into the linker's file right after the link.
- llvm-objdump, which reads instructions (on a Mac Apple's xcrun finds it): the build with the library source needs it, and every tool that shows instructions. --llvm loads it from the Rust
  project's server (one archive of 50 MB; its checksum stands below) and puts the one program into toolchain/windows. One that is in the search path already does as well.
Needs Python 3.12 or later; tested with 3.13 on Windows 10.
Exit status: that of the tool; 2 if this file cannot start it."""
import sys, os
if os.name != 'nt': sys.exit('tools/windows.py is for Windows only: start the tool itself')
if len(sys.argv) < 2: print(__doc__, file=sys.stderr); sys.exit(2)
if sys.version_info < (3, 12): print('tools/windows.py needs Python 3.12 or later', file=sys.stderr); sys.exit(2)
import subprocess, ntpath
SELF = ntpath.realpath(__file__); ROOT = ntpath.dirname(ntpath.dirname(SELF)); DRIVE = ROOT[:2]
if not sys.flags.utf8_mode: sys.exit(subprocess.run([sys.executable, '-I', '-X', 'utf8', SELF, *sys.argv[1:]]).returncode)
sys.sh4_windows = True          # the tools look for this: they are started through this file
import re, io, glob, time, types, errno, atexit, shutil, signal, struct, builtins, tempfile, posixpath, pathlib, threading, ctypes, msvcrt, _winapi

WORK = ROOT + '\\work\\windows'
def native(p):   # /a/b -> C:\a\b
    p = os.fspath(p).replace('/', '\\'); return DRIVE + p if p[:1] == '\\' and p[:2] != '\\\\' else p
def plain(p):    # C:\a\b -> /a/b
    if not isinstance(p, str): return p
    if p[:4] == '\\\\?\\': p = p[4:]
    if not re.match(r'[A-Za-z]:[\\/]', p): return p.replace('\\', '/')
    if p[:2].lower() == DRIVE.lower(): return p[2:].replace('\\', '/')
    d = f'{WORK}\\drives\\{p[0].upper()}'          # another drive
    if not ntpath.isdir(d): _makedirs(ntpath.dirname(d), exist_ok=True); _winapi.CreateJunction(p[:2] + '\\', d)
    return (d[2:] + p[2:]).replace('\\', '/')
absolute = lambda p: re.match(r'[A-Za-z]:[\\/]|\\\\\?\\', p) if isinstance(p, str) else None
_getcwd, _scandir, _readlink = os.getcwd, os.scandir, os.readlink; _makedirs = lambda p, exist_ok=True: os.makedirs(plain(p), exist_ok=exist_ok)

# ---------------------------------------------------------------- os, os.path, pathlib
def patient(f):   # a virus scanner or the indexer may hold a new file for a moment
    def g(*a, **k):
        for i in range(40):
            try: return f(*a, **k)
            except PermissionError:
                if i == 39: raise
                time.sleep(0.05)
    return g
class Entry:      # os.DirEntry with a path of our form; a junction counts as a symbolic link
    __slots__ = 'e', 'path', 'name'
    def __init__(s, e, top): s.e = e; s.name = e.name; s.path = posixpath.join(top, e.name)
    def __fspath__(s): return s.path
    def is_symlink(s): return s.e.is_symlink() or s.e.is_junction()
    def is_junction(s): return False
    def is_dir(s, *, follow_symlinks=True): return s.e.is_dir() if follow_symlinks else not s.is_symlink() and s.e.is_dir(follow_symlinks=False)
    def is_file(s, *, follow_symlinks=True): return s.e.is_file(follow_symlinks=follow_symlinks)
    def stat(s, *, follow_symlinks=True): return os.stat(s.path) if follow_symlinks else s.e.stat(follow_symlinks=False)
    def inode(s): return s.e.inode()
class scandir:
    def __init__(s, path='.'): s.top = plain(os.fspath(path)); s.it = _scandir(path)
    def __iter__(s): return s
    def __next__(s): return Entry(next(s.it), s.top)
    def __enter__(s): return s
    def __exit__(s, *a): s.it.close()
    def close(s): s.it.close()
def symlink(target, link, target_is_directory=False, **k):
    link = native(link); t = native(target); t = t if ntpath.isabs(t) else ntpath.join(ntpath.dirname(ntpath.abspath(link)), t)
    if ntpath.isdir(t): _winapi.CreateJunction(ntpath.normpath(t), ntpath.abspath(link)); return
    try: os.link(t, link)
    except OSError as e:
        if ntpath.lexists(link): raise FileExistsError(errno.EEXIST, 'there already', link) from e
        shutil.copyfile(t, link)
def kill(pid, sig):
    if sig: return _kill(pid, sig)
    k = ctypes.WinDLL('kernel32'); k.OpenProcess.restype = ctypes.c_void_p; h = k.OpenProcess(0x1000, False, pid)          # signal 0: does it live? (os.kill would send Ctrl+C)
    if not h: raise ProcessLookupError(errno.ESRCH, 'no such process')
    c = ctypes.c_ulong(); k.GetExitCodeProcess(ctypes.c_void_p(h), ctypes.byref(c)); k.CloseHandle(ctypes.c_void_p(h))
    if c.value != 259: raise ProcessLookupError(errno.ESRCH, 'no such process')
_kill = os.kill
def nice(n):
    k = ctypes.WinDLL('kernel32'); k.GetCurrentProcess.restype = ctypes.c_void_p; k.SetPriorityClass(ctypes.c_void_p(k.GetCurrentProcess()), 0x4000 if n > 0 else 0x20); return n
for f in ('replace', 'rename', 'unlink', 'remove', 'rmdir'): setattr(os, f, patient(getattr(os, f)))
os.scandir = scandir; os.symlink = symlink; os.kill = kill; os.nice = nice; os.getcwd = lambda: plain(_getcwd()); os.readlink = lambda p, **k: plain(_readlink(p)); os.sep = '/'; os.altsep = None
_abspath = posixpath.abspath; posixpath.abspath = lambda p: _abspath(plain(p) if absolute(p) else p)
posixpath.realpath = lambda p, *, strict=False: plain(ntpath.realpath(os.fspath(p), strict=strict))
posixpath.islink = lambda p: ntpath.islink(p) or ntpath.isjunction(p)
os.path = sys.modules['os.path'] = posixpath
if ntpath.splitdrive(_getcwd())[0].lower() != DRIVE.lower(): os.chdir(ROOT)

class Path(pathlib.Path, pathlib.PurePosixPath):
    __slots__ = ()
    def __init__(s, *a, **k): super().__init__(*[plain(x) if absolute(x) else x for x in a], **k)
    def is_symlink(s): return posixpath.islink(s)
    def is_junction(s): return False
for m in {pathlib, sys.modules[pathlib.Path.__module__]}: m.WindowsPath = m.PosixPath = Path
for c in [c for c in vars(glob).values() if isinstance(c, type) and 'scandir' in vars(c)]: c.scandir = staticmethod(scandir)

# ---------------------------------------------------------------- files
_open = io.open
def open_(file, mode='r', buffering=-1, encoding=None, errors=None, newline=None, closefd=True, opener=None):
    if newline is None and 'b' not in mode and set(mode) & set('wax'): newline = '\n'
    return _open(file, mode, buffering, encoding, errors, newline, closefd, opener)
io.open = builtins.open = open_
for s in (sys.stdout, sys.stderr): s.reconfigure(newline='\n')
_makedirs(WORK + '\\tmp', exist_ok=True); tempfile.tempdir = plain(WORK + '\\tmp')
_mkdtemp, _named = tempfile.mkdtemp, tempfile.NamedTemporaryFile
def mkdtemp(suffix=None, prefix=None, dir=None):
    if dir == '/tmp' and not posixpath.isdir('/tmp'):
        _makedirs('/tmp', exist_ok=True); atexit.register(lambda: [os.rmdir('/tmp') for _ in [0] if posixpath.isdir('/tmp') and not os.listdir('/tmp')])
    return _mkdtemp(suffix, prefix, dir)
tempfile.mkdtemp = mkdtemp
tempfile.NamedTemporaryFile = lambda *a, **k: _named(*a, **{'delete_on_close': False, **k})          # another program must be able to read it while it is open here

# ---------------------------------------------------------------- one run at a time
who = lambda fd: '{0.st_dev}:{0.st_ino}'.format(os.fstat(fd))
def flock(f, how):
    fd = f if isinstance(f, int) else f.fileno()
    if how & 8: os.lseek(fd, 1 << 30, 0); msvcrt.locking(fd, msvcrt.LK_UNLCK, 1); return
    if os.environ.get('SH4_WINDOWS_LOCK') == who(fd): return          # the tool that started this one holds it
    while True:
        at = os.lseek(fd, 0, 1); os.lseek(fd, 1 << 30, 0)
        try: msvcrt.locking(fd, msvcrt.LK_NBLCK, 1); return
        except OSError:
            if how & 4: raise BlockingIOError(errno.EWOULDBLOCK, 'another run holds it') from None
        finally: os.lseek(fd, at, 0)
        time.sleep(0.2)
fc = sys.modules['fcntl'] = types.ModuleType('fcntl'); fc.LOCK_SH, fc.LOCK_EX, fc.LOCK_NB, fc.LOCK_UN, fc.flock = 1, 2, 4, 8, flock
_signal = signal.signal; signal.SIGPIPE = -13; signal.signal = lambda s, h: None if s == -13 else _signal(s, h)

# ---------------------------------------------------------------- starting programs
def exports(p):   # the names a DLL offers
    b = _open(p, 'rb').read(); u = lambda f, o: struct.unpack_from('<' + f, b, o); h = u('I', 60)[0]; S = [u('4I', h + 24 + u('H', h + 20)[0] + 40 * i + 8) for i in range(u('H', h + 6)[0])]
    at = lambda a: next(a - va + ro for vs, va, rs, ro in S if va <= a < va + max(vs, rs)); e = at(u('I', h + 24 + 96)[0]); names = at(u('I', e + 32)[0]); z = lambda o: b[o:b.index(b'\0', o)].decode()
    return [z(at(u('I', names + 4 * i)[0])) for i in range(u('I', e + 24)[0])]
_making = threading.Lock()
def runtime71():
    """msvcr71.dll and msvcp71.dll, built once"""
    with _making:
        if all(ntpath.exists(f'{WORK}\\msvc{x}71.dll') for x in 'rp'): return
        B = ROOT + '\\toolchain\\msvc7.0\\Bin\\'; D = _mkdtemp(prefix='runtime71-', dir=WORK); E = [n for n in exports(B + 'MSVCR70.DLL') if n != '__CppXcptFilter']
        for n, t in (('r70.def', 'LIBRARY MSVCR70.DLL\nEXPORTS\n' + '\n'.join(E)), ('r71.def', 'LIBRARY MSVCR71.DLL\nEXPORTS\n__CppXcptFilter\n' + '\n'.join(f'{n}=MSVCR70.{n}' for n in E)),
                     ('r71.c', '/* the one function of MSVCR71.DLL that MSVCR70.DLL lacks: the filter for errors that C++ threw */\nint __cdecl _XcptFilter(unsigned long, void *);\n'
                               'int __cdecl __CppXcptFilter(unsigned long code, void *p) { return code == 0xe06d7363 ? _XcptFilter(code, p) : 0; }\n')): open_(posixpath.join(D, n), 'w').write(t + '\n')
        shutil.copyfile(ROOT + '\\tools\\windows_msvcp71.cpp', D + '/p71.cpp')
        for c in (['LIB.EXE', '/nologo', '/MACHINE:X86', '/DEF:r70.def', '/OUT:r70.lib'], ['CL.EXE', '/nologo', '/c', '/O1', 'r71.c', 'p71.cpp'],
                  ['LINK.EXE', '/NOLOGO', '/DLL', '/NOENTRY', '/NODEFAULTLIB', '/DEF:r71.def', '/OUT:msvcr71.dll', 'r71.obj', 'r70.lib'], ['LINK.EXE', '/NOLOGO', '/DLL', '/NOENTRY', '/NODEFAULTLIB', '/OUT:msvcp71.dll', 'p71.obj', 'r70.lib']):
            r = _run([B + c[0], *c[1:]], cwd=native(D), capture_output=True, text=True, errors='replace', env=clean(os.environ))
            if r.returncode: raise OSError(f'tools/windows.py: the stand-ins for msvcr71.dll and msvcp71.dll could not be built: {(r.stdout + r.stderr).strip()[-400:]}')
        shutil.copyfile(B + 'MSVCR70.DLL', WORK + '\\msvcr70.dll')
        for x in 'pr': os.replace(f'{D}/msvc{x}71.dll', f'{WORK}\\msvc{x}71.dll')
        shutil.rmtree(D, ignore_errors=True)
def clean(env):   # what a Visual Studio of this computer may have set is not for these compilers
    e = {k: v for k, v in env.items() if k.upper() not in ('INCLUDE', 'LIB', 'LIBPATH', 'CL', '_CL_', 'LINK', '_LINK_')}; e['PATH'] = WORK + ';' + e.get('PATH', ''); e['TMP'] = e['TEMP'] = WORK + '\\tmp'; return e
def word(a):      # one word for a compiler: whole paths get their drive letter back
    m = re.match(r'(/(?:F[A-Za-z]|I|T[cp]|[A-Za-z]+:))((?:Z:)?[\\/].*)$', a)
    if m: return m[1] + native(m[2][2:] if m[2][:2] == 'Z:' else m[2])
    return native(a) if a[:1] == '/' and a.count('/') > 1 and os.path.exists(a) else a
def command(args, kw):
    """the command as Windows wants it -> (args, kw)"""
    if isinstance(args, (str, bytes)): return args, kw
    a = [os.fspath(x) for x in args]; kw = dict(kw); env = kw.get('env'); cwd = native(kw['cwd']) if kw.get('cwd') else None
    if cwd: kw['cwd'] = cwd
    if a[0] == 'nice': a = a[3:] if a[1] == '-n' else a[1:]
    if a[0] == 'xcrun' and not _which('xcrun'): a = a[1:]          # Apple's launcher: LLVM's own program is started
    fds = kw.pop('pass_fds', ())
    if fds: env = {**(env or os.environ), 'SH4_WINDOWS_LOCK': who(fds[0]), 'SH4_LOCK': ''}
    if a[0].endswith('toolchain/wibo/wibo'):
        exe = native(a[1]); exe = exe if ntpath.isabs(exe) else ntpath.join(cwd or _getcwd(), exe); a = [ntpath.normpath(exe), *map(word, a[2:])]; env = clean(env or os.environ)
        if '\\msvc7.1\\' in a[0].lower() or ntpath.exists(ntpath.join(ntpath.dirname(a[0]), 'mspdb71.dll')): runtime71()
        for i, x in enumerate(a):
            if x[:1] == '@' and i:          # the linker's commands stand in a file
                f = ntpath.join(cwd or _getcwd(), x[1:]); t = _open(f, errors='surrogateescape').read(); new = '\n'.join(map(word, t.split('\n')))
                if new != t: _open(f + '.win', 'w', errors='surrogateescape').write(new); a[i] = x + '.win'
    elif a[0] == sys.executable and a[1:2] == ['-I']: a = [a[0], '-I', '-X', 'utf8', SELF, *a[2:]]
    elif '/' in a[0]: a[0] = native(a[0])
    if env is not None: kw['env'] = env
    return a, kw
_run, _Popen, _which = subprocess.run, subprocess.Popen, shutil.which
class Popen(_Popen):
    def __init__(s, args, *rest, **kw): args, kw = command(args, kw); super().__init__(args, *rest, **kw)
def rsync(a):     # rsync -a [--checksum] [--delete] FROM TO/ : TO/<name of FROM> becomes the same as FROM
    src, to = [x for x in a[1:] if x[:1] != '-']; to = posixpath.join(to, posixpath.basename(src)); os.makedirs(to, exist_ok=True); seen = set()
    for d, D, F in os.walk(src):
        r = posixpath.relpath(d, src)
        for n in D: seen.add(posixpath.normpath(posixpath.join(r, n))); os.makedirs(posixpath.join(to, r, n), exist_ok=True)
        for n in F:
            p, q = posixpath.join(d, n), posixpath.join(to, r, n); seen.add(posixpath.normpath(posixpath.join(r, n)))
            if not posixpath.isfile(q) or _open(p, 'rb').read() != _open(q, 'rb').read(): shutil.copy2(p, q)
    for d, D, F in os.walk(to, topdown=False):
        r = posixpath.relpath(d, to)
        for n in F + D:
            if posixpath.normpath(posixpath.join(r, n)) not in seen: q = posixpath.join(d, n); (os.rmdir if n in D and not posixpath.islink(q) else os.unlink)(q)
def identifier(a, cwd):
    """after a link beside a stand-in RPCRT4.dll: its 16 bytes into the debug record of the linker's file"""
    c = ntpath.join(cwd, 'rpcrt4.c')
    if not (a[0].upper().endswith('LINK.EXE') and ntpath.exists(c) and ntpath.exists(ntpath.join(cwd, 'RPCRT4.dll'))): return
    ident = bytes(int(x, 16) for x in re.search(r'\{(0x[0-9a-f]{2}(?:, 0x[0-9a-f]{2}){15})\}', _open(c).read())[1].split(', ')); words = list(a)
    for x in a[1:]:
        if x[:1] == '@': words += _open(ntpath.join(cwd, x[1:]), errors='replace').read().split('\n')
    out = next((ntpath.join(cwd, x[5:]) for x in words if x[:5].upper() == '/OUT:'), '')
    if out.lower().endswith('.exe') and ntpath.exists(out):
        b = _open(out, 'rb').read(); new = re.sub(rb'(?s)RSDS.{16}(.{4}[A-Z]:\\)', lambda m: b'RSDS' + ident + m[1], b)
        if new != b: _open(out, 'wb').write(new)
def run(args, *rest, **kw):
    if not isinstance(args, (str, bytes)):
        a = [os.fspath(x) for x in args]
        if a[0] == 'rsync': rsync(a); return subprocess.CompletedProcess(args, 0, '', '')
    r = _run(args, *rest, **kw)
    if not isinstance(args, (str, bytes)) and a[0].endswith('toolchain/wibo/wibo') and r.returncode == 0: identifier(a[1:], native(kw.get('cwd') or _getcwd()))
    return r
subprocess.run = run; subprocess.Popen = Popen
shutil.which = lambda n, *a, **k: n if n == 'rsync' else _which(n, *a, **k)
os.environ['PATH'] = ROOT + '\\toolchain\\windows;' + os.environ.get('PATH', '')
w = ROOT + '\\toolchain\\wibo\\wibo'          # some tools look whether it is there
if ntpath.isdir(ROOT + '\\toolchain') and not ntpath.exists(w): _makedirs(ntpath.dirname(w), exist_ok=True); _open(w, 'w').write('Not wibo: on Windows the compilers are started directly (tools/windows.py).\n')

LLVM = 'https://static.rust-lang.org/dist/2026-12-24/llvm-tools-1.101.0-x86_64-pc-windows-msvc.tar.xz', '0b946816f514d6d9b1d8beb3605789d4454f7dc6c7e817a670aa30ce7c013bca'
def llvm():
    import hashlib, tarfile, urllib.request
    print(f'Loading {LLVM[0]} (50 MB) ...', flush=True)
    try:
        with urllib.request.urlopen(LLVM[0], timeout=60) as r: b = r.read()
    except OSError as e: print(f'it could not be loaded: {e}', file=sys.stderr); return 1
    if hashlib.sha256(b).hexdigest() != LLVM[1]: print('it has another checksum than the one in tools/windows.py, so it was not used', file=sys.stderr); return 1
    to = '/'.join([plain(ROOT), 'toolchain/windows']); _makedirs(to)
    with tarfile.open(fileobj=io.BytesIO(b)) as t: d = t.extractfile(next(m for m in t if m.name.endswith('/llvm-objdump.exe'))).read()
    with _open(to + '/llvm-objdump.exe', 'wb') as f: f.write(d)
    print('ok: toolchain/windows/llvm-objdump.exe'); return 0

if __name__ == '__main__':
    import runpy
    if sys.argv[1] == '--llvm': sys.exit(llvm())
    sys.argv = [plain(x) if absolute(x) else x for x in sys.argv[1:]]
    if sys.argv[0] == '-c': code = sys.argv.pop(1); exec(compile(code, '<string>', 'exec'), {'__name__': '__main__'}); sys.exit(0)
    if not posixpath.isfile(sys.argv[0]): print(f'{sys.argv[0]}: there is no such tool', file=sys.stderr); sys.exit(2)
    runpy.run_path(posixpath.abspath(sys.argv[0]), run_name='__main__')
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
