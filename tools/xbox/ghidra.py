"""Read the Xbox program with Ghidra and write out its functions as text (work/xbox/ghidra). Nothing goes online; the program file is only read.
What it does:
  1. Loading. Ghidra has no loader for an Xbox program. The sections are written into a Windows program file (work/xbox/ghidra/default-xbe.exe:
     same bytes at the same addresses, loaded at 0x10000) and Ghidra's own Windows loader takes that. A script then cuts each block to the
     section's true sizes, puts the Xbox header at 0x10000 and names the kernel imports (names as tools/xbox/kernel.py has them: from the public
     list of numbers, not from the file). With --raw the bytes are loaded plain and the memory is laid out by script instead.
     Why the Windows file: both ways were run. Memory, the functions of the game's range, their sizes and their callers
     came out the same; 22 of 7,649 C texts differed, all in what Ghidra knows of Microsoft's library: as a Windows program it uses its
     Microsoft types for the library functions it recognises (qsort's arguments by their names, operator_new where the plain way leaves
     ??2@YAPAXI@Z) and its list of Windows functions that never return (KeBugCheck, longjmp). Nothing was worse the Windows way.
  2. Functions. The beginnings the lists name in the game's range (work/xbox/map.tsv, xbox-only.tsv, the functions of symbols.tsv) are made
     functions BEFORE Ghidra's analysis; the other beginnings of tools/xbox/starts.py after it. The first comment of
     ghidra_scripts/XboxStarts.java says why, and what is done with a place a list has wrong, with a function Ghidra makes where no list has
     one, and with beginnings that no list has. --late makes them all after the analysis (into work/xbox/ghidra-late), to see the difference.
     A beginning of starts.py inside the game's range that the map does not keep (it stands inside a function, or only a chance byte shows
     it) is not made; the report says what Ghidra has there.
  3. Names, from map.tsv and symbols.tsv:
       Name                   the map confirms the place (column confirmed_by not empty), or symbols.tsv has it
       Name_guess             nothing confirms the place
       Name__file             the name stands at several places (a static function, say); the source file's name tells them apart
       Name_and_3_more        four names share the place (the linker made identical functions one). The others are further labels there and
                              stand in the comment above the C text. A call to such a place may be to any of them
       FUN_000ad210           no name is known: only the Xbox has it, or no list has the beginning (the comment says which)
       ms_D3D_00180000        Microsoft's library code without a name: from 0x172251 to the end of .text (ms_text_...), and the sections D3D,
                              D3DX, XGRPH, DSOUND, XMV, XPP. All library functions carry the tag "Microsoft library" in Ghidra
     Variables of symbols.tsv become labels; a static variable inside a function is function__name.
  4. Written to work/xbox/ghidra:
       c/<address>.c       Ghidra's C text of every function of the game's range (0x11050 to 0x172250); the address has 8 digits. The comment
                           on top is the map's line. It is Ghidra's reading, not the source: types and arguments are its guesses
       functions.tsv       every function: address, name, size, kind (game, microsoft, other), named_by, thunk, how many callers and callees,
                           and their addresses
       starts-report.tsv   each beginning: who saw it, the rule, what was done, why
       outside.tsv         what stands in the game's range outside every function and is neither filler nor a table Ghidra knows
       warnings.tsv        Ghidra's warnings in the C texts (a switch it could not read, say)
       problems.tsv, blocks.tsv, ghidra.log, in/ (the lists given to the scripts), project/ (Ghidra's project: open it with Ghidra to look)
  5. Checked and printed: Ghidra's memory against the program file byte for byte, its functions against starts.py and against the map.
Usage: python3 -I tools/xbox/ghidra.py            the first run reads the program (some minutes); a later run keeps Ghidra's project and only
                                                  names and writes out again (after map.py was run again, say: a minute)
       python3 -I tools/xbox/ghidra.py --fresh    throws the project away and reads the program again. Do that when the map has new or
                                                  changed PLACES: a kept project makes a new place a function too, but after the
                                                  analysis, and it does not take away a function at a place the map has given up
       python3 -I tools/xbox/ghidra.py --raw | --late     the other ways, into work/xbox/ghidra-raw and work/xbox/ghidra-late, to compare
       python3 -I tools/xbox/ghidra.py --check    only the checks, on what is there
To read one function: python3 -I tools/xbox/show.py <function or address>.
Needs Ghidra (brew install ghidra) and work/xbox/map.tsv (python3 -I tools/xbox/map.py). Exit status: 0 it ran and the memory is right; 1 not."""
import sys, struct, pathlib, subprocess, csv, shutil, time, argparse, ast, re, collections, hashlib
R = pathlib.Path(__file__).resolve().parent.parent.parent
sys.path.insert(0, str(R / 'tools/xbox')); sys.path.insert(1, str(R / 'tools'))
from xbe import Xbe, DEFAULT
GAME = (0x11050, 0x172250)                          # the first and the last beginning of the game's own code (xbox/README.md)
LIBS = ('D3D', 'D3DX', 'XGRPH', 'DSOUND', 'XMV', 'XPP')   # sections that hold Microsoft's libraries
CODE = ('.text',) + LIBS
rows = lambda p: list(csv.DictReader(open(p), delimiter='\t', quoting=3))

def pe_file(x, out):
    """the sections of the Xbox program as a Windows program file: same bytes, same addresses. It is a work file for Ghidra's loader and runs nowhere"""
    al = 0x20; assert all(va % al == 0 and rs <= vs for nm, va, vs, ra, rs, fl in x.sec)
    n = len(x.sec); hsize = 0x40 + 4 + 20 + 224 + 40 * n; hsize = (hsize + al - 1) // al * al; body = bytearray(); heads = b''
    for nm, va, vs, ra, rs, fl in x.sec:
        ch = 0x60000020 if nm in CODE else 0x40000040
        if fl & 1: ch |= 0x80000000
        heads += struct.pack('<8sIIIIIIHHI', nm.encode()[:8], vs, va - x.base, rs, hsize + len(body), 0, 0, 0, 0, ch)
        body += x.b[ra:ra + rs]; body += bytes(-len(body) % al)
    dos = bytearray(0x40); dos[:2] = b'MZ'; struct.pack_into('<I', dos, 0x3c, 0x40)
    coff = struct.pack('<HHIIIHH', 0x14c, n, x.pe_time, 0, 0, 224, 0x0103)
    tva, t = x.text; last = max(va + vs for nm, va, vs, ra, rs, fl in x.sec)
    opt = struct.pack('<HBBIIIIII', 0x10b, 7, 10, len(t), 0, 0, x.entry - x.base, tva - x.base, 0)
    opt += struct.pack('<IIIHHHHHHIIIIHH', x.base, al, al, 4, 0, 0, 0, 4, 0, 0, (last - x.base + al - 1) // al * al, hsize, 0, 14, 0)   # subsystem 14: Xbox
    opt += struct.pack('<IIIIII', 0x100000, 0x1000, 0x100000, 0x1000, 0, 16) + bytes(16 * 8)
    assert len(opt) == 224
    h = bytes(dos) + b'PE\0\0' + coff + opt + heads
    out.write_bytes(h + bytes(hsize - len(h)) + bytes(body))

def kernel(x):
    """(slot, number, name, function|variable): the table from the program, the names from tools/xbox/kernel.py"""
    src = (R / 'tools/xbox/kernel.py').read_text()
    names = next(ast.literal_eval(n.value) for n in ast.parse(src).body if isinstance(n, ast.Assign) and getattr(n.targets[0], 'id', '') == 'NAMES')
    a = x.thunk; L = []
    while x.u32(a):
        o = x.u32(a) & 0x7fffffff; nm = names.get(o, f'Ordinal_{o}'); L.append((a, o, nm.rstrip('*'), 'variable' if nm.endswith('*') else 'function')); a += 4
    return L

def ranges(x):
    tva, t = x.text; L = [(GAME[0], GAME[1], 'game', 'game', "the game's own code")]
    L.append((GAME[1] + 1, tva + len(t) - 1, 'microsoft', 'text', f'.text from {GAME[1] + 1:#x}'))
    L += [(va, va + vs - 1, 'microsoft', nm, 'section ' + nm) for nm, va, vs, ra, rs, fl in x.sec if nm in LIBS]
    return L

def begin_list(M, S, XO, late=False):
    """every beginning with who saw it and a rule (what each rule does: first comment of ghidra_scripts/XboxStarts.java):
    first  a place of the game's range that the map, xbox-only.tsv or symbols.tsv names: made before Ghidra's analysis
    sure   a place outside that range that a call leads to: made after the analysis      free  only filler or a table shows it
    no     a place of starts.py inside the game's range that the map does not keep"""
    import starts as ST
    how = {a: ' '.join(sorted(h)) for a, h in ST.table()['how'].items()}
    conf = {int(r['xbox_address'], 16) for r in M if r['xbox_address'] and r['confirmed_by']}
    guess = {int(r['xbox_address'], 16) for r in M if r['xbox_address']} - conf
    only = {int(r['xbox_address'], 16) for r in XO}; sym = {int(r['xbox_address'], 16) for r in S if r['kind'] == 'function'}
    L = []
    for a in sorted(set(how) | conf | guess | only | sym):
        seen = [how[a]] if a in how else []
        seen += [w for w, s in (('map', conf), ('map-guess', guess), ('xbox-only', only), ('symbols', sym)) if a in s]
        vetted = a in conf or a in guess or a in only or a in sym
        game = GAME[0] <= a <= GAME[1]
        rule = ('sure' if late or not game else 'first') if vetted else 'no' if game else 'sure' if 'call' in how[a] else 'free'
        L.append((a, ' '.join(seen), rule))
    return L

def name_list(M, S, XO):
    """-> lines (kind, address, name, note): function = the name the function goes by, label = a further name of the place, data = a variable"""
    stem = lambda f: re.sub(r'\W', '_', pathlib.PurePosixPath(f).stem) if f else ''
    at = collections.defaultdict(list)   # address -> (rank, name, source file, a guess?, note)
    for r in M:
        if not r['xbox_address']: continue
        c = r['confirmed_by']; rank = 3 if not c else 2 if 'shared place' in r['found_by'] else 0
        note = f"{r['file']}: {r['function']}, PC {r['pc_address']}. {r['verdict']}" + (f" (likeness {r['likeness']})" if r['verdict'] not in ('EQUAL',) and r['likeness'] else '') \
            + f". Place found by: {r['found_by']}; " + (f'confirmed by: {c}' if c else 'NOTHING CONFIRMS IT, THE PLACE IS A GUESS') + (f". {r['notes']}" if r['notes'] else '')
        at[int(r['xbox_address'], 16)].append((rank, r['function'], r['file'], not c, note))
    for r in S:
        if r['kind'] != 'function': continue
        f, _, n = r['name'].rpartition(' '); a = int(r['xbox_address'], 16)
        if any(q[1] == n for q in at[a]): continue
        note = f"{(f + ': ') if f else ''}{n}, no PC address. Place from the links of functions whose bytes are equal ({r['uses']} uses; work/xbox/symbols.tsv)" \
            + (f"; other links lead to {r['other_addresses']}" if r['other_addresses'] else '')
        at[a].append((1, n, f, False, note))
    places = collections.defaultdict(set)
    for a, L in at.items():
        for q in L: places[q[1]].add(a)
    used = collections.Counter(); out = []
    def unique(n, f, a):
        if len(places[n]) > 1: n += '__' + (stem(f) or f'{a:x}')
        used[n] += 1
        return n if used[n] == 1 else f'{n}_{a:x}'
    for a in sorted(at):
        L = sorted(at[a], key=lambda q: q[0]); seen = set(); first = True
        note = '\\n'.join(q[4] for q in L) + ('\\nSeveral names share this place: the linker made identical functions one.' if len({q[1] for q in L}) > 1 else '')
        more = len({q[1] for q in L}) - 1
        for rank, n, f, g, _ in L:
            if n in seen: continue
            seen.add(n); nm = unique(n, f, a) + (f'_and_{more}_more' if first and more else '') + ('_guess' if g else '')
            out.append(('function' if first else 'label', a, nm, note if first else '')); first = False
    for r in XO:
        a = int(r['xbox_address'], 16)
        if a not in at: out.append(('function', a, '', f"No PC function claims this place (work/xbox/xbox-only.tsv). It stands behind {r['pc_function_before'] or '-'} and before {r['pc_function_after'] or '-'}."))
    D = []
    for r in S:
        if r['kind'] != 'data': continue
        f, _, n = r['name'].rpartition(' '); m = re.fullmatch(r'\?(\w+?)@\?\w+\?\?(\w+?)@@.*', n)
        n = f'{m[2]}__{m[1]}' if m else re.sub(r'[^\w:~?@$.]', '_', n)
        D.append((int(r['xbox_address'], 16), n, f, f"{r['name']}: {r['uses']} uses" + (f"; other links lead to {r['other_addresses']}" if r['other_addresses'] else '')))
    cnt = collections.Counter(n for a, n, f, t in D); used = collections.Counter(q[2] for q in out)
    for a, n, f, t in D:
        if cnt[n] > 1: n += '__' + (stem(f) or f'{a:x}')
        used[n] += 1; out.append(('data', a, n if used[n] == 1 else f'{n}_{a:x}', t))
    return out

def write_inputs(x, W, late=False):
    I = W / 'in'; I.mkdir(parents=True, exist_ok=True); X = R / 'work/xbox'
    M, S, XO = rows(X / 'map.tsv'), rows(X / 'symbols.tsv'), rows(X / 'xbox-only.tsv')
    sec = [('(header)', x.base, x.hdr, 0, x.hdr, 'r'), ('(entry)', x.entry, 0, 0, 0, '')]
    sec += [(nm, va, vs, ra, rs, 'r' + ('w' if fl & 1 else '') + ('x' if nm in CODE else '')) for nm, va, vs, ra, rs, fl in x.sec]
    tsv = lambda name, head, L: (I / name).write_text(head + '\n' + ''.join('\t'.join(f'{v:#x}' if isinstance(v, int) else str(v) for v in l) + '\n' for l in L))
    tsv('sections.tsv', 'name\taddress\tin_memory\tfile_offset\tin_the_file\trights', sec)
    tsv('kernel.tsv', 'slot\tnumber\tname\tkind', [(s, str(o), n, k) for s, o, n, k in kernel(x)])
    tsv('ranges.tsv', 'first\tlast\tkind\tshort\twhat', ranges(x))
    B = begin_list(M, S, XO, late); tsv('starts.tsv', 'address\tseen_by\trule', B)
    N = name_list(M, S, XO); tsv('names.tsv', 'kind\taddress\tname\tnote', N)
    return I, B, N

def run_ghidra(x, W, raw, fresh):
    """the first time: load, lay out, make the functions the lists name, analyse, name, write out. Later: only the steps after the analysis"""
    from setup import ghidra
    head, env = ghidra(); P = W / 'project'; S = R / 'tools/xbox/ghidra_scripts'; I = W / 'in'
    if fresh and P.exists(): shutil.rmtree(P)
    new = not P.exists(); P.mkdir(parents=True, exist_ok=True)
    if (W / 'c').exists(): shutil.rmtree(W / 'c')
    post = ['-postScript', 'XboxStarts.java', 'after', I / 'starts.tsv', I / 'ranges.tsv', W / 'starts-report.tsv', W / 'starts-before.tsv',
            '-postScript', 'XboxNames.java', I / 'names.tsv', I / 'ranges.tsv', '-postScript', 'XboxExport.java', W, I / 'ranges.tsv']
    if new:
        if raw: prog = DEFAULT; load = ['-loader', 'BinaryLoader', '-loader-baseAddr', hex(x.base), '-processor', 'x86:LE:32:default', '-cspec', 'windows']
        else: prog = W / 'default-xbe.exe'; pe_file(x, prog); load = []
        args = ['-import', prog, *load, '-preScript', 'XboxLayout.java', 'raw' if raw else 'pe', DEFAULT, I / 'sections.tsv', I / 'kernel.tsv',
                '-preScript', 'XboxStarts.java', 'before', I / 'starts.tsv', I / 'ranges.tsv', W / 'starts-before.tsv', *post]
    else: args = ['-process', DEFAULT.name if raw else 'default-xbe.exe', '-noanalysis', *post]
    t = time.time()
    with open(W / 'ghidra.log', 'w') as f: subprocess.run([head, str(P), 'sh4xbox', *map(str, args), '-scriptPath', str(S), '-max-cpu', '4'], env=env, stdout=f, stderr=subprocess.STDOUT)
    log = (W / 'ghidra.log').read_text(errors='replace')
    for l in log.split('\n'):
        m = re.search(r'\b(LAYOUT|STARTS|NAMED|LIBRARY|EXPORT) .*?(?= \(GhidraScript\)|$)', l)
        if m: print('  Ghidra: ' + m[0])
    if 'EXPORT functions=' not in log or re.search(r'SCRIPT ERROR|Exception', log): print(f'  Ghidra said something went wrong: see {(W / "ghidra.log").relative_to(R)}')
    print(f'  {"read and analysed" if new else "named and written out again (project kept)"} in {time.time() - t:.0f} seconds')
    return 'EXPORT functions=' in log

def check(x, W, B, N):
    """Ghidra's memory against the file; its functions against starts.py and the map"""
    ok = True; Bk = rows(W / 'blocks.tsv'); by = collections.defaultdict(list); g = lambda a: GAME[0] <= a <= GAME[1]
    for b in Bk: by[int(b['first'], 16)].append(b)
    want = [('XBEH', x.base, x.hdr, 0, x.hdr)] + [(nm, va, vs, ra, rs) for nm, va, vs, ra, rs, fl in x.sec]; seen = 0
    for nm, va, vs, ra, rs in want:
        b = by.get(va, [None])[0]
        if not b or int(b['last'], 16) != va + rs - 1 or b['in_the_file'] != 'true' or b['sha1'] != hashlib.sha1(x.b[ra:ra + rs]).hexdigest(): print(f'  WRONG memory: {nm} at {va:#x}: {b}'); ok = False
        else: seen += 1
        if vs > rs:
            b = by.get(va + rs, [None])[0]
            if not b or int(b['last'], 16) != va + vs - 1 or b['in_the_file'] != 'false': print(f'  WRONG memory behind the file\'s part: {nm} at {va + rs:#x}: {b}'); ok = False
            else: seen += 1
    if seen != len(Bk): print(f'  WRONG memory: Ghidra has {len(Bk)} blocks, {seen} of them are the program\'s: ' + ', '.join(b['name'] + ' ' + b['first'] for b in Bk)); ok = False
    print(f'  memory: {len(want)} parts of the program (header and {len(x.sec)} sections), ' + ('every byte as in the file, nothing else in memory' if ok else 'NOT as in the file'))
    F = rows(W / 'functions.tsv'); fa = {int(r['address'], 16): r for r in F}; kind = collections.Counter(r['kind'] for r in F)
    print(f'  Ghidra has {len(F)} functions: ' + ', '.join(f'{n} {k}' for k, n in kind.most_common()) + f'; C texts written: {len(list((W / "c").glob("*.c")))}')
    Rp = rows(W / 'starts-report.tsv'); c = collections.Counter((r['rule'], r['result']) for r in Rp if r['rule'] != '-')
    print(f'  beginnings asked about: {sum(c.values())}: ' + '; '.join(f'{n} {res} (rule {rule})' for (rule, res), n in sorted(c.items())))
    for r in Rp:
        if r['result'] in ('NOT MADE', 'LOST') and r['rule'] in ('first', 'sure'): print(f"    {r['result']} {r['address']} ({r['seen_by']}): {r['detail']}")
    own = [r for r in Rp if r['seen_by'] == 'Ghidra alone']; new = [r for r in Rp if r['result'] == 'made']; nope = [r for r in Rp if r['seen_by'] == 'no list' and r['result'] != 'made']
    if own: print(f'  functions Ghidra made by itself in the game\'s range where no list has one: {len(own)}: ' + ', '.join(f'{n} {k}' for k, n in collections.Counter(r['result'] for r in own).most_common()))
    print(f'  beginnings that no list has, made here (on a 16-byte line, outside every function, a function can be read there): {len(new)}')
    for why, n in collections.Counter(re.sub(r' \(.*', '', r['detail']) for r in new).most_common(): print(f'    {n} {why}: ' + ' '.join(r['address'] for r in new if r['detail'].startswith(why)))
    if nope: print(f'    {len(nope)} more such places where no function can be read (tables, most likely): ' + ' '.join(r['address'] for r in nope))
    O = rows(W / 'outside.tsv'); oc = [r for r in O if r['kind'] == 'instructions' and int(r['bytes']) > 1]; ou = [r for r in O if r['kind'] == 'not read' and int(r['bytes']) >= 16]
    print(f'  left outside every function in the game\'s range (outside.tsv): {len(oc)} runs of instructions, {sum(int(r["bytes"]) for r in oc)} bytes; {len(ou)} runs of 16 or more bytes not read, {sum(int(r["bytes"]) for r in ou)} bytes')
    warn = collections.Counter()
    with open(W / 'warnings.tsv', 'w') as f:
        f.write('address\tname\twarning\n')
        for c in sorted((W / 'c').glob('*.c')):
            for m in re.findall(r'/\* WARNING: (.*?) \*/', c.read_text(errors='replace'), re.S):
                m = re.sub(r'\s+', ' ', m); k = re.sub(r'\(ram,0x[0-9a-f]+\)|0x[0-9a-f]+', 'N', m)
                if 'overlap smaller symbols' in k: continue   # says nothing about the function
                warn[k.split('.')[0]] += 1; f.write(f'{c.stem}\t{fa[int(c.stem, 16)]["name"] if int(c.stem, 16) in fa else ""}\t{m}\n')
    print(f'  Ghidra\'s warnings in the C texts (warnings.tsv): ' + ('; '.join(f'{n} {k}' for k, n in warn.most_common()) or 'none'))
    Pb = rows(W / 'problems.tsv'); pg = [r for r in Pb if g(int(r['address'], 16))]
    print(f'  places Ghidra marked as errors (problems.tsv): {len(Pb)}, in the game\'s range {len(pg)}' + (': ' + ', '.join(f'{n} {k}' for k, n in collections.Counter(r['kind'] for r in pg).most_common()) if pg else ''))
    import starts as ST
    st = set(ST.starts())
    print(f'  starts.py: {len(st)} beginnings, Ghidra has a function at {len(st & set(fa))}; in the game\'s range {sum(map(g, st))}, Ghidra has {sum(1 for a in st if g(a) and a in fa)}')
    M = rows(R / 'work/xbox/map.tsv'); ma = {int(r['xbox_address'], 16) for r in M if r['xbox_address']}; xo = {int(r['xbox_address'], 16) for r in rows(R / 'work/xbox/xbox-only.tsv')}
    print(f'  map.tsv: {len(ma)} places, Ghidra has a function at {len(ma & set(fa))}; xbox-only.tsv: {len(xo)} places, Ghidra has {len(xo & set(fa))}')
    miss = sorted((ma | xo) - set(fa))
    if miss: print('  NO FUNCTION at: ' + ' '.join(f'{a:#x}' for a in miss))
    extra = sorted(a for a in fa if g(a) and a not in ma and a not in xo and f'{a:#x}' not in {r['address'] for r in new})
    print(f'  other functions of Ghidra in the game\'s range that neither the map nor xbox-only.tsv has: {len(extra)}' + (': ' + ' '.join(f'{a:#x}' for a in extra[:40]) + (' ...' if len(extra) > 40 else '') if extra else ''))
    want = {a: n for k, a, n, t in N if k == 'function' and n}; bad = [(a, n) for a, n in want.items() if a not in fa or fa[a]['name'] != n]
    print(f'  names: {len(want)} functions were to be named, {len(want) - len(bad)} have that name in Ghidra\'s list' + (': NOT ' + ' '.join(f'{a:#x}={n}' for a, n in bad[:20]) if bad else ''))
    return ok

if __name__ == '__main__':
    ap = argparse.ArgumentParser(usage='python3 -I tools/xbox/ghidra.py [--fresh] [--raw] [--late] [--check]', allow_abbrev=False)
    [ap.add_argument(o, action='store_true') for o in ('--fresh', '--raw', '--late', '--check')]; A = ap.parse_args()
    if not DEFAULT.is_file(): sys.exit(f'{DEFAULT} is not there (xbox/README.md says where it comes from)')
    for f in ('map.tsv', 'symbols.tsv', 'xbox-only.tsv'):
        if not (R / 'work/xbox' / f).exists(): sys.exit(f'work/xbox/{f} is not there: python3 -I tools/xbox/map.py makes it')
    x = Xbe(); W = R / ('work/xbox/ghidra' + ('-raw' if A.raw else '') + ('-late' if A.late else '')); t0 = time.time()
    I, B, N = write_inputs(x, W, A.late); k = collections.Counter(q[0] for q in N)
    print(f'{W.relative_to(R)}: {len(B)} beginnings to ask about; names: {sum(1 for q in N if q[0] == "function" and q[2])} functions ({sum(1 for q in N if q[2].endswith("_guess"))} names marked _guess), {k["label"]} further names of shared places, {k["data"]} variables')
    if not A.check and not run_ghidra(x, W, A.raw, A.fresh): sys.exit(1)
    if not (W / 'functions.tsv').exists(): sys.exit(f'{W.relative_to(R)}/functions.tsv is not there: run without --check')
    ok = check(x, W, B, N); print(f'done in {time.time() - t0:.0f} seconds'); sys.exit(0 if ok else 1)
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
