"""Does tools/xbox/link/complete.py see an error? Plants errors in copies of libs/xbox and xbox, one kind after the other, and looks whether the tool names each one and ends with 1. xbox/ and libs/ are only read.
  untouched  the tree as it is: exit status 0 and no line BUT. Then the result is looked at without the tool's code and without believing its words:
               the file is the owner's; the table's columns add up to the file; every stretch of complete-from-file.tsv holds the owner's bytes; and THE LINKER NEVER HAD THEM: no stretch of 16 bytes or more
               stands in any object that went into the link, nor in the program that came out of it
  library    errors in one copy of libs/xbox, all at once, each in another file: each must be named in a line BUT, and no other piece may be named
  lists      errors in the lists that touch many functions or all of them, each in a run of its own: the kernel's numbers, the list of what matched, xtlid.tsv
  game       errors in a copy of xbox/
  names      a name that two files define and a name that nothing defines: each must have its line BUT and stand in complete-names.tsv, and the tool must say that the linker makes a program of such files only by
             force. In the untouched tree it must say that there is no such name and that the linker does it by itself
  judge      what only the judge sees: a FAULT in its lists, a wrong copy of an inline function beside the right one, a call inside an assembly file that leads to the wrong function, a name of a function that
             nothing defines but a list knows. In each the file comes out equal; the exit status must be 1 all the same
  count      what is gone, although every list says that it never was there: all sources of a library, the last number of a table, most of a variable without a value; each with matched.txt (and borders.tsv)
             changed so that the judge has nothing to say. Only the count of the last accepted run can tell. And the list of that run itself: when it is empty, and that --accept does not take a number down by mistake
  tool       a piece is changed after the tool has found it right: a byte, a link. The comparison behind the link must see it
  program    another default.xbe in the place of the owner's: nothing may be made
Usage: python3 -I tools/xbox/link/prove_complete.py [untouched] [library] [lists] [game] [names] [judge] [count] [tool] [program]      without a name: all, fifteen to thirty minutes
       --tool <file>, --judge <file>: a changed complete.py or judge.py in the place of the real one, before it goes in
Prints one line for each error: found, and in which words, or NOT FOUND. NOT PLANTED: the source has changed since, this list must follow. ALSO NAMED: a line BUT that belongs to no planted error.
Exit status: 0 every error was found and nothing else was named. 1 not so."""
import sys, re, os, shutil, subprocess, pathlib, hashlib
PARTS = 'untouched library lists game names judge count tool program'.split(); WANTED = sys.argv[1:]; INSTEAD = {'--tool': '', '--judge': ''}
for o in INSTEAD:
    if o in WANTED[:-1]: i = WANTED.index(o); INSTEAD[o] = WANTED[i + 1]; del WANTED[i:i + 2]
if any(a not in PARTS for a in WANTED): sys.exit(__doc__)
R = pathlib.Path(__file__).resolve().parents[3]; LINK = R / 'work/xbox/link'; bad = 0; want = lambda p: p in WANTED or not WANTED; ORIG = (R / 'original/xbox-us/default.xbe').read_bytes()
def run(*a, names=False, **env): return subprocess.run([sys.executable, '-I', str(R / (INSTEAD['--tool'] or 'tools/xbox/link/complete.py')), *['--judge', INSTEAD['--judge']] * bool(INSTEAD['--judge']), *['--no-names'] * (not names), '-v', *a], cwd=R, env={**os.environ, **env}, capture_output=True, text=True, errors='replace')
def say(ok, what, text): global bad; bad += not ok; print(('found      ' if ok else 'NOT FOUND  ') + f'{what}: {" ".join(text.split())[:230]}', flush=True)
def put(a, b): return lambda t: t.replace(a, b, 1) if a in t else None
def last(a, b): return lambda t: b.join(t.rsplit(a, 1)) if a in t else None
def exchange(a, b): return lambda t: re.sub(rf'(?<!\w)(?:{re.escape(a)}|{re.escape(b)})(?!\w)', lambda m: b if m[0] == a else a, t) if a in t and b in t else None
def without(pattern): return lambda t: re.sub(pattern, '', t, count=1, flags=re.M | re.S)
def copy(source, name):
    C = R / 'work/xbox' / name; shutil.rmtree(C, ignore_errors=True)
    if source == 'xbox': [shutil.copytree(R / 'xbox' / d, C / d) for d in ('src', 'include')]
    else: shutil.copytree(R / 'libs/xbox', C, ignore=shutil.ignore_patterns('.git', '.DS_Store'))
    return C
class New(str): pass                                    # the text of a file that is not there yet
def plant(C, what, f, how):
    global bad
    p = C / f
    if how == 'delete' and p.exists(): p.unlink(); return True
    if isinstance(how, New): p.write_text(how); return True
    t = p.read_text(errors='surrogateescape') if p.exists() else None; n = how(t) if t is not None and callable(how) else None
    if n is None or n == t: print(f'NOT PLANTED {what} in {f}: the source has changed, this list must follow'); bad += 1; return False
    p.write_text(n, errors='surrogateescape'); return True
buts = lambda r: [l[6:] for l in r.stdout.split('\n') if l.startswith('  BUT ')]
def ended(r, status, what):
    global bad
    if r.returncode != status: bad += 1; print(f'WRONG      {what}: the exit status is {r.returncode}, not {status}. ' + ' '.join((r.stderr or r.stdout)[-400:].split()))
def look(what, r, planted, follows='(?!)'):
    """each planted error must have its line; no line without an error. follows: pieces that must be named too, because they lead to a place that an error moved"""
    global bad
    L = buts(r); ended(r, 1, what); fewer = [l for l in L if re.match(r'the (library|game) source in ', l)]; L = [l for l in L if l not in fewer]; fewer and print(f'           and in {len(fewer)} parts fewer bytes from source: ' + ', '.join(re.sub(r'the (\w+) source in (.*): the last accepted run had ([\d,]+) bytes more.*', r'\2 \3 (\1)', l) for l in fewer)[:300])
    for w, f, words in planted: a = [l for l in L if re.search(words, l)]; say(a, f'{w} ({f})', a[0] if a else 'nothing is said')
    then = [l for l in L if re.search(follows, l) and not any(re.search(words, l) for _, _, words in planted)]; then and print(f'           and {len(then)} pieces that lead to a place which one of these errors moved: ' + ', '.join(l.split()[0] for l in then)[:200])
    rest = [l for l in L if l not in then and not any(re.search(words, l) for _, _, words in planted)]; bad += len(rest); [print('ALSO NAMED ' + l[:230]) for l in rest]
def several(name, source, P, follows='(?!)'):
    C = copy(source, name); done = [(w, f, words) for w, f, how, words in P if plant(C, w, f, how)]; r = run('--tree', str(C.relative_to(R))) if source == 'libs' else run(SH4_XBOX_TREE=str(C.relative_to(R)))
    look(name, r, done, follows); shutil.rmtree(C, ignore_errors=True); return r

LIBRARY = [      # what, file, how, the words of the line BUT
    ('a wrong number in a function', 'XAPILIB/perfctr.c', put('733333333', '733333334'), r'^_QueryPerformanceFrequency@4 '),
    ('a wrong number in a table that nothing reads', 'D3DX8/jpeg/jzigzag.cpp', put('35, 36, 48', '35, 37, 48'), r'^\?jpeg_zigzag_order@'),
    ('a wrong letter in a text', 'LIBCMT/crt0msg.c', put('- floating point not loaded', '- floating point Not loaded'), r'LIBCMT/crt0msg\.c'),
    ('a wrong fraction in a function', 'D3DX8/jpeg/jidctflt.cpp', put('1.082392200', '1.082392900'), r'D3DX8/jpeg/jidctflt\.cpp'),
    ('a wrong instruction in assembly', 'LIBCMT/chkstk.asm', put('sub     ecx, eax                ; the rest', 'add     ecx, eax                ; the rest'), r'^__(chkstk|alloca_probe) '),
    ('a wrong address of a function in a table', 'XAPILIB/places.tsv', put('_SleepEx@8\t0x173d41', '_SleepEx@8\t0x173d42'), r'^_SleepEx@8 '),
    ('a wrong address of a variable in a table', 'LIBCMT/places.tsv', put('__newmode\t0xf99014', '__newmode\t0xf99010'), r'__newmode|_newmode|_pnhHeap|_malloc|__callnewh'),
    ('the addresses of two functions exchanged in a table', 'LIBCMT/places.tsv', lambda t: t.replace('_wcslen\t0x178558', '_wcslen\t@').replace('_wcscmp\t0x17858a', '_wcscmp\t0x178558').replace('_wcslen\t@', '_wcslen\t0x17858a'), r'^_wcs(len|cmp) '),
    ('a line taken out of a table', 'LIBCMT/places.tsv', without(r'^__lockexit\t[^\n]*\n'), r'__lockexit'),
    ('a function taken out', 'XAPILIB/localfree.c', without(r'^HANDLE __stdcall LocalFree.*'), r'^_LocalFree@4 .*no source of ours gives it'),
    ('a file taken out', 'LIBCMT/tolower.c', 'delete', r'^_tolower .*no source of ours gives it'),
    ('two functions exchanged', 'XGRAPHC/header.cpp', exchange('XGSetVertexBufferHeader', 'XGSetIndexBufferHeader'), r'^_XGSet(Vertex|Index)BufferHeader@24 '),
    ('a call of the wrong function', 'XAPILIB/heap.c', last('RtlLeaveCriticalSection(Heap->LockVariable)', 'RtlEnterCriticalSection(Heap->LockVariable)'), r'XAPILIB/heap\.c'),
    ('a variable that is too small', 'LIBCMT/mlock.c', put('lclcritsects[NUM_PREALLOC_LOCKS]', 'lclcritsects[NUM_PREALLOC_LOCKS - 1]'), r'^_lclcritsects '),
    ('tables sent into the wrong section', 'D3D8/state.cpp', without(r'^#pragma const_seg\(\)\n'), r'^\?g_TextureStateDirty@.* its source puts it into the section D3D_RD'),
    ('a file that does not compile', 'XAPILIB/handle.c', lambda t: t + '\nthis is no C;\n', r'^the whole file in libs/xbox/XAPILIB/handle\.c|^_CloseHandle@4 '),
]
GAME = [
    ('a wrong number in a function of the game', 'src/sh4/game/enemy/hyena/en_hyena.c', lambda t: t[:(i := t.find('// XBOX 0x00093760'))] + re.sub(r'\b110\.0f', '220.0f', t[i:], count=1) if '// XBOX 0x00093760' in t else None, r'EnemyHyenaControlWalkAttack|^_real|^number 435c0000'),
    ('a wrong number in a table of the game', 'src/pc/kt_clamp.c', lambda t: re.sub(r'\bunknown\s*=\s*1\b', 'unknown = 2', t, count=1), r'kt_clamp\.c'),
    ('two calls of Microsoft\'s library exchanged', 'include/xbox_dsound.h', lambda t: t.replace('return IDirectSound_SetDopplerFactor(', 'return @(').replace('return IDirectSound_SetRolloffFactor(', 'return IDirectSound_SetDopplerFactor(').replace('return @(', 'return IDirectSound_SetRolloffFactor('),
     r'(SoundEngine|sound).*IDirectSound_Set(Doppler|Rolloff)Factor'),
    ('a call of a function that exists nowhere', 'src/sh4/game/misc/misc_logo.c', lambda t: t.replace('sfStepUp()', 'sfStepUpwards()', 1) if 'sfStepUp()' in t else None, r'sfStepUpwards|misc_logo\.c'),
    ('a wrong letter at the beginning of a picture', 'src/pc/disc_error.c', put("'B', 'M'", "'B', 'N'"), r'disc_error\.c'),
]
if want('untouched'):
    r = run(); ended(r, 0, 'the untouched tree'); L = buts(r); say(not L and r.returncode == 0 and 'EQUAL in every byte.' in r.stdout, 'nothing, in the untouched tree', next((l for l in r.stdout.split('\n') if l.startswith('From source')), r.stderr[-300:])) ; bad += len(L); [print('ALSO NAMED ' + l[:230]) for l in L]
    l = r.stdout.rstrip().split('\n')[-1]; m = re.match(r'YES: ([\d,]+) of the ([\d,]+) bytes come from source', l); say(m, 'the last line says yes, and with how many bytes', l)
    out = (LINK / 'complete.xbe').read_bytes(); say(out == ORIG, 'the file is the owner\'s', hashlib.sha1(out).hexdigest())
    T = [l.split('\t') for l in (LINK / 'complete-from-file.tsv').read_text().split('\n') if l.startswith('0x')]; cut = [(int(q[0], 16), int(q[2]), q[3], q[4]) for q in T]; total = sum(n for _, n, _, _ in cut); m = re.search(r'^in all +([\d,]+)((?: +[\d,]+)+)$', r.stdout, re.M)
    N = [int(x.replace(',', '')) for x in m[2].split()] if m else []; yes = re.match(r'YES: ([\d,]+) ', l); say(m and yes and int(m[1].replace(',', '')) == len(ORIG) == sum(N) and sum(N[4:]) == total and sum(N[:2]) == int(yes[1].replace(',', '')), 'the table adds up, its first two columns are the bytes from source of the last line, and its last two the list of stretches', f'{N} make {sum(N)}; the list has {total} bytes in {len(cut)} stretches')
    cut.sort(); say(all(a + n <= b for (a, n, _, _), (b, _, _, _) in zip(cut, cut[1:])), 'no byte is listed twice', f'{len(cut)} stretches')
    went = sorted((LINK / 'complete').glob('link*/*.obj')) + sorted((LINK / 'complete').glob('link*/out.exe')); tested = [(a, n, w) for a, n, part, w in cut if part != 'headers' and n >= 16 and len(set(ORIG[a:a + n])) > 3]; seen = []
    for p in went:
        b = p.read_bytes(); seen += [(p.name, hex(a), w) for a, n, w in tested if ORIG[a:a + n] in b]
    say(went and tested and not seen, 'the linker never had the owner\'s bytes', f'{len(tested)} stretches, {sum(n for _, n, _ in tested)} bytes, looked for in {len(went)} files of the link' + (f': {seen[:3]}' if seen else ', none is there'))
    blank = sum(p.read_bytes().count(b'\xe5' * 16) for p in went if p.name != 'out.exe'); say(blank, 'the holes are holes', f'{blank} times sixteen bytes 0xE5 in the objects')
if want('library'): several('planted-complete', 'libs', LIBRARY, r'_SleepEx@8|_wcslen|_wcscmp|^the list of library functions |^_rterrs ')
if want('lists'):
    for w, f, how, words in (('two numbers of the kernel\'s list exchanged', 'kernel.tsv', lambda t: t.replace('\n277\t', '\n@\t').replace('\n294\t', '\n277\t').replace('\n@\t', '\n294\t'), r'kernel|matched before'),
                             ('the list of what matched is empty', 'matched.txt', lambda t: '# nothing\n', r'^the list of what matched ')):
        C = copy('libs', 'planted-complete')
        if plant(C, w, f, how): r = run('--tree', 'work/xbox/planted-complete'); L = buts(r); a = [l for l in L if re.search(words, l)]; ended(r, 1, w); say(a, f'{w} ({f})', (a or ['nothing is said'])[0] + (f' ... and {len(L) - 1} more' if len(L) > 1 else ''))
        shutil.rmtree(C)
    p = R / 'work/xbox/planted-xtlid.tsv'; t = (R / 'tools/xbox/link/xtlid.tsv').read_text(); p.write_text(exchange('_XGetLanguage@0', '_CloseHandle@4')(t)); look('xtlid.tsv', run('--xtlid', str(p.relative_to(R))), [('two names of the kit\'s list exchanged', 'xtlid.tsv', r'^the list of library functions ')]); p.unlink()
if want('game'): several('planted-complete-game', 'xbox', GAME)
if want('names'):
    C = copy('libs', 'planted-complete'); ok = [plant(C, 'a name', f, lambda t, more=more: t + more) for f, more in (('LIBCMT/wcslen.c', '\nint __cdecl planted_twice(void) { return 1; }\n'), ('LIBCMT/wcscmp.c', '\nint __cdecl planted_twice(void) { return 2; }\n'),
        ('XAPILIB/perfctr.c', '\nint __cdecl planted_nowhere(void);\nint __cdecl planted_user(void) { return planted_nowhere() + 1; }\n'))]
    r = run('--tree', 'work/xbox/planted-complete', names=True); ended(r, 1, 'names'); L = buts(r); f = LINK / 'complete-planted-complete/complete-names.tsv'; T = f.read_text().split('\n') if f.exists() else []
    for w, words in (('a function that two files define', r'^defined more than once\t_planted_twice\t.*wcscmp\.c.*wcslen\.c'), ('a function that nothing defines', r'^nobody defines it\t_planted_nowhere\t.*perfctr\.c')): a = [l for l in T if re.search(words, l)]; say(a, w, a[0] if a else 'the list does not have it')
    for w, words in (('a function that two files define', r'^_planted_twice in the link of whole objects: it is defined more than once'), ('a function that nothing defines', r'^_planted_nowhere in the link of whole objects: nothing defines it')): a = [l for l in L if re.search(words, l)]; say(a, w + ', as a line BUT', a[0] if a else 'nothing is said')
    rest = [l for l in L if not l.startswith(('_planted_twice in the link', '_planted_nowhere in the link'))]; bad += len(rest); [print('ALSO NAMED ' + l[:230]) for l in rest]; say(r.stdout.rstrip().split('\n')[-1].startswith('NO: '), 'that the last line says no', r.stdout.rstrip().split('\n')[-1])
    say('only by /FORCE' in r.stdout, 'that the linker refuses such files', next((l for l in r.stdout.split('\n') if l.startswith('the names ')), 'nothing is said'))
    a = [l for l in r.stdout.split('\n') if l.startswith('NOTE') and 'planted_user' in l]; say(a, 'a function that the program does not have', a[0] if a else 'nothing is said')
    r = run('--tree', 'work/xbox/planted-complete'); ended(r, 0, 'names, with --no-names'); l = r.stdout.rstrip().split('\n')[-1]; say('the names were NOT looked at' in l, 'that a yes with --no-names says what it leaves out', l); shutil.rmtree(C)
    r = run(names=True); l = next((l for l in r.stdout.split('\n') if l.startswith('the names ')), 'nothing is said'); ended(r, 0, 'the untouched tree, with names'); say('0 names that nothing defines, 0 defined more than once. The linker makes a program of them by itself' in l, 'no such name in the untouched tree', l)
def one(what, P, expected, *more, names=False, others='(?!)'):
    """several changes in one copy that make one error; expected: the lines BUT that must stand there, others: those that may. The file must come out equal all the same: that is what these errors have in common"""
    global bad
    C = copy('libs', 'planted-complete')
    if all([plant(C, what, f, how) for f, how in P]):
        r = run('--tree', 'work/xbox/planted-complete', *more, names=names); ended(r, 1, what); L = buts(r); say('EQUAL in every byte' in r.stdout, f'{what}: the file is equal all the same', next((l for l in r.stdout.split('\n') if l.startswith('EQUAL')), 'it is not'))
        for w in expected: a = [l for l in L if re.search(w, l)]; say(a, what, a[0] if a else 'nothing is said')
        rest = [l for l in L if not any(re.search(w, l) for w in (*expected, others))]; bad += len(rest); [print('ALSO NAMED ' + l[:230]) for l in rest]
    shutil.rmtree(C, ignore_errors=True)
def gone(library): return [(str(p.relative_to(R / 'libs/xbox')), 'delete') for p in sorted((R / 'libs/xbox' / library).rglob('*')) if p.suffix in ('.c', '.cpp', '.asm')] + [('matched.txt', lambda t: ''.join(l for l in t.splitlines(True) if l[:1] == '#' or l.split()[2] != library)), (f'{library}/places.tsv', lambda t: ''.join(l for l in t.splitlines(True) if l[:1] == '#' or len(l.rstrip('\n').split('\t')) < 4 and '\tmerged' not in l))]
if want('judge'):
    one('a second name for a function in the lists', [('LIBCMT/places.tsv', lambda t: t + '_second_name\t0x178558\tfunction\n')], [r'^a source or a list in libs/xbox/LIBCMT and libs/xbox/XAPILIB: the judge says FAULT: .*more than one function stands here in the lists: _second_name, _wcslen'])
    one('a wrong copy of an inline function beside the right one', [('LIBCMT/_freebuf.c', put('#include "runtime.h"\n', '#include "runtime.h"\n\n__declspec(noinline) __inline void __cdecl free(void *block)\n{\n    *(int *)block = 12345;\n    KeBugCheck(7);\n}\n'))], [r'^a source or a list in libs/xbox/LIBCMT: the judge says FAULT: LIBCMT/_freebuf.c: its _free is DIFFERENT'], others=r'^_free in libs/xbox/LIBCMT/_freebuf\.c: ')
    epilog = re.search(r'(?m)^_SEH_epilog proc.*?^_SEH_epilog endp\n', (R / 'libs/xbox/LIBCMT/sehprolg.asm').read_text(), re.S); sinh = (R / 'libs/xbox/LIBCMT/87fsinh.asm').read_text(); inverse = re.search(r'(?m)^_exphyp_inv proc.*?^_exphyp_inv endp\n', sinh, re.S)
    if not epilog or not inverse: print('NOT PLANTED a call inside an assembly file: sehprolg.asm or 87fsinh.asm has changed, this list must follow'); bad += 1
    else:                                               # the routine behind sinh that is called there goes into a file of its own, and in its place comes another of the same length
        alone = "        .586p\n_TEXT   segment byte public use32 'CODE'\n        assume cs:_TEXT\n" + inverse[0].replace('_exphyp_inv', '__exphyp_inv') + '        public __exphyp_inv\n_TEXT   ends\n        end\n'
        change = lambda t: t.replace(inverse[0], '').replace('_exphyp_inv', '_SEH_epilog').replace('        end\n', epilog[0] + '        end\n').replace('        CODESEG', '        CODESEG\n        assume fs:nothing', 1).replace('public  _sinhtable', 'public  _SEH_epilog\npublic  _sinhtable')
        one('a call inside an assembly file that leads to the wrong function', [('LIBCMT/sehprolg.asm', put(epilog[0], '')), ('LIBCMT/87fsinh.asm', change), ('LIBCMT/exphyp.asm', New(alone))],
            [r'^__expsub in libs/xbox/LIBCMT/87fsinh\.asm: it matched before .*the call leads to __SEH_epilog'], others=r'^__(ffsinh|fftanh|exphyp_plus) in |^the library source in ')
    one('a name that nothing defines and a list knows, without the link of whole objects', [('XAPILIB/localfree.c', lambda t: t.replace('RtlFreeHeap', 'RtlDestroyEverything')), ('XAPILIB/places.tsv', lambda t: t + '_RtlDestroyEverything@12\t0x177886\tmerged\n')], [r'^_RtlDestroyEverything@12 in libs/xbox/XAPILIB/localfree\.c: _LocalFree@4 uses it, and nothing defines it'])
if want('count'):
    one('all sources of a library gone, and matched.txt does not have them', gone('D3DX8'), [r'^the library source in D3DX: the last accepted run had [\d,]+ bytes more from it'], others=r'^the library source in |^the game source in ')
    one('a table without its last number, and the lists say so', [('D3DX8/zlib/infutil.cpp', put('0x7fff, 0xffff', '0x7fff')), ('D3DX8/zlib/infutil.cpp', put('inflate_mask[17]', 'inflate_mask[16]')), ('D3DX8/zlib/infutil.h', put('inflate_mask[17]', 'inflate_mask[16]')), ('D3DX8/borders.tsv', put('0x3301c8\t68', '0x3301c8\t64')),
        ('matched.txt', lambda t: re.sub(r'(0x003301c8 data D3DX8 \S+) 68', r'\1 64', t))], [r'^the library source in \.data: the last accepted run had 4 bytes more from it'])
    one('a variable without a value that is too small, and matched.txt says so', [('LIBCMT/mlock.c', put('lclcritsects[NUM_PREALLOC_LOCKS]', 'lclcritsects[1]')), ('matched.txt', lambda t: re.sub(r'(data LIBCMT _lclcritsects) 392', r'\1 28', t))], [r'^the library source in memory of \.data: the last accepted run had 364 bytes more from it'])
    p = R / 'work/xbox/planted-accepted.tsv'; real = (R / 'tools/xbox/link/accepted.tsv').read_text(); more = re.sub(r'(?m)^(D3D\tlibrary\t)(\d+)$', lambda m: m[1] + str(int(m[2]) + 100), real); file = str(p.relative_to(R))
    p.write_text('# nothing\n'); look('accepted.tsv', run('--accepted', file), [('the list of the last accepted run is empty', 'accepted.tsv', r'^the count of the last accepted run in ')])
    p.write_text(more); r = run('--accepted', file, '--accept', names=True); ended(r, 1, '--accept with a number that has fallen'); say(p.read_text() == more and 'NOTHING WAS WRITTEN' in r.stdout, '--accept takes no number down by itself', next((l for l in r.stdout.split('\n') if l.startswith('--accept')), 'nothing is said'))
    r = run('--accepted', file, '--accept', '--fewer', names=True); ended(r, 0, '--accept --fewer'); say(p.read_text() == real or not LINK.exists(), '--accept --fewer writes the numbers of today, and they are those of accepted.tsv', next((l for l in r.stdout.split('\n') if 'written' in l), 'nothing is said'))
    p.unlink()
if want('tool'):
    look('--spoil', run('--spoil', '_tolower'), [('a byte of a library function changed behind the tool\'s back', '_tolower', r'^_tolower .*came out different in the link')])
    look('--spoil', run('--spoil', '?jpeg_zigzag_order@D3DX@@3QBHB'), [('a byte of a library table changed behind the tool\'s back', 'jpeg_zigzag_order', r'^\?jpeg_zigzag_order\S* .*came out different in the link')])
    look('--misdirect', run('--misdirect', '_LocalFree@4'), [('a link that leads to another function', '_LocalFree@4', r'^_LocalFree@4 .*came out different in the link.*a link to ')])
    r = run()                                           # the results in work/xbox/link are the untouched tree's again
    ended(r, 0, 'the untouched tree again')
if want('program'):
    p = R / 'work/xbox/planted-complete.xbe'; d = bytearray(ORIG); d[0x180000] ^= 1; p.write_bytes(d); r = run(SH4_XBOX_XBE='work/xbox/planted-complete.xbe'); p.unlink(); m = re.search(r'NOT THE RIGHT PROGRAM[^\n]*', r.stdout + r.stderr); say(m and r.returncode == 2, 'a wrong default.xbe', (m[0][:120] if m else 'nothing is said') + f' (exit status {r.returncode})')
for d in LINK.glob('complete-planted-*'): shutil.rmtree(d, ignore_errors=True)
print('all found' if not bad else f'{bad} FAULTS'); sys.exit(bool(bad))
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
