"""Sets the project up, or says what is missing. README.md, "Build it", is the quick way; docs/setting-up.md says where each thing comes from.
  python3 -I tools/setup.py --fetch --game <the game's folder>
      first loads the compiler, Microsoft's libraries and GOG's files from the second repository (tools/needed.txt has its address; how it is
      done: tools/fetch.py), then the set-up below. It ends with 1 and says what else to do if that repository is gone or a file is wrong.
  python3 -I tools/setup.py [--game <the game's folder or its SILENT HILL 4.exe>] [--other-wibo]
      checks the game's program, the compiler, wibo and the helper programs, and makes work/sh4.exe (and work/package, Konami's small programs). With these the three checks run
      (tools/match.py, tools/link/final.py, tools/link/konami.py).
      The original libraries, if a person brings them (docs/setting-up.md), are unpacked, checked and used by the two link checks; without
      them the three checks run as well, and the libraries' bytes come from the game's program.
      --other-wibo: use the wibo that lies in toolchain/wibo though it is not the file of README.md (one for another system). Without this
      a file with another checksum is never started. The choice is kept, for this one file, in work/other-wibo.
      If the PS2 prototype is there too, it makes the tables from it that the reading tools want (work/ps2, work/names2.tsv, work/typed).
  python3 -I tools/setup.py --check
      the set-up, then the three checks one after the other, and what they say in the end. The whole of it goes to work/check/.
  python3 -I tools/setup.py --ghidra
      then this: lets Ghidra read the game's program (some minutes) and writes its text and lists to work/pc. Only for reading.
Nothing in original/ or toolchain/ is changed, but that --fetch puts missing files into toolchain/, the archives in toolchain/downloads are
unpacked if they were not yet, and wibo is made executable. Nothing is unpacked or started before its checksum is right.
Exit status: 0 the three checks can run; 1 something they need is missing (the lines marked MISSING or WRONG); 2 the command was not understood.
With --check: 0 if match.py and final.py give 0 and both say that every name is defined, and defined once: that is the proof. Else 1. What konami.py
says is a measure and not the proof: how far the linker's own work agrees with Konami's when nothing is put right. It gives 1 as long as that file is not
the game's in every byte, as today, and that changes nothing here; only when it could not make its link at all (2) this ends with 1 too.
For the other tools: need('work/ps2/refs.tsv', ...) makes a missing file of work/ if it can, and else stops with the command that makes it;
need('toolchain') looks whether compiler and wibo are there and the right ones."""
import sys, os, re, csv, glob, shutil, hashlib, pathlib, subprocess, collections, argparse
R = pathlib.Path(__file__).resolve().parent.parent
GAME = '1f846769ebc68f953bbe29936f9475b6f9facdef19abdeb404cf71c358f26833'
PROTO = 'original/ps2-e3-prototype/SLUS_208.73'; LISTING = 'original/ps2-e3-prototype/dwarf2cpp'
PROTO_SUM = '53a471109cb09b448b7b885fcdfdff3bc9105ed943ce193cb4608cba48b6ee07'
MSVC = {   # Microsoft C 13.00.9466 and its linker 7.00.9466 (Visual Studio .NET 2002)
    'CL.EXE': '05be307f04d8c3a9c211b77e85a63992be4642f14b4de31c04f9bb3d7bb1d65f', 'C1.DLL': 'b4992fc795a21fd808f156f13d129ce8ccc0d6fbcbf4187f0a9db349678db989',
    'C1XX.DLL': '30c3affd786752b4a037c4b4f035b7962d1fb5a335366e093bc73d0eb02e5558', 'C2.DLL': '3755d22dd896ca0045b22b0478d6ad56185d0c98845e2aa2e1d2300460289ad0',
    'LINK.EXE': '1560d85164dfb763dd13f90f33ff9c6f1cd80f2afada03eed8d0a314593581f1', 'LIB.EXE': '8973d6e9643ea23e1815623252ee30cecc64dd1ed2071003e889ec2ca3013dca', 'MSVCR70.DLL': 'f68e4cdbc879423ea47d763a6768567f5f8063924f13a74239750c13fa8d168a',
    'mspdb70.dll': '8e8931d665acd4f3cd587a51ea608e05a0fa8d84ecdbb584cdea9cbd5ed1d70d', 'msobj10.dll': 'b5c31f9ed0e58367bcde77d118e8d97acde3a46c5287f59672448156aae560df'}
MSVC_ARCHIVE = '9b995af7ff4b31f7d8cc91194f54e21a0a07ff6be360a94e9aa3686649b3f072'   # msvc7.0.tar.gz
WIBO = '2fc6f818520bc722cddac353c4b5d4c6fa6d5650417299fed2def3831e05ed89'   # wibo-macos 1.3.0
sha = lambda p: hashlib.sha256(pathlib.Path(p).read_bytes()).hexdigest()
def tool(*a): return lambda: subprocess.run([sys.executable, '-I', *map(str, a)], cwd=R, check=True, stdout=subprocess.DEVNULL)

# programs that are not part of the project
def llvm_mc():
    """llvm-mc, for the prototype's PS2 instructions; Apple's tools do not have it."""
    p = shutil.which('llvm-mc') or next(iter(sorted(glob.glob('/opt/homebrew/opt/llvm*/bin/llvm-mc') + glob.glob('/usr/local/opt/llvm*/bin/llvm-mc'))), None)
    if not p: raise SystemExit('llvm-mc is not there: it comes with LLVM (brew install llvm)')
    return p
def ghidra():
    """-> (analyzeHeadless, environment). GHIDRA_HOME and JAVA_HOME come first, then Homebrew's places."""
    homes = [os.environ['GHIDRA_HOME']] if os.environ.get('GHIDRA_HOME') else ['/opt/homebrew/opt/ghidra/libexec', '/usr/local/opt/ghidra/libexec']
    p = shutil.which('analyzeHeadless') or next((q for h in homes if (q := h + '/support/analyzeHeadless') and os.path.exists(q)), None)
    if not p: raise SystemExit('Ghidra is not there: brew install ghidra, or set GHIDRA_HOME to its folder')
    env = dict(os.environ); env.setdefault('MAXMEM', '4G')
    java = [j for b in ('/opt/homebrew', '/usr/local') for j in glob.glob(b + '/opt/openjdk@2[15]/libexec/openjdk.jdk/Contents/Home')]
    if 'JAVA_HOME' not in env and java: env['JAVA_HOME'] = sorted(java)[-1]
    return p, env

# files of work/ and what makes them
def symbols():
    with open(R / 'work/ps2/elf-symbols.txt', 'w') as f: subprocess.run([sys.executable, '-I', 'tools/ps2_elfsyms.py'], cwd=R, check=True, stdout=f)
def names_table():
    """work/names2.tsv: every function of ours with a // PC line, and its twin in the prototype (the same name in the same source file)."""
    twins = collections.defaultdict(list)
    for r in csv.DictReader(open(R / 'work/ps2/functions.tsv'), delimiter='\t', quoting=3): twins[r['name']].append(r)
    rows = {}
    for f in sorted([*(R / 'src').rglob('*.c'), *(R / 'src').rglob('*.cpp')]):
        rel = str(f.relative_to(R / 'src'))
        for a, n in re.findall(r'//\s*PC(?:-EDITED)? 0x([0-9a-fA-F]+)[^\n]*\n[^\n(]*?([\w:~]+)\s*\(', f.read_text(errors='replace')):
            q = twins.get(n, []); same = [r for r in q if r['file'].replace('\\', '/').lower().endswith('/' + rel.lower())]; q = same or (q if len(q) == 1 else [])
            row = [a.lower().zfill(8), n, q[0]['file'] if q else '', f'the // PC line in src/{rel}', '1.00', f"{int(q[0]['address'], 16):08x}" if q else '0']
            if row[0] not in rows or (q and rows[row[0]][5] == '0'): rows[row[0]] = row   # merged functions share an address: one of them stands for all
    with open(R / 'work/names2.tsv', 'w') as f:
        f.write('pc_address\tname\tfile\twhy\tscore\tps2_address\n'); f.writelines('\t'.join(rows[a]) + '\n' for a in sorted(rows))
def sizes():
    """{address: bytes} of the game's functions: Ghidra's list if it is there; else from one // PC line to the next, without the padding."""
    p = R / 'work/pc/functions.tsv'
    if p.exists(): return {int(r['address'], 16): int(r['size']) for r in csv.DictReader(open(p), delimiter='\t', quoting=3)}
    need('work/sh4.exe'); exe = (R / 'work/sh4.exe').read_bytes(); S = {0x575de0}
    for f in [*(R / 'src').rglob('*.c'), *(R / 'src').rglob('*.cpp')]: S |= {int(a, 16) for a in re.findall(r'//\s*PC(?:-EDITED|T)? (0x[0-9a-fA-F]+)', f.read_text(errors='replace'))}
    S = sorted(a for a in S if 0x401000 <= a <= 0x575de0)
    return {a: len(exe[a - 0x401000 + 512:b - 0x401000 + 512].rstrip(b'\x90\xcc')) for a, b in zip(S, S[1:])}
GH = 'python3 -I tools/setup.py --ghidra'
MAKE = {   # file: (what it is made from, how)
    'work/ps2/functions.tsv': ([PROTO], tool('tools/ps2_symbols.py', PROTO, 'work/ps2/functions.tsv')),
    'work/ps2/elf-symbols.txt': ([PROTO], symbols),
    'work/ps2/refs.tsv': ([PROTO, 'work/ps2/functions.tsv'], tool('tools/ps2_refs.py', PROTO, 'work/ps2/functions.tsv', 'work/ps2/refs.tsv')),
    'work/names2.tsv': (['work/ps2/functions.tsv'], names_table),
    'work/typed/ps2_types.json': ([PROTO], tool('tools/ps2_types.py')),
    'work/typed/ps2-access.tsv': ([PROTO, 'work/ps2/functions.tsv'], tool('tools/ps2_access.py')),
    'work/sh4.exe': ([], lambda: game(None)),
}
SAY = {'work/pc/': GH, 'work/ghidra': GH, 'work/symbols.tsv': 'python3 -I tools/match.py   (without file names; it writes this list)', 'work/noplace.tsv': 'python3 -I tools/match.py   (without file names)',
       'work/named/': 'the steps in docs/tools.md, "How the names were found"', 'work/names.tsv': 'the steps in docs/tools.md, "How the names were found"',
       'work/typed': 'tools/typed_text.sh (see docs/tools.md)', 'work/auto': 'python3 -I tools/automatch.py --ghidra and the steps in its first comment',
       'original/ps2-e3-prototype': 'docs/setting-up.md says where the PS2 prototype comes from', 'toolchain/': 'README.md, "Build it", says where the compiler comes from; python3 -I tools/setup.py says what is missing',
       'work/link': 'python3 -I tools/link/build.py   (or tools/link/ready.py, for a folder of your own)'}
def stop(what, status):
    print(what, file=sys.stderr); raise SystemExit(status)
def need(*files, status=1):
    """status: the exit status if something is missing (2 for tools whose 1 means: made, but different)"""
    for f in files:
        p = R / f
        if f == 'toolchain':
            for state, what in (compiler(), wibo_file()):
                if state != 'ok': stop(f'{state}: {what}. README.md, "Build it", says where it comes from; python3 -I tools/setup.py checks all of it.', status)
            continue
        if f == 'work/sh4.exe':
            if not p.exists() or sha(p) != GAME:
                state, what = game(None)
                if state == 'made': print(f'(making {f})', file=sys.stderr)
                if state not in ('ok', 'made'): stop(f'{state}: {what}. python3 -I tools/setup.py --game "<the folder with SILENT HILL 4.exe>" sets it up (README.md, "Build it").', status)
            continue
        if f == PROTO and p.exists() and sha(p) != PROTO_SUM: stop(f'{f} is another file than the one docs/setting-up.md names (SHA-256 {sha(p)}, wanted {PROTO_SUM}).', status)
        if p.exists(): continue
        if f in MAKE:
            need(*MAKE[f][0], status=status); p.parent.mkdir(parents=True, exist_ok=True); print(f'(making {f})', file=sys.stderr); MAKE[f][1]()
            if p.exists(): continue
        stop(f'{f} is not there. ' + next((f'What makes it: {s}' if 'README' not in s else s for k, s in SAY.items() if f.startswith(k)), 'python3 -I tools/setup.py says what is missing.'), status)

PACKAGE = 'checkdx.dll', 'CheckSpec.dll', 'sh4check.exe', 'SH4Config.exe', 'drc.dll'
def small_programs(where):
    """Konami's five small programs beside the game, for package/tools/check.py: it finds them in original/gog-v7, or in work/package, where they are copied from the folder given"""
    to = R / 'work/package'; d = pathlib.Path(where).expanduser() if where else None; d = d.parent if d and d.is_file() else d; new = 0
    for n in PACKAGE if d and d.is_dir() else ():
        if (d / n).is_file() and not ((to / n).exists() and sha(to / n) == sha(d / n)): to.mkdir(parents=True, exist_ok=True); shutil.copyfile(d / n, to / n); new += 1
    gone = [n for n in PACKAGE if not (R / 'original/gog-v7' / n).is_file() and not (to / n).is_file()]
    if gone: return 'not here', f"for package/tools/check.py, Konami's small programs beside the game: {', '.join(gone)}; give the game's folder with --game"
    sys.path.append(str(R / 'tools/link')); import libs as LB; Rt = LB.roots(); lacks = []          # the same folders that check.py asks for
    if LB.VS not in Rt or not all((Rt[LB.VS] / 'Vc7' / d).is_dir() for d in ('lib', 'include', 'atlmfc/lib', 'atlmfc/include', 'PlatformSDK/lib', 'PlatformSDK/Include')): lacks.append('the libraries and headers of Visual Studio .NET 2002, those of ATL and MFC too (all five programs)')
    if LB.DX not in Rt: lacks.append('the DirectX 8.1 SDK (all five programs)')
    if not (R / 'toolchain/msvc7.1/Bin').is_dir() or not (R / 'toolchain/downloads/msvc710/Vc7/lib').is_dir(): lacks.append('Visual Studio .NET 2003 (drc.dll only)')
    if lacks: return 'not here', 'for package/tools/check.py: ' + '; '.join(lacks) + '. python3 -I tools/setup.py --fetch brings them'
    return 'made' if new else 'ok', "Konami's small programs beside the game, for package/tools/check.py" + (', copied to work/package' if new else '')

def game(where):
    """work/sh4.exe, from the folder given, from original/, or from where it already is"""
    to = R / 'work/sh4.exe'
    if where: c = [pathlib.Path(where).expanduser()]; c = [x / 'SILENT HILL 4.exe' if x.is_dir() else x for x in c]
    else: c = [to, *sorted((R / 'original').rglob('SILENT HILL 4.exe'))] if (R / 'original').exists() else [to]
    c = [x for x in c if x.is_file()]
    if not c and where: return 'MISSING', f'no "SILENT HILL 4.exe" at {where}: give the folder that holds it, or the file itself'
    if not c: return 'MISSING', "the game's program: give its folder with --game, or put it into original/"
    x = next((x for x in c if sha(x) == GAME), None)
    if not x: return 'WRONG', f'{c[0]}: not the program this project is about; only that of the GOG version "1.0 GOG v7 (87116)" fits. SHA-256 {sha(c[0])}, wanted {GAME}'
    if x != to: to.parent.mkdir(exist_ok=True); shutil.copyfile(x, to); return 'made', f'work/sh4.exe, a copy of {x}'
    return 'ok', "work/sh4.exe, the game's program"

def compiler():
    d = R / 'toolchain/msvc7.0'; t = R / 'toolchain/downloads/msvc7.0.tar.gz'
    if not (d / 'Bin').exists() and t.exists():
        import tarfile
        if sha(t) != MSVC_ARCHIVE: return 'WRONG', f'{t.relative_to(R)}: another file than the one in docs/setting-up.md, or not all of it; it was not unpacked. Download it again. SHA-256 {sha(t)}, wanted {MSVC_ARCHIVE}'
        with tarfile.open(t) as z:
            if any(m.name.startswith('/') or '..' in m.name.split('/') for m in z): return 'WRONG', f'{t}: has paths that lead out of the folder'
            d.mkdir(parents=True, exist_ok=True); z.extractall(d)
    if not (d / 'Bin').exists(): return 'MISSING', "the compiler: toolchain/msvc7.0/Bin (or its archive, toolchain/downloads/msvc7.0.tar.gz); python3 -I tools/setup.py --fetch brings it"
    again = '. Delete the folder toolchain/msvc7.0 and run python3 -I tools/setup.py: it unpacks the archive in toolchain/downloads again'
    have = {p.name.lower(): p for p in (d / 'Bin').iterdir()}
    bad = [n for n, s in MSVC.items() if n.lower() not in have or sha(have[n.lower()]) != s]
    if bad: return 'WRONG', 'toolchain/msvc7.0/Bin: missing or another version: ' + ', '.join(bad) + again
    if not (d / 'Include').is_dir() or not any(p.name.lower() == 'd3dx8.h' for p in (d / 'Include').iterdir()): return 'WRONG', 'toolchain/msvc7.0/Include has no d3dx8.h: not all of the compiler is there' + again
    return 'ok', "toolchain/msvc7.0, the compiler and the linker Konami used, Microsoft's"

OTHER = R / 'work/other-wibo'   # the checksum of a wibo that the person allowed with --other-wibo
def wibo_file():   # is it the right file? It is not started here, and made executable only if it is
    p = R / 'toolchain/wibo/wibo'
    if not p.is_file(): return 'MISSING', 'wibo, which runs the compiler: toolchain/wibo/wibo. Download the file wibo-macos of release 1.3.0 from github.com/decompals/wibo/releases to that place (README.md, "Build it", has the line)'
    s = sha(p)
    if s != WIBO and not (OTHER.exists() and OTHER.read_text().strip() == s):
        return 'WRONG', f'toolchain/wibo/wibo: another file than the one in README.md (wibo-macos 1.3.0), so it was not started. Download it again; or, if it is a wibo for another system and you trust it: python3 -I tools/setup.py --other-wibo. SHA-256 {s}, wanted {WIBO}'
    if not os.access(p, os.X_OK): p.chmod(p.stat().st_mode | 0o755)
    return 'ok', 'toolchain/wibo/wibo'

def wibo():
    state, what = wibo_file(); p = R / 'toolchain/wibo/wibo'
    if state != 'ok': return state, what
    try: v = subprocess.run([p, '--version'], capture_output=True, text=True, errors='replace', timeout=60).stdout.strip()
    except (OSError, subprocess.TimeoutExpired) as e: return 'WRONG', f'toolchain/wibo/wibo does not start here ({e}). On Apple\'s chip it needs Rosetta: softwareupdate --install-rosetta'
    return 'ok', f'{what}, {v or "no version told"}' + ('' if sha(p) == WIBO else ' (not the file the project was made with, wibo-macos 1.3.0: untested)')

def works():   # one small file through the compiler: does it all run on this machine?
    import tempfile
    (R / 'work').mkdir(exist_ok=True)
    with tempfile.TemporaryDirectory(dir=R / 'work', prefix='setup-') as d:
        (pathlib.Path(d) / 'a.c').write_text('int f(int a) { return a + 1; }\n'); cl = next(p for p in (R / 'toolchain/msvc7.0/Bin').iterdir() if p.name.lower() == 'cl.exe')
        o = subprocess.run([R / 'toolchain/wibo/wibo', cl, '/nologo', '/c', '/O2', '/GS', 'a.c', '/Foa.obj'], cwd=d, capture_output=True, text=True, errors='replace')
        p = pathlib.Path(d) / 'a.obj'
        if not p.exists() or bytes.fromhex('8b44240440c3') not in p.read_bytes(): return 'WRONG', 'the compiler does not run: ' + ((o.stdout + o.stderr).strip()[-300:] or f'it ended with {o.returncode} and said nothing')
    return 'ok', 'the compiler runs'

def main():
    ap = argparse.ArgumentParser(usage='python3 -I tools/setup.py [--fetch] [--game FOLDER] [--other-wibo] [--check] [--ghidra]', description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter, allow_abbrev=False)
    ap.add_argument('--game', metavar='FOLDER', help='the folder that holds SILENT HILL 4.exe, or that file'); [ap.add_argument(x, action='store_true') for x in ('--fetch', '--other-wibo', '--check', '--ghidra')]
    a = ap.parse_args(); ok = True
    if a.game is not None and not a.game.strip(): ap.error('--game wants the folder that holds SILENT HILL 4.exe, and got an empty text')
    def line(state, what): print(f'{state:8} {what}'); return state in ('ok', 'made')
    if a.fetch:
        sys.path.append(str(R / 'tools')); from fetch import fetch
        print('Loading from the second repository (tools/needed.txt) ...', flush=True); say, there = fetch()
        for l in say: line(*l)
        if not there: sys.exit(1)
    if a.other_wibo and (R / 'toolchain/wibo/wibo').is_file(): OTHER.parent.mkdir(exist_ok=True); OTHER.write_text(sha(R / 'toolchain/wibo/wibo') + '\n')
    for f in (lambda: game(a.game), compiler, wibo): ok &= line(*f())
    if ok: ok &= line(*works())
    ok &= line('ok' if shutil.which('rsync') else 'MISSING', 'rsync, with which the link tools copy the sources')
    if ok:
        print('\nThe original libraries (docs/libraries.md), not needed for the checks; with all of them library code comes from Microsoft\'s files, not from the game:', flush=True)
        subprocess.run([sys.executable, '-I', str(R / 'tools/link/libs.py'), '--short'], cwd=R)
    print('\nFor the package\'s small programs (package/README.md), not needed for the checks:', flush=True); line(*small_programs(a.game))
    print('\nFor reading and for work on functions, not needed for the checks:', flush=True)
    dis = subprocess.run(['xcrun', '--find', 'llvm-objdump'], capture_output=True, text=True).returncode == 0 if shutil.which('xcrun') else False
    line('ok' if dis else 'not here', "xcrun llvm-objdump (Apple's command line tools: xcode-select --install), for every tool that shows instructions")
    p = R / PROTO; l = R / LISTING
    if not p.exists(): line('not here', f'the PS2 prototype: {PROTO}')
    elif sha(p) != PROTO_SUM: line('wrong', f'{PROTO} has another checksum than the one used')
    else:
        line('ok', PROTO)
        for f in [f for f in MAKE if f != 'work/sh4.exe']:
            if (R / f).exists(): line('ok', f)
            else: need(f); line('made', f)
    line('ok' if l.exists() else 'not here', f'{LISTING}, the prototype\'s debug data as text')
    for what, f in (("llvm-mc, for tools/ps2_asm.py", llvm_mc), ("Ghidra, for its text of the game's functions", ghidra)):
        try: f(); line('ok', what)
        except SystemExit as e: line('not here', str(e))
    line('ok' if (R / 'work/pc/functions.tsv').exists() else 'not here', f"work/pc, Ghidra's lists and text of the game's functions ({GH})")
    print('\n' + ('The three checks can run: python3 -I tools/match.py, then tools/link/final.py, then tools/link/konami.py.' if ok else 'The three checks cannot run yet: see the lines marked MISSING or WRONG above, and README.md, "Build it".'))
    if a.ghidra and ok: read_with_ghidra()
    if a.check and ok: ok = checks()
    sys.exit(not ok)

def checks():
    codes = []; named = []; D = R / 'work/check'; D.mkdir(exist_ok=True)
    for t, what in (('match', r'^(?:DIFFERENT|MISSING|DATA|HIDDEN|LOST|BUILD|NAMES|names|functions without|data:|\d+ of)'), ('link/final', r'LOST|ELSEWHERE|EQUAL|NOT PROVEN|DIFFERENT|FAILED|^BUT|^NAMES|^names|^whole file|^built'), ('link/konami', r'^names|^right apart|^merging|^the original lib|^all sections|FAILED')):
        print(f'\n--- tools/{t}.py ...', flush=True); f = D / (t.split('/')[-1] + '.txt')
        with open(f, 'w') as o: r = subprocess.run([sys.executable, '-I', str(R / f'tools/{t}.py')], cwd=R, stdout=o, stderr=subprocess.STDOUT)
        L = f.read_text(errors='replace').splitlines(); print(*[l if len(l) <= 230 else l[:230] + ' ... (cut: the whole line is in the file named below)' for l in L if re.search(what, l)][-40:], sep='\n'); print(f'exit {r.returncode}; all of it: {f.relative_to(R)}', flush=True); codes.append(r.returncode)
        if t != 'link/konami': named.append(any(re.match(r'names: nobody defines 0, defined twice 0\b', l) for l in L))
    good = codes[:2] == [0, 0] and all(named) and codes[2] in (0, 1)
    print('\n' + ('match.py and final.py found nothing wrong, and every name is defined, and defined once: that is the proof. The figure of konami.py is a measure and not the proof: '
                  'it says how far the linker\'s own choices agree with Konami\'s when nothing is put right' + ('. Today that is not in every byte.' if codes[2] else ', and today that is in every byte.') if good else
                  'NOT AS IT SHOULD BE: ' + ', '.join(f'{t}.py gives {c}' for t, c in zip(('match', 'final', 'konami'), codes)) + ('' if all(named) else '; not every name is defined, and defined once') +
                  '; wanted are 0 from the first two, and from the third 0 or 1. The lines above say what is wrong.'))
    if good: print(f'\nIT WORKED: work/link/final.exe is the game\'s file in all {(R / "work/link/final.exe").stat().st_size:,} bytes.' + (' (The exit 1 of konami.py above is expected: a measure, not the proof.)' if codes[2] else ''))
    return good

def read_with_ghidra():
    """a Ghidra project in work/ghidra, and out of it work/pc: functions.tsv, refs.tsv, strings.tsv, missed.tsv, c/<address>.c"""
    if (R / 'work/pc/functions.tsv').exists() or (R / 'work/ghidra').exists(): return print('\nwork/pc or work/ghidra is there already: nothing done. Move both away to have them made again.')
    head, env = ghidra(); P = R / 'work/pc'; P.mkdir(parents=True); (R / 'work/ghidra').mkdir()
    def run(log, *args):
        with open(P / log, 'w') as f: subprocess.run([head, str(R / 'work/ghidra'), 'sh4', *args, '-scriptPath', str(R / 'tools/ghidra'), '-max-cpu', '2'], env=env, stdout=f, stderr=subprocess.STDOUT)
        t = (P / log).read_text(errors='replace')
        if 'SCRIPT ERROR' in t or 'REPORT: ' not in t: raise SystemExit(f'Ghidra failed: see work/pc/{log}')
    print('\nGhidra reads the program (some minutes) ...', flush=True); run('ghidra-1.log', '-import', str(R / 'work/sh4.exe'), '-postScript', 'ExportAll.java', str(P))
    print('functions it missed ...', flush=True); tool('tools/missed.py')()
    run('ghidra-2.log', '-process', 'sh4.exe', '-noanalysis', '-postScript', 'AddMissed.java', str(P / 'missed.tsv'), '-postScript', 'ExportRefs.java', str(P / 'refs.tsv'), '-postScript', 'ExportAll.java', str(P))
    print(f"made     work/pc: {sum(1 for _ in open(P / 'functions.tsv')) - 1} functions, {len(list((P / 'c').iterdir()))} texts")

if __name__ == '__main__':
    try: main()
    except OSError as e: print(f'WRONG    {e.filename or "a file"}: {e.strerror or e}'); sys.exit(1)
