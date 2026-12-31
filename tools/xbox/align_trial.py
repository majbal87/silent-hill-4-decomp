"""The alignment study's tool: build a copy of the Xbox tree with 16-byte alignment put back at chosen places, and judge it.
The PC source asks for alignment (`__declspec(align(16))`) at 10 lines of include/ and 281 lines of src/; the Xbox tree was made with all of
them taken out (tools/xbox/make_tree.py). A place is one such line of the PC source: <file>:<line>, for example include/sg_math.h:19.
The copy is made from the tree as tools/xbox/make_tree.py wrote it (work/xbox/align-base; it is not in this repository), not from xbox/ as it is
today, so that a change in xbox/ does not move the result. docs/xbox/alignment.md has what came out.
Usage: python3 -I tools/xbox/align_trial.py places                       lists the places with their numbers
       python3 -I tools/xbox/align_trial.py run <name> <selector> ...    makes work/xbox/align-trial-<name>, judges it (tools/xbox/match.py),
                                                                        keeps the judge's lines in work/xbox/align/<name>.log
       python3 -I tools/xbox/align_trial.py structs                      lists the structures that have a vector field, as file:name
       python3 -I tools/xbox/align_trial.py cmp <name> [<other>]         what <name> wins and loses against <other> (default: none), by file
  selectors: edit:<name> (one of EDITS below) | members | members:<regular expression on file:name> | members:@<list file> (see MEMBERS below) | none | all | include | src | <file>:<line> | <file> (all its places) | /<regular expression on the PC line>/ | -<selector> (takes out)
The selectors add up from left to right."""
import sys, re, os, pathlib, shutil, subprocess, collections
R = pathlib.Path(__file__).resolve().parent.parent.parent; BASE = R / 'work/xbox/align-base'; OUT = R / 'work/xbox/align'
AL = re.compile(r'__declspec\(align\(16\)\)[ \t]*')
def places():
    P = []
    for top in ('include', 'src'):
        for f in sorted((R / top).rglob('*')):
            if f.suffix.lower() not in ('.c', '.cpp', '.h', '.inc'): continue
            for i, l in enumerate(f.read_text(errors='surrogateescape').split('\n'), 1):
                if AL.search(l): P.append((str(f.relative_to(R)), i, l))
    return P
def select(sels):
    P = places(); on = set()
    for s in sels:
        neg = s.startswith('-') ; s = s[1:] if neg else s
        if s == 'none': hit = set()
        elif s == 'all': hit = set(range(len(P)))
        elif s in ('include', 'src'): hit = {k for k, p in enumerate(P) if p[0].startswith(s + '/')}
        elif s.startswith('/') and s.endswith('/'): hit = {k for k, p in enumerate(P) if re.search(s[1:-1], p[2])}
        elif re.search(r':\d+$', s): f, n = s.rsplit(':', 1); hit = {k for k, p in enumerate(P) if p[0] == f and p[1] == int(n)}
        else: hit = {k for k, p in enumerate(P) if p[0] == s}
        if not hit and s != 'none': sys.exit(f'{s}: no such place')
        on = on - hit if neg else on | hit
    return P, on
MEMBERS = """`members`: sgVec4 and sgMat4 stay plain float arrays, so that a local vector does not make its function align the stack; but wherever
one of them is a field of a structure or union it is the aligned twin sgVec4A or sgMat4A, so that the structures keep the PC's layout."""
def structs(t):
    """the structure and union definitions of a text that have a vector field: (line, name, start and end of the body)"""
    blank = re.sub(r'/\*.*?\*/|//[^\n]*', lambda m: re.sub(r'[^\n]', ' ', m[0]), t, flags=re.S); out = []; last = 0
    for m in re.finditer(r'\b(?:struct|union)\b[^;{}()=]*\{', blank):
        if m.start() < last: continue                     # a structure inside one that is already taken
        d = 1; i = m.end()
        while d and i < len(blank): d += (blank[i] == '{') - (blank[i] == '}'); i += 1
        last = i
        if re.search(r'\b(sgVec4|sgMat4)\b', blank[m.end():i]):
            tail = blank[i:i + 80].split(';')[0].strip(); head = re.sub(r'\b(typedef|struct|union)\b|\{', '', blank[m.start():m.end()]).strip()
            out.append((t[:m.start()].count('\n') + 1, (tail or head).split('[')[0].split(',')[0].strip(), m.end(), i))
    return out
def all_structs():
    """every such structure of the base tree: (file, line, name)"""
    return [(str(f.relative_to(BASE)), l, n) for f in sorted(BASE.rglob('*')) if f.suffix.lower() in ('.c', '.cpp', '.h', '.inc') for l, n, a, b in structs(f.read_text(errors='surrogateescape'))]
def members(T, want=None):
    """want: a function (file, line, name) -> bool that says which structures get aligned fields; None: all of them"""
    n = 0
    for f in sorted(T.rglob('*')):
        if f.suffix.lower() not in ('.c', '.cpp', '.h', '.inc'): continue
        t = f.read_text(errors='surrogateescape'); rel = str(f.relative_to(T)); out = []; last = 0
        for l, name, a, b in structs(t):
            if want is None or want(rel, l, name): out.append(t[last:a]); out.append(re.sub(r'\b(sgVec4|sgMat4)\b', r'\1A', t[a:b])); last = b; n += 1
        u = ''.join(out) + t[last:]
        if u != t: f.write_text(u, errors='surrogateescape')
    return n
TWINS = 'typedef __declspec(align(16)) float sgVec4A[4];        /* aligned to 16 bytes: the fields of sgBone, and a few locals */\ntypedef __declspec(align(16)) float sgMat4A[4][4];\n'
def twins(T):
    """the aligned twins of the two vector types, behind them in sg_math.h"""
    f = T / 'include/sg_math.h'; t = f.read_text(errors='surrogateescape')
    if 'sgVec4A[4]' in t: return False
    m = re.search(r'^typedef\s+float\s+sgMat4\[4\]\[4\];[^\n]*\n', t, re.M)
    if not m: sys.exit('include/sg_math.h: the line `typedef float sgMat4[4][4];` is not there')
    f.write_text(t[:m.end()] + TWINS + t[m.end():], errors='surrogateescape'); return True
# changes that are no alignment place of the PC source but belong to the result: name -> (file, regular expression, replacement, how often it must fit)
EDITS = {
    'cldobject': ('include/sf_collision.h', r'^[ \t]*int pad1c;[^\n]*\n', '', 1),                                # the Xbox's sfCldObject is 0x40 bytes: it has no gap at 0x1c
    'kt-local': ('include/sg_renderer.h', r'(__inline void ktVu0ApplyMatrixXYZ[01]\([^)]*\)\s*\{\s*)sgVec4 t;', r'\1sgVec4A t;', 2),
    'vu0-local': ('src/pc/libvu0.c', r'(void sceVu0RotMatrix[XYZ]\([^)]*\)\s*\{\s*)sgMat4 r;', r'\1sgMat4A r;', 3),
}
def edit(T, name):
    f, pat, rep, n = EDITS[name]; p = T / f; t = p.read_text(errors='surrogateescape'); u, k = re.subn(pat, rep, t, flags=re.M)
    if k != n: sys.exit(f'{name}: fits {k} times in {f}, not {n}')
    p.write_text(u, errors='surrogateescape')
def make(name, P, on):
    """the base tree with the chosen lines as the PC has them"""
    T = R / f'work/xbox/align-trial-{name}'
    if T.exists(): shutil.rmtree(T)
    shutil.copytree(BASE, T); by = collections.defaultdict(list)
    for k in sorted(on): by[P[k][0]].append(P[k])
    for f, L in by.items():
        p = T / f; lines = p.read_text(errors='surrogateescape').split('\n'); pc = (R / f).read_text(errors='surrogateescape').split('\n')
        for _, n, l in L:
            bare = AL.sub('', l); k = sum(1 for x in pc[:n - 1] if AL.sub('', x) == bare)      # which of the equal lines it is
            idx = [i for i, x in enumerate(lines) if AL.sub('', x) == bare]
            if k >= len(idx): sys.exit(f'{f}:{n}: the line is not in the base tree')
            lines[idx[k]] = l
        p.write_text('\n'.join(lines), errors='surrogateescape')
    return T
FN = re.compile(r'//\s*XBOX (0x[0-9a-fA-F]+)[^\n]*\n([^\n(]*?)([\w:~]+)\s*\(')
def read(name):
    """(file, address, function) -> MATCH or DIFFERENT ..., from the judge's lines, which come file by file in the order of the tree"""
    T = R / f'work/xbox/align-trial-{name}'; L = [l for l in (OUT / f'{name}.log').read_text().split('\n') if l.startswith(('MATCH', 'DIFFERENT', 'MISSING', 'BUILD FAILED'))]; i = 0; res = {}
    part = OUT / f'{name}.files'      # a run over some files only (ALIGN_FILES): the judge takes them in the order given
    for f in ([T / l.strip() for l in part.read_text().split('\n') if l.strip()] if part.exists() else sorted([*(T / 'src').rglob('*.c'), *(T / 'src').rglob('*.cpp')])):
        n = len(FN.findall(f.read_text(errors='replace'))); rel = str(f.relative_to(T))
        if i < len(L) and L[i].startswith('BUILD FAILED') and rel in L[i]: res[(rel, '', 'BUILD FAILED')] = 'DIFFERENT'; i += 1; continue
        for _ in range(n):
            q = L[i].split(); i += 1
            if q[0] == 'MISSING': res[(rel, '', q[1])] = 'MISSING'
            else: res[(rel, q[1], q[2])] = q[0] + ' ' + ' '.join(q[3:])
    return res
def summary(name):
    t = (OUT / f'{name}.log').read_text().strip().split('\n'); return next((l for l in reversed(t) if 'functions with a place match' in l), t[-1])[:110], next((l for l in t if l.startswith('data:')), '')[:200]
if __name__ == '__main__':
    if len(sys.argv) < 2: sys.exit(__doc__)
    if sys.argv[1] == 'places':
        for k, (f, n, l) in enumerate(places()): print(f'{k:3} {f}:{n}: {l.strip()[:110]}')
    elif sys.argv[1] == 'structs':
        for f, l, n in all_structs(): print(f'{f}:{n}')
    elif sys.argv[1] == 'run':
        name = sys.argv[2]; ms = [a for a in sys.argv[3:] if a.startswith('members')]; es = [a[5:] for a in sys.argv[3:] if a.startswith('edit:')]
        P, on = select([a for a in sys.argv[3:] if not a.startswith(('members', 'edit:'))] or ['none']); T = make(name, P, on); OUT.mkdir(parents=True, exist_ok=True)
        if ms or es: twins(T)
        for e in es: edit(T, e)
        if ms:      # members | members:<regular expression on "file:name"> | members:@<file with lines "file:name">; several add up
            pats = [re.compile(a[8:]) for a in ms if a[7:8] == ':' and a[8:9] != '@']; names = {l.strip() for a in ms if a[8:9] == '@' for l in pathlib.Path(a[9:]).read_text().split('\n') if l.strip()}
            want = None if 'members' in ms else (lambda f, l, n: f'{f}:{n}' in names or any(p.search(f'{f}:{n}') for p in pats))
            print(f'{members(T, want)} structures got aligned vector fields'); (OUT / f'{name}.members').write_text(' '.join(ms) + '\n')
        files = [str(T / l.strip()) for l in open(os.environ['ALIGN_FILES']) if l.strip()] if os.environ.get('ALIGN_FILES') else []
        if files: shutil.copy(os.environ['ALIGN_FILES'], OUT / f'{name}.files')
        elif (OUT / f'{name}.files').exists(): (OUT / f'{name}.files').unlink()
        p = subprocess.run([sys.executable, '-I', str(R / 'tools/xbox/match.py'), *files], cwd=R, capture_output=True, text=True, env={**os.environ, 'SH4_XBOX_TREE': str(T.relative_to(R))})
        (OUT / f'{name}.log').write_text(p.stdout + p.stderr); (OUT / f'{name}.places').write_text(''.join(f'{P[k][0]}:{P[k][1]}\n' for k in sorted(on)))
        shutil.rmtree(R / ('build/xbox/tree-' + re.sub(r'[^A-Za-z0-9]+', '-', f'align-trial-{name}')), ignore_errors=True)      # the judge's objects for this copy
        print(name, f'({len(on)} places on):', *summary(name), sep='\n  ')
    elif sys.argv[1] == 'cmp':
        a = read(sys.argv[2]); b = read(sys.argv[3] if len(sys.argv) > 3 else 'none'); ok = lambda v: v is not None and v.startswith('MATCH')
        win = sorted(k for k in a if ok(a[k]) and not ok(b.get(k))); lose = sorted(k for k in b if ok(b[k]) and not ok(a.get(k)))
        print(f'{sys.argv[2]}: {sum(map(ok, a.values()))} match; against {sys.argv[3] if len(sys.argv) > 3 else "none"} ({sum(map(ok, b.values()))}): wins {len(win)}, loses {len(lose)}')
        for w, K in (('wins', win), ('loses', lose)):
            c = collections.Counter(k[0] for k in K)
            for f, n in sorted(c.items()): print(f'  {w} {n:3} {f}: ' + ' '.join(k[2] for k in K if k[0] == f)[:300])
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
