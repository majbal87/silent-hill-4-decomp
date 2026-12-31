"""Does tools/link/complete.py see an error? Plants errors in copies of libs/pc and of the game's sources, one kind after the other, and looks whether the tool names each one and ends with 1. src/ and libs/ are only read.
  untouched  the tree as it is: exit status 0 and no line BUT. Then the result is looked at without the tool's code and without believing its words: the file is the owner's; the table's columns add up to the file; the
               stretches of complete-from-file.tsv are its last column; every member that the tool calls ours or names only is another file than Microsoft's, and one that it calls ours is the very object that the
               compiler made (with names behind it, where the list says so); one that it calls Microsoft's is Microsoft's; the import libraries hold no record of Microsoft's; our writer of library files, given Microsoft's own members, leads each name to the same one; and with Microsoft's files alone
               (--microsoft) the same file comes out, and nothing counts as ours
  library    errors in one copy of libs/pc, all at once, each in another member: each must be named, and no other member may be. They are planted behind a matched.txt that is made for the copy first
  lists      errors in imports.tsv, each in a run of its own, and one change that is none
  tool       our object is changed after the judge has called it right: bytes, links. The comparison behind the link must see it
  game       an error in the copy of the game's sources
  names      an identifier taken out that only removed code asks for: the tool must give the name back, say so, and end with 0, the link by names included
  program    another program, another library file of Microsoft's in the place of the right ones: nothing may be made
  without    complete.py --without, with Microsoft's library files out of reach in two ways: toolchain/downloads is replaced by a folder of links that has the kits' sources and headers and no folder lib/, and the
               run goes on in a sandbox of the system in which no program, the compiler and the linker included, can read a file .lib of toolchain/ (that the sandbox holds is shown first: the run with the files makes
               nothing in it). It must end with 0, and the file, the table and each member must be those of the run with the files
  holes      the same, with errors planted in library sources, all at once: each must be named and no other. A source taken out on purpose: its member becomes a hole and nothing else changes. Our objects and the
               linker's file changed behind the judge's back. Errors in frames.tsv: the run with the files names them and says what is right, the run without them finds those that matter to it by the owner's program.
               And a tool that takes Microsoft's file all the same must be seen
  accepted   what the file does not show, because it is equal all the same: every source of a library gone and matched.txt changed so that the judge has nothing to say; a member that has a variable too much; a member in the list
               that the linker never took. And the list of the last accepted run itself: empty, and --accept with a number that has fallen
Every run is held against an accepted list of its own, <folder>/accepted.tsv, which the first run writes from the tree as it is (--accept). tools/link/accepted.tsv is not touched. A line that fewer bytes come from source follows
from nearly every planted error; such lines are counted and not listed as ALSO NAMED
Usage: python3 -I tools/link/prove_complete.py [untouched] [library] [lists] [tool] [game] [names] [program] [without] [holes] [accepted]     without a name: all, half an hour to two hours
  --work <folder>  the folder for the runs, work/pc-libs/complete-proof if nothing is said
  --tool <file>    another tool in the place of tools/link/complete.py, in the same folder: one that is being changed
Prints one line for each error: found, and in which words, or NOT FOUND. NOT PLANTED: the source has changed since, this list must follow. ALSO NAMED: a line BUT that belongs to no planted error.
Exit status: 0 every error was found and nothing else was named. 1 not so."""
import sys; sys.dont_write_bytecode = True
import re, os, shutil, subprocess, pathlib, hashlib, struct, collections
PARTS = 'untouched library lists tool game names program without holes accepted'.split(); args = sys.argv[1:]; R = pathlib.Path(__file__).resolve().parents[2]; folder = 'work/pc-libs/complete-proof'; TOOL = 'complete.py'
if '--work' in args: i = args.index('--work'); folder = args[i + 1]; del args[i:i + 2]
if '--tool' in args: i = args.index('--tool'); TOOL = pathlib.Path(args[i + 1]).name; del args[i:i + 2]
if any(a not in PARTS for a in args): sys.exit(__doc__)
WORK = R / folder; COPY = WORK / 'planted'; ACCEPTED = f'{folder}/accepted.tsv'; bad = 0; want = lambda p: p in args or not args; OWNER = (R / 'work/sh4.exe').read_bytes()
def run(*a, names=False, change='', sandbox=False, work=None):
    """change: words in Python that run in the tool's place before it starts"""
    start = [str(R / 'tools/link' / TOOL)] if not change else ['-c', f'import sys; sys.path[:0] = [{str(R / "tools/link")!r}, {str(R / "libs/tools")!r}, {str(R / "tools")!r}]; {change}; import {TOOL[:-3]} as complete\ntry: sys.exit(complete.main())\nexcept complete.Failed as e: print("NO FILE WAS MADE:", e); sys.exit(2)']
    return subprocess.run([*[SANDBOX, '-p', PROFILE] * sandbox, sys.executable, '-I', *start, '--work', work or folder, *['--accepted', ACCEPTED] * ('--accepted' not in a), *['--no-names'] * (not names), *a], cwd=R, capture_output=True, text=True, errors='replace')
SANDBOX = '/usr/bin/sandbox-exec'; PROFILE = '(version 1)(allow default)(deny file-read-data (regex #"/toolchain/.*\\.[Ll][Ii][Bb]$"))(deny file-read-data (regex #"/toolchain/downloads/[^/]*/[^/]*\\.(gz|exe|zip)$"))'          # no library file, and none of the archives in which they came
def say(ok, what, text): global bad; bad += not ok; print(('found      ' if ok else 'NOT FOUND  ') + f'{what}: {" ".join(str(text).split())[:260]}', flush=True)
def fault(text): global bad; bad += 1; print(text, flush=True)
buts = lambda r: [l[5:] for l in r.stdout.split('\n') if l.startswith('BUT  ')]
def ended(r, status, what):
    if r.returncode != status: fault(f'WRONG      {what}: the exit status is {r.returncode}, not {status}. ' + ' '.join((r.stderr or r.stdout)[-500:].split()))
def put(a, b): return lambda t: t.replace(a, b, 1) if a in t else None
def without(pattern): return lambda t: re.sub(pattern, '', t, count=1, flags=re.M | re.S)
def copy(): shutil.rmtree(COPY, ignore_errors=True); shutil.copytree(R / 'libs/pc', COPY, ignore=shutil.ignore_patterns('.git', '.DS_Store'))
def plant(what, f, how):
    p = COPY / f
    if how == 'delete' and p.exists(): p.unlink(); return True
    t = p.read_text(errors='surrogateescape') if p.exists() else None; n = how(t) if t is not None and callable(how) else None
    if n is None or n == t: fault(f'NOT PLANTED {what} in {f}: the source has changed, this list must follow'); return False
    p.write_text(n, errors='surrogateescape'); return True
def look(what, r, planted, status=1, follows='(?!)'):
    """each planted error must have its line; no line without an error"""
    L = buts(r); ended(r, status, what); fits = lambda l: any(re.search(w, l) for _, _, w in planted); fewer = [l for l in L if FEWER.match(l) and not fits(l)]
    for w, f, words in planted: a = [l for l in L if re.search(words, l)]; say(a, f'{w} ({f})', a[0] if a else 'nothing is said')
    [fault('ALSO NAMED ' + l[:250]) for l in L if not fits(l) and l not in fewer and not re.search(follows, l)]
    if fewer: print(f'           and in {len(fewer)} parts fewer bytes from source: ' + '; '.join(FEWER.match(l)[1] for l in fewer)[:300], flush=True)
FEWER = re.compile(r'fewer bytes from source: (.*?): the last accepted run had ')
def whole_gone(short):                                   # the member is let go in the copy's matched.txt, as --give-up <member>:whole does it
    p = COPY / 'matched.txt'; p.write_text(re.sub(rf'(?m)^whole\t\w+\t{re.escape(short)}\n', '', p.read_text()))
HERE = '--tree', str(COPY.relative_to(R))

LIBRARY = [      # what, file, how, the words of the line BUT. Two of the kinds of source, whole members and members that are mixed, functions and data
    ('a wrong number in a table', 'DINPUT8/dilib4.c', put('AXIS(GUID_YAxis,  lVY,  DIDOI_ASPECTVELOCITY)', 'AXIS(GUID_YAxis,  lVY,  DIDOI_ASPECTACCEL)'), r'_c_rgodfDIJoy2 .*matched before'),
    ('a wrong number in an identifier', 'UUID/objidl_i.c', put('0x0000010c', '0x0000010d'), r'_IID_IPersist .*matched before'),
    ('two names of a grammar\'s tables exchanged', 'D3DX8/asm/shadertables.inc', lambda t: t.replace('d3dxasm_sindex', '@').replace('d3dxasm_rindex', 'd3dxasm_sindex').replace('@', 'd3dxasm_rindex'), r'd3dxasm_[sr]index@.*matched before'),
    ('a wrong number in a function', 'D3DX8/zlib/infblock.cpp', put('(t & 0x1f) > 29', '(t & 0x1f) > 28'), r'inflate_blocks@.*infblock\.obj\) matched before'),
    ('a wrong letter in a text', 'D3DX8/zlib/zutil.cpp', put('"buffer error"', '"Buffer error"'), r'zutil\.obj\) matched before'),
    ('a file taken out', 'UUID/unknwn_i.c', 'delete', r'_IID_IUnknown .*matched before'),
    ('a file that does not compile', 'D3DX8/text/cd3dxtext.cpp', lambda t: t + '\nthis is no C;\n', r'cd3dxtext\.cpp does not compile|cd3dxtext\.obj\) matched before'),
    ('a member taken out of the list of the kit\'s sources', 'LIBCMT/from-kit.tsv', without(r'^member\tstrncpy\.obj\t[^\n]*\n'), r'_strncpy|LIBCMT strncpy\.obj'),
    ('a member that gets the source of another', 'LIBCMT/from-kit.tsv', lambda t: re.sub(r'^(member\tsplitpat\.obj\t)[^\t]*', r'\1access.c', t, flags=re.M), r'splitpat\.obj'),
]
WORK.mkdir(parents=True, exist_ok=True); r = run('--accept', '--fewer', names=True); ended(r, 0, 'the untouched tree, --accept'); say((R / ACCEPTED).exists() and re.search(r'accepted\.tsv: written, [\d,]+ bytes from source', r.stdout), 'the list of the accepted run, for this proof', next((l for l in r.stdout.split('\n') if ': written, ' in l), r.stdout[-300:]))
if want('untouched'):
    r = run(names=True); ended(r, 0, 'the untouched tree'); L = buts(r); say(not L and r.returncode == 0 and 'EQUAL in every byte.' in r.stdout, 'nothing, in the untouched tree', next((l for l in r.stdout.split('\n') if l.startswith('From source')), r.stderr[-300:])); [fault('ALSO NAMED ' + l[:250]) for l in L]
    out = (WORK / 'final.exe').read_bytes(); say(out == OWNER, 'the file is the owner\'s', hashlib.sha1(out).hexdigest())
    T = [l.split('\t') for l in (WORK / 'complete-from-file.tsv').read_text().split('\n')[1:] if l]; m = re.search(r'^in all +([\d,]+)((?: +[\d,]+)+)$', r.stdout, re.M); N = [int(x.replace(',', '')) for x in m[2].split()] if m else []; total = sum(int(q[1]) for q in T)
    say(m and int(m[1].replace(',', '')) == len(OWNER) == sum(N) and N[8] == total and N[9] == 0, 'the table adds up, and its column `the file` is the list of stretches', f'{N} make {sum(N)}; the list has {total} bytes in {len(T)} stretches')
    def members(p):                                       # a small reader of library files of its own
        b = p.read_bytes(); at = 8; long = b''
        while at + 60 <= len(b):
            h = b[at:at + 60]; n = h[:16].decode('latin1').rstrip(); size = int(h[48:58]); d = b[at + 60:at + 60 + size]; at += 60 + size + (size & 1)
            if n == '//': long = d
            elif n != '/': yield (re.split(rb'[\0\n]', long[int(n[1:]):], 1)[0].decode('latin1') if n[0] == '/' else n).rstrip('/'), d
    sys.path[:0] = [str(R / 'tools/link'), str(R / 'tools')]; import libs as LB; kit = {n: p for n, p in ((f, LB.member(LB.roots()[LB.FILES[f][0]] / LB.FILES[f][1], f)) for f in LB.FILES)}          # only where Microsoft's files lie
    file_of = {'LIBCMT': 'libcmt.lib', 'D3DX8': 'd3dx8.lib', 'DINPUT8': 'dinput8.lib', 'DXGUID': 'dxguid.lib', 'STRMIIDS': 'strmiids.lib', 'UUID': 'uuid.lib'}; short = lambda n: n.replace('\\', '/').split('/')[-1]; wrong = []; c = collections.Counter()
    names = {tuple(l.split('\t')[:2]) for l in (WORK / 'complete-removed-names.tsv').read_text().split('\n')[1:] if l}
    theirs = {l: collections.defaultdict(set) for l in file_of}; mine = {l: collections.defaultdict(list) for l in file_of}
    for l, f in file_of.items(): [theirs[l][short(n)].add(d) for n, d in members(kit[f])]; [mine[l][short(n)].append(d) for n, d in members(WORK / 'lib' / f)]
    for q in (l.split('\t') for l in (WORK / 'complete-members.tsv').read_text().split('\n')[1:] if l):
        l, short_, whose, source = q[:4]; d = mine[l][short_]; c[whose] += 1
        if len(d) != 1: wrong.append(f'{short_} stands in our file {len(d)} times'); continue
        if whose == 'Microsoft' and d[0] not in theirs[l][short_]: wrong.append(f'{short_} is said to be Microsoft\'s and is not')
        if whose in ('ours', 'names') and d[0] in theirs[l][short_]: wrong.append(f'{short_} is said to be ours and is Microsoft\'s object')
        if whose == 'ours':
            o = WORK / 'judge' / l / (f'{source.split(": ")[0]}-{source.split("/")[-1].split(": ")[-1]}.obj' if ': ' in source else source.split('/')[-1] + '.obj'); b = o.read_bytes() if o.exists() else b''
            if not b or ((l, short_) not in names and b != d[0]) or ((l, short_) in names and b[20 + 40 * struct.unpack_from('<H', b, 2)[0]:struct.unpack_from('<I', b, 8)[0]] not in d[0]): wrong.append(f'{short_} is not the object that the compiler made from {source}')
    say(not wrong and c, 'each member is whose the tool says', f'{dict(c)}' + (f'. NOT SO: {wrong[:4]}' if wrong else ''))
    old = {d for f in kit for n, d in members(kit[f]) if d[:4] == b'\0\0\xff\xff'}; new = [d for f in (WORK / 'lib').glob('*.lib') for n, d in members(f) if d[:4] == b'\0\0\xff\xff']; say(len(new) > 100 and not old & set(new), 'the import libraries are ours', f'{len(new)} functions, none of the records is Microsoft\'s')
    import ourlibs; again = WORK / 'again.lib'; off = []; k = 0
    for f in kit:                                         # the writer of library files: Microsoft's own, written again, must lead every name to the same member. (oldnames.lib has records of another kind, and nothing of it is used)
        if f == 'oldnames.lib': continue
        L = list(members(kit[f])); again.write_bytes(ourlibs.archive(L)); a, b = LB.Archive(f, kit[f]), LB.Archive(f, again); x, y = ({o: i for i, o in enumerate(A.names)} for A in (a, b)); A, B = {n: x[o] for n, o in a.dir.items()}, {n: y[o] for n, o in b.dir.items()}; k += len(A); off += [n for n in {*A, *B} if A.get(n) != B.get(n)] + [f] * (list(members(again)) != L)
    again.unlink(); say(k > 10000 and not off, 'Microsoft\'s library files written again by our writer lead each name to the same member', f'{k} names in {len(kit) - 1} files' + (f'. NOT SO: {off[:4]}' if off else ''))
    r = run('--microsoft'); m = re.search(r'^in all +[\d,]+((?: +[\d,]+)+)$', r.stdout, re.M); N = [int(x.replace(',', '')) for x in m[1].split()] if m else []; ended(r, 0, '--microsoft'); say(N and not any(N[1:4] + N[5:6]) and (WORK / 'final.exe').read_bytes() == OWNER, 'with Microsoft\'s files alone nothing counts as ours', N)
def matched():
    """a matched.txt for the copy as it is"""
    code = f'''import sys, pathlib, collections; sys.dont_write_bytecode = True; sys.path[:0] = [{str(R / "libs/tools")!r}]; import judge_pc as J; J.OUT = pathlib.Path({str(WORK / "judge")!r}); t = pathlib.Path({str(COPY)!r}); (t / 'matched.txt').write_text(''); j = J.Judge(t); j.run(list(J.LIBRARIES)); c = collections.Counter()
for r in j.rows:
    if r[3] == 'MATCH' and r[9] != 'left out': c[r[0], r[1], r[4], r[5]] += r[7]
(t / 'matched.txt').write_text(''.join('\\t'.join((*k, str(n))) + '\\n' for k, n in sorted(c.items()))); print(len(c))'''
    p = subprocess.run([sys.executable, '-I', '-c', code], cwd=R, capture_output=True, text=True); say(p.returncode == 0 and int(p.stdout or 0) > 1000, 'the list of what matches in the copy', p.stdout + p.stderr[-300:])
if want('library'):
    copy(); matched(); done = [(w, f, words) for w, f, how, words in LIBRARY if plant(w, f, how)]; look('library', run(*HERE), done); shutil.rmtree(COPY)
if want('lists'):
    for w, how, words, status in (('a wrong number of a function', put('CreateFileA\t74\t', 'CreateFileA\t75\t'), r'import tables have CreateFileA of KERNEL32\.dll with the number 75|other bytes', 1),
                                  ('a DLL with another name', lambda t: t.replace('WINMM.dll', 'WINMN.dll'), r'WINM[MN]\.dll|WINM[MN]|address table|other bytes', 1),
                                  ('two lines exchanged, which changes nothing', lambda t: re.sub(r'^(kernel32\.lib\t[^\n]*\n)(kernel32\.lib\t[^\n]*\n)', r'\2\1', t, count=1, flags=re.M), '', 0)):
        copy()
        if plant(w, 'imports.tsv', how):
            r = run(*HERE); L = buts(r); ended(r, status, w); a = [l for l in L if words and re.search(words, l)]; say(a if status else not L, f'{w} (imports.tsv)', (a[0] + (f' ... and {len(L) - 1} more' if len(L) > 1 else '') if a else 'nothing is said' if not L else L[0]))
    for w, how in (('a function of a DLL taken out', without(r'^kernel32\.lib\tKERNEL32\.dll\tCloseHandle\t[^\n]*\n')), ('a function that only removed code asks for taken out', without(r'^gdi32\.lib\tGDI32\.dll\tCreateFontA\t[^\n]*\n')), ('a name that does not fit', put('CreateFileA\t74\t_CreateFileA@28', 'CreateFileB\t74\t_CreateFileA@28')), ('a function twice', lambda t: t + 'kernel32.lib\tKERNEL32.dll\tCreateFileA\t74\t_CreateFileA@28\n')):
        copy()
        if plant(w, 'imports.tsv', how): r = run(*HERE); m = re.search(r'NO FILE WAS MADE[^\n]*', r.stdout); say(m and r.returncode == 2, f'{w} (imports.tsv)', m[0] if m else r.stdout[-300:])
    shutil.rmtree(COPY)
if want('tool'):
    look('--spoil', run('--spoil', '_strncpy', '--spoil', '_c_dfDIMouse2', '--spoil', '?BltCopy@CD3DXBlt@@IAEJXZ'), [('a byte of a function of the runtime', '_strncpy', r'libcmt\.lib/strncpy\.obj.*_strncpy'), ('a byte of a table', '_c_dfDIMouse2', r'dinput8\.lib/dilib5\.obj'),
        ('a byte of a function in a member that is ours in part', 'BltCopy', r'd3dx8\.lib/cd3dxblt\.obj.*BltCopy')], follows=r'^final\.py: \d+ pieces or more stand elsewhere|^other bytes than')
    look('--misdirect', run('--misdirect', '_malloc', '--misdirect', '?BltCopy@CD3DXBlt@@IAEJXZ'), [('a link that leads to another function', '_malloc', r'^other bytes than .*_?malloc'), ('the same in a member that is ours in part', 'BltCopy', r'^other bytes than .*BltCopy')], follows=r'did not go into the link as an object.*has no place|floor|EH_prolog')
if want('game'):
    r = run(); f = WORK / 'frozen/src/pc/md5.cpp'; t = f.read_text(); n = t.replace('0xd76aa478', '0xd76aa479', 1)
    if n == t: fault('NOT PLANTED a wrong number in src/pc/md5.cpp: the source has changed, this list must follow')
    else: f.write_text(n); r = run('--keep'); f.write_text(t); look('game', r, [('a wrong number in a file of the game', 'src/pc/md5.cpp', r'md5\.cpp')], follows=r'^final\.py: (BUT|\d+ pieces)|^other bytes than')
if want('names'):
    copy(); f = 'STRMIIDS/strmiids.c'; whole_gone('strmiids.obj')
    if plant('an identifier', f, without(r'^DEFINE_GUID\(IID_IVideoWindow,[^\n]*\n')):
        r = run(*HERE, names=True); ended(r, 0, 'names'); T = (WORK / 'complete-removed-names.tsv').read_text(); a = 'STRMIIDS\tstrmiids.obj\tgives\t_IID_IVideoWindow' in T; say(a and not buts(r), f'an identifier that only removed code asks for is given back ({f})', 'STRMIIDS strmiids.obj gives _IID_IVideoWindow, no line BUT' if a else 'the list does not have it')
    copy()
    if plant('an identifier of the program', f, without(r'^DEFINE_GUID\(IID_IGraphBuilder,[^\n]*\n')) and plant('two headers exchanged', 'DXGUID/dxguid.cpp', put('#include <dinput.h>\n#include <dsound.h>', '#include <dsound.h>\n#include <dinput.h>')):
        r = run(*HERE); T = (WORK / 'complete-members.tsv').read_text(); l = next((l for l in T.split('\n') if '\tstrmiids.obj\t' in l), ''); say(l.split('\t')[2:3] == ['mixed'] and l.split('\t')[5] == '16', f'an identifier of the program that is missing counts as Microsoft\'s ({f})', l)
        l = next((l for l in r.stdout.split('\n') if l.startswith('NOTE') and 'dxguid' in l), ''); say('another order' in l and 'dxguid.obj\tmixed' in T, 'pieces that are right and stand in another order (DXGUID/dxguid.cpp)', l or 'nothing is said')
    shutil.rmtree(COPY)
if want('program'):
    p = WORK / 'planted.exe'; d = bytearray(OWNER); d[0x180000] ^= 1; p.write_bytes(d); r = run(change=f'import pathlib, judge_pc; judge_pc.PROGRAM = pathlib.Path({str(p)!r})'); p.unlink(); m = re.search(r'not the program this work is made from', r.stdout + r.stderr); say(m and r.returncode == 2, 'another program', (m[0] if m else (r.stdout + r.stderr)[-300:]) + f' (exit status {r.returncode})')
    r = run(change='import libs; f = libs.FILES["d3dx8.lib"]; libs.FILES["d3dx8.lib"] = (*f[:3], "0" * 64, f[4])'); m = re.search(r'NO FILE WAS MADE[^\n]*', r.stdout); say(m and r.returncode == 2, 'another library file', (m[0] if m else (r.stdout + r.stderr)[-300:]) + f' (exit status {r.returncode})')
AWAY = WORK / 'downloads'; WITHOUT = f'{folder}/without'; W = R / WITHOUT
def out_of_reach():
    """a folder in the place of toolchain/downloads: links to the kits' sources and headers, and to nothing else. -> the words that make libs.py look there"""
    sys.path[:0] = [str(R / 'tools/link'), str(R / 'tools')]; import libs as LB; roots = LB.roots(); shutil.rmtree(AWAY, ignore_errors=True)
    for a, b in ((roots[LB.VS] / 'Vc7', AWAY / 'msvc700/kit/Vc7'), (roots[LB.DX], AWAY / 'dx81sdk')):
        for d in (('include', 'crt/src', 'PlatformSDK/Include', 'atlmfc/include') if b.name == 'Vc7' else ('include', 'samples')): (b / d).parent.mkdir(parents=True, exist_ok=True); (b / d).symlink_to(a / d)
    return f'import libs, pathlib; libs.DOWN = pathlib.Path({str(AWAY)!r})'
def table(r): return [re.sub(r'Microsoft|holes', '', re.sub(' +', ' ', l)) for l in re.findall(r'^ +bytes +the game .*?^in all [^\n]*', r.stdout, re.M | re.S)[:1] for l in l.split('\n')]
def row_of(short): return next((l.split('\t') for l in (W / 'complete-members.tsv').read_text().split('\n') if f'\t{short}\t' in l), [''] * 6)
if want('without') or want('holes'):
    boxed = os.path.exists(SANDBOX); far = out_of_reach()
    if not boxed: fault(f'NOT SO     {SANDBOX} is not here, so only the folder of links keeps the library files away')
if want('without'):
    copy(); p = run(*HERE, sandbox=boxed); say(p.returncode == 2 and 'NO FILE WAS MADE' in p.stdout and '.lib' in p.stdout, 'the sandbox: the run with the files makes nothing in it', (p.stdout.strip().split('\n') or [''])[-1])
    a = run(*HERE, names=True); r = run(*HERE, '--without', '--beside', folder, names=True, change=far, sandbox=boxed, work=WITHOUT); ended(a, 0, 'the run with the files'); ended(r, 0, '--without'); L = buts(r); out = (W / 'final.exe').read_bytes() if (W / 'final.exe').exists() else b''
    say(not L and out == OWNER and 'EQUAL in every byte.' in r.stdout, '--without, the library files out of reach: the file is the owner\'s, no line BUT', next((l for l in r.stdout.split('\n') if l.startswith('Holes')), r.stdout[-300:])); [fault('ALSO NAMED ' + l[:250]) for l in L]
    say(table(a) and table(a) == table(r), 'the table is that of the run with the files, number for number', (table(r) or [''])[-1])
    x, y = ([q.split('\t')[:2] + [q.split('\t')[2].replace('Microsoft', 'holes')] + q.split('\t')[3:6] for q in (D / 'complete-members.tsv').read_text().split('\n')[1:] if q] for D in (WORK, W)); say(x == y and len(x) > 250, 'each member is whose it is with the files, with as many bytes', f'{len(y)} members')
    x, y = (next((l for l in q.stdout.split('\n') if l.startswith('The link by names')), '') for q in (a, r)); say(x and x == y and 'nobody defines: 0' in x and (W / 'complete-removed-names.tsv').read_text() == (WORK / 'complete-removed-names.tsv').read_text(), 'the link by names takes as many members, and the same names are given back', y)
    l = next((l for l in r.stdout.split('\n') if 'library files: none' in l), ''); T = [q.split('\t') for q in (W / 'complete-opened.tsv').read_text().split('\n')[1:] if q]; say(l and len(T) > 500 and not any(q[1].startswith('toolchain/') and q[1].lower().endswith(('.lib', '.obj')) for q in T), 'it says which files it opened, and no library file is among them', l)
    say('0 different. Then' in r.stdout and re.search(r'Then (\d+) holes', r.stdout), 'the holes are filled only behind the comparison', next((l for l in r.stdout.split('\n') if l.startswith('right behind')), ''))
if want('holes'):
    here = (*HERE, '--without', '--beside', folder)
    def there(*a, **k): return run(*here, *a, change=far + k.pop('more', ''), sandbox=k.pop('box', boxed), work=WITHOUT, **k)
    copy(); matched(); done = [(w, f, words) for w, f, how, words in LIBRARY if plant(w, f, how)]; look('--without, errors in library sources', there(), done)
    # a source that is not there and that nobody misses: a hole
    copy(); matched(); f = 'D3DX8/zlib/zutil.cpp'; m = COPY / 'matched.txt'
    if plant('a source', f, 'delete'):
        m.write_text(''.join(l + '\n' for l in m.read_text().split('\n') if l and '\tzutil.obj\t' not in l)); r = there(names=True); ended(r, 1, 'a source taken out'); q = row_of('zutil.obj'); say(buts(r) and all(FEWER.match(l) for l in buts(r)) and q[2] == 'holes' and q[4] == '0' and int(q[5]) > 100 and (W / 'final.exe').read_bytes() == OWNER, f'a member without a source is a hole ({f}), and only the count of the last accepted run speaks for it', '\t'.join(q) + ' ' + ' '.join(buts(r)[:1]))
    copy()
    look('--without --spoil', there('--spoil', '_strncpy', '--spoil', '?BltCopy@CD3DXBlt@@IAEJXZ'), [('a byte of a function changed behind the judge\'s back', '_strncpy', r'libcmt\.lib/strncpy\.obj.*_strncpy'), ('the same in a member that is ours in part', 'BltCopy', r'd3dx8\.lib/cd3dxblt\.obj.*BltCopy')], follows=r'^final\.py: \d+ pieces or more stand elsewhere|^other bytes than')
    # behind the link: a byte of the linker's file, once in a piece of ours and once in a hole
    more = "; import without as W, struct; old = W.Without.fill\ndef fill(s, M, res, D):\n    import coff; p = next(p for p, got in res.pieces if p.unit.rel.endswith('/strncpy.obj') and p.kind == '.text'); q = next(p for p, got in res.pieces if id(p) in s.holes and p.size > 64 and not s.holes[id(p)] & {0, 1, 2, 3}); f = D / 'out.exe'; b = bytearray(f.read_bytes()); b[res.out.off(p.addr)] ^= 1; b[res.out.off(q.addr)] = 0; f.write_bytes(b); res.out = coff.Exe(f); return old(s, M, res, D)\nW.Without.fill = fill\nimport sys"
    r = there(more=more); look('behind the link', r, [('a byte of the linker\'s file changed in a hole', 'the first big one', r'ought to be a hole behind the link and is none'), ('and one in a function of ours', 'strncpy', r'other bytes than .*strncpy')], follows=r'(?!)'); l = next((l for l in r.stdout.split('\n') if l.startswith('right behind')), ''); say(' 1 different (first in ' in l and 'strncpy' in l, 'and it is counted before the holes are filled', l)
    # the list of frames
    FRAMES = [('a link in a hole that leads to another name', lambda t: re.sub(r'(member\tD3DX8\tssefasttable\.obj.*?A=)(\S+)( .*?A=)(?!\2)(\S+)', r'\1\4\3\2', t, count=1, flags=re.S), r'frames\.tsv line \d+, ssefasttable\.obj', r'ssefasttable', 1),
              ('a link of a member of ours that leads to another name', put('1R=__cfltcvt_init 6R=__ms_p5_mp_test_fdiv', '1R=__cfltcvt_init 6R=__setdefaultprecision'), r'frames\.tsv line \d+, fpinit\.obj', r'fpinit|__fpmath', 1),
              ('a piece on another line', put('chkstk.obj\npiece\t1\t60500020', 'chkstk.obj\npiece\t1\t60300020'), r'frames\.tsv line \d+, chkstk\.obj', r'chkstk|__alloca_probe|__chkstk', 1),
              ('a name that removed code asks for taken out', lambda t: re.sub(r'^besides\t[^\n]*\t__isnan\n', '', t, flags=re.M), r'frames\.tsv.*__isnan', r'the linker takes .*ieeemisc', 1)]
    for w, how, with_, without_, status in FRAMES:
        copy()
        if plant(w, 'frames.tsv', how):
            r = run(*HERE); L = [l for l in buts(r) if re.search(with_, l)]; ended(r, 1, w); say(L, f'{w} (frames.tsv), by the library files', L[0] if L else buts(r)[:2] or r.stdout[-300:])
            r = there(); L = [l for l in buts(r) + re.findall(r'NO FILE WAS MADE[^\n]*', r.stdout) if re.search(without_, l)]; ended(r, status, w + ', --without'); say(L, f'{w} (frames.tsv), --without', L[0] if L else buts(r)[:2] or r.stdout[-300:])
    # a tool that takes a file of Microsoft's all the same: outside the sandbox, else the system would stop it
    copy(); more = f"; import without as W, shutil; first = W.Without.begin; kit = str(next(pathlib.Path({str(R / 'toolchain/downloads/msvc700')!r}).glob('**/PlatformSDK/lib/[Uu][Uu][Ii][Dd].[Ll][Ii][Bb]')))\ndef begin(s, *a): out = first(s, *a); shutil.copyfile(kit, W.pathlib.Path(s.work) / 'libs/taken.lib') if (s.work / 'libs').is_dir() else None; return out\nW.Without.begin = begin\nimport sys"
    look('Microsoft\'s file taken all the same', there(more=more, box=False), [('a library file that was opened', 'uuid.lib', r'(?i)uuid\.lib was opened, which --without must not need'), ('a copy of it in the tool\'s folder', 'taken.lib', r'(?i)taken\.lib is Microsoft\'s uuid\.lib')]); (W / 'libs/taken.lib').unlink(missing_ok=True)
if want('accepted'):
    copy(); [q.unlink() for q in (COPY / 'D3DX8').rglob('*') if q.is_file() and q.name != 'flags.txt']; m = COPY / 'matched.txt'; m.write_text(''.join(l + '\n' for l in m.read_text().split('\n') if l and not re.match(r'(whole\t)?D3DX8\t', l)))
    r = run(*HERE); look('all sources of D3DX8 gone, and matched.txt does not have them', r, [('every source of a library gone, which the judge does not see', 'D3DX8/', r'^fewer bytes from source: code of the libraries, the libraries: the last accepted run had [\d,]+, now [\d,]+')]); say('EQUAL in every byte.' in r.stdout, 'and the file is equal all the same', next((l for l in r.stdout.split('\n') if l.startswith('From source')), ''))
    copy()
    if plant('a variable too much', 'LIBCMT/floor.c', lambda t: t + '\nint planted[1000];\n'): look('a variable too much', run(*HERE), [('a variable without a value that the member does not have', 'LIBCMT/floor.c', r'^floor\.obj of LIBCMT was equal as a whole before and is not now .*ours has more: _planted \(4000\)')])
    copy()
    if plant('a member that the linker never took', 'taken.tsv', lambda t: t + 'LIBCMT\tfscanf.obj\tplanted\n'): look('a member too much', run(*HERE), [('a member that the linker never took', 'taken.tsv', r'^fscanf\.obj of LIBCMT stands in taken\.tsv, but the linker does not take it')], follows=r'^the judge: |frames\.tsv')
    f = WORK / 'planted-accepted.tsv'; here = str(f.relative_to(R)); real = (R / ACCEPTED).read_text(); more = re.sub(r'(?m)^(variables with values\tlibrary\t)(\d+)$', lambda m: m[1] + str(int(m[2]) + 100), real)
    f.write_text('# nothing\n'); look('the list', run('--accepted', here), [('the list of the last accepted run is empty', here, r'planted-accepted\.tsv is not there or empty, so nobody can say')])
    f.write_text(more); r = run('--accepted', here, '--accept', names=True); ended(r, 1, '--accept with a number that has fallen'); say(f.read_text() == more != real and 'NOTHING WAS WRITTEN' in r.stdout and any(l.startswith('fewer bytes from source: variables with values, the libraries') for l in buts(r)), '--accept takes no number down by itself', next((l for l in r.stdout.split('\n') if l.startswith('--accept')), 'nothing is said'))
    r = run('--accepted', here, '--accept', '--fewer', names=True); ended(r, 0, '--accept --fewer'); say(f.read_text() == real, '--accept --fewer writes the numbers of today', next((l for l in r.stdout.split('\n') if ': written, ' in l), 'nothing is said'))
    r = run('--accept', *HERE, '--accepted', 'tools/link/accepted.tsv', names=True); say(r.returncode == 2 and 'takes src/ and libs/ as they are' in r.stderr, '--accept writes the real list from libs/pc only', r.stderr.strip()[-200:]); f.unlink()
if want('without') or want('holes') or want('accepted'): shutil.rmtree(COPY, ignore_errors=True); shutil.rmtree(AWAY, ignore_errors=True)
print('all found' if not bad else f'{bad} FAULTS'); sys.exit(bool(bad))
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
