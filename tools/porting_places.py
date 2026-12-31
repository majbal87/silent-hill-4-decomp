"""Lists the places of the source that somebody meets who moves the game to another system: docs/porting.md is written from it.

Parts (no name: all of them, short; -v: every place with file and line):
  pointers   where an address is kept in 32 bits. Apple's clang reads every source file twice, for 32-bit and for 64-bit Windows, and what it says only
             the second time is listed by kind. Nothing is built. Not found this way: a union of a number and a pointer (see `sizes`), and an address
             that goes through a file or a table of numbers.
  sizes      the structures of ours that get another size with 64-bit pointers, and what becomes of those that lie in the game's files or in a saved
             game (FILES and SAVED below; the lists are ours: whoever finds one missing adds it)
  d3d        Direct3D 8: every call, how often it stands in the source and where; the states, counted after the macros are resolved
  doors      what the rest of the game calls in src/pc, and the functions of Windows and of the C library that the source calls.
             Read from the object files of tools/match.py: run that first, else this part says so and lists nothing
  compiler   inline assembly, exceptions, alignment, #pragma

Usage: python3 -I tools/porting_places.py [part ...] [-v]        about a minute for all. Exit code 0: done; 1: something could not be read"""
import sys, re, struct, subprocess, pathlib, collections, concurrent.futures as cf
R = pathlib.Path(__file__).resolve().parents[1]
PARTS = ['pointers', 'sizes', 'd3d', 'doors', 'compiler']
INC = R / 'toolchain/msvc7.0/Include'
args = [a for a in sys.argv[1:] if a != '-v']; VERBOSE = '-v' in sys.argv
if any(a not in PARTS for a in args): sys.exit(__doc__)
args = args or PARTS
SOURCES = sorted(f for f in (R / 'src').rglob('*') if f.suffix in ('.c', '.cpp'))
TEXT = {str(f.relative_to(R)): f.read_text(errors='replace') for f in SOURCES + sorted([*(R / 'include').rglob('*.h'), *(R / 'src').rglob('*.h')])}

# Structures as they lie in the game's files. The first five hold a word for an address (pc_preload.h); the others must not change either.
FILES = '''pcFileIndexBuffer pcFileVertexBuffer pcFileTexture pcFileMesh pcFileRoomPart
pcFileTexArc pcFileTexBlock pcFileMeshTable pcFilePart pcFileDrawBlock pcFileDrawList pcFileRoomModel
_TextureArc _TextureData _ClutData EnemyTexTextureData
Model Part TextPos SkeletonPair DefaultClusterNode ClusterElement Cluster ClusterData BoxData PartVertex Model3HitEntry
sgSVModelDataTop sgSVMesh sgSVVertex sgSVPolygon sgSVEdge
sgEMRenderModelTop sgEMDrawGroup sgEMDrawBlock sgEMDrawBlockBBox sgEMDrawBlockParams
sfMaphitData sgABTCell sgPolyPool sgBSPNode sgPolygon
sgAnmHeader sgAnmData sgAnmBoneConnects sgAnmBoneConnect sgAnmIKBoneConnect sgAnmKeyFrames sgAnmKeys sgAnmTimeTable
sfSqtHeader sfSqtFrame sfSqtCharacterHead sfSqtKeyInfo
sfPathFileHead sfPathPoint LightFile LightData VibFile sfMessagePack SD_TRACK_DATA PackHeader PackSound'''.split()
# What goes into the save file as it lies in memory
SAVED = '''SaveFileData CommonSaveData SaveListEntry SaveData EventFlag GameItemData EnemyManageData EnemyManageDataOne EnemyManageBloodPoolData
_PutItemDisableData _EnforceItemData _EnforceItemWork PlayerSaveData PlayerSaveParam PlayerHolyData PlayerFinishData EileenSaveData MzStageRotInfo MapFlag
PhenomSave'''.split()

failed = []
def head(t): print(f'\n== {t}')
def no_comments(t):
    t = re.sub(r'/\*.*?\*/', lambda m: re.sub(r'[^\n]', ' ', m[0]), t, flags=re.S)
    return re.sub(r'//[^\n]*', '', t)
def places(P, n=6):
    """'3 in 2 files: a.c 2, b.c 1' for a list of (file, line)"""
    c = sorted(collections.Counter(f for f, _ in P).items(), key=lambda x: (-x[1], x[0])); names = ', '.join(f'{pathlib.Path(f).name} {k}' for f, k in c[:n])
    return f'{len(P)} in {len(c)} files: {names}' + (', ...' if len(c) > n else '')
def lines(P):
    if VERBOSE:
        for f, l in sorted(set(P)): print(f'      {f}:{l}: ' + TEXT[f].splitlines()[l - 1].strip()[:150] if f in TEXT else f'      {f}:{l}')

# ------------------------------------------------------------------------------------------------ clang
def clang(f, target, *more):
    if not INC.is_dir(): sys.exit('toolchain/msvc7.0/Include is missing: python3 -I tools/setup.py')
    std = 'gnu++98' if f.suffix == '.cpp' else 'gnu89'
    try:
        return subprocess.run(['clang', '-target', target + '-pc-windows-msvc', '-fms-extensions', '-fms-compatibility', '-fms-compatibility-version=13.00', '-fasm-blocks',
            '-nostdinc', '-Iinclude', '-isystem', str(INC.relative_to(R)), '-std=' + std, *more, str(f.relative_to(R))], cwd=R, capture_output=True, text=True, errors='replace')
    except FileNotFoundError: sys.exit('clang is missing: xcode-select --install')

CASTS = {'-Wpointer-to-int-cast', '-Wvoid-pointer-to-int-cast'}; BACK = {'-Wint-to-pointer-cast', '-Wint-to-void-pointer-cast'}
def look(a):
    """one file for one target: what clang says, and the size of every structure"""
    f, target = a
    p = clang(f, target, '-fsyntax-only', '-ferror-limit=0', '-fno-caret-diagnostics', '-Wno-everything', *CASTS, *BACK, '-Wshorten-64-to-32', '-Xclang', '-fdump-record-layouts-complete')
    says = {(m[1], int(m[2]), int(m[3]), m[4], m[5] or 'error') for m in re.finditer(r'^([^\n:]+):(\d+):(\d+): (?:warning|error): (.*?)(?: \[(-W[^\]]+)\])?$', p.stderr, re.M)}
    size = {}
    for b in p.stdout.split('*** Dumping AST Record Layout')[1:]:
        n = re.search(r'^\s*0 \| (struct|union|class) (.*)$', b, re.M); s = re.search(r'sizeof=(\d+)', b)
        if n and s and '<' not in n[2] and 'toolchain' not in n[2]: size[n[2]] = (int(s[1]), hash(re.sub(r'unnamed at [^)]*', '', re.sub(r'\[sizeof.*', '', b, flags=re.S))), n[1])
    return str(f.relative_to(R)), target, says, size, p.returncode if not says else 0

def file_scope(f):
    """the lines of a file that stand in no function: there a cast is part of a table"""
    t = re.sub(r'^[ \t]*#[^\n]*', '', re.sub(r'\\\n', ' \n', no_comments(TEXT[f])), flags=re.M); stack = []; out = {1}; last = ''; ln = 1
    for c in t:
        if c == '\n':
            ln += 1
            if not any(stack): out.add(ln)
        elif c == '{': stack.append(last == ')')
        elif c == '}' and stack: stack.pop()
        if not c.isspace(): last = c
    return out

TYPEDEF = {}
def name_of(k):
    """clang calls a structure without a tag by its place; here by the name behind its closing brace"""
    m = re.search(r'unnamed at ([^:]+):(\d+):(\d+)\)?$', k)
    if not m: return k
    if k not in TYPEDEF:
        t = '\n'.join(no_comments(TEXT.get(m[1], '')).splitlines()[int(m[2]) - 1:])[int(m[3]) - 1:]; d = 0; TYPEDEF[k] = k
        for i, c in enumerate(t):
            d += (c == '{') - (c == '}')
            if c == '}' and d == 0:
                n = re.match(r'\s*(\w+)\s*[;,\[=]', t[i + 1:]); TYPEDEF[k] = n[1] if n else k; break
    return TYPEDEF[k]

if {'pointers', 'sizes'} & set(args):
    says = {'i686': set(), 'x86_64': set()}; size = {'i686': {}, 'x86_64': {}}
    with cf.ThreadPoolExecutor(6) as ex:
        for f, t, s, z, rc in ex.map(look, [(f, t) for f in SOURCES for t in says]):
            says[t] |= s
            for k, v in z.items(): size[t].setdefault(name_of(k), v)
            if rc: failed.append(f'{f}: clang says nothing and fails')

if 'pointers' in args:
    head('An address in 32 bits: what clang says only for 64-bit')
    new = [x for x in says['x86_64'] - says['i686'] if x[0] in TEXT]; scope = {}
    kinds = collections.defaultdict(set)
    for f, l, c, what, w in new:
        text = TEXT[f].splitlines()[l - 1]
        if w in CASTS:
            if f not in scope: scope[f] = file_scope(f)
            frm = what.split(' from ')[-1]
            if l in scope[f] or re.search(r'\{[^;(]*\((?:unsigned )?int\)', text): k = 'table: the address of a function as a number' if '(*)' in frm else 'table: the address of data (a message program, an event) as a number'
            elif re.search(r'NO_POINTER|IS_NULL|IS_STEP|0x[4f]?f{6,7}\) == 0|< 0x10+\b', text): k = 'code: is it a pointer at all? asked by its bits or its size'
            elif 'ClutData' in frm or 'pcTexSetClut' in text: k = "code: a color table's address as a number (cbp)"
            elif re.search(r'& ~|& 0xf\b|& 1[5)]?\b|align', text): k = 'code: rounding an address up, or asking whether it is even'
            else: k = 'code: another address as a number'
        elif w in BACK: k = 'code: a number becomes a pointer'
        elif w == '-Wshorten-64-to-32': k = 'code: the distance of two pointers, or a size, in an int'
        elif 'size_check' in what: k = 'a size check that stops the compiler'
        else: continue                          # "not a compile-time constant": the same tables once more
        kinds[k].add((f, l, c))                 # a template is one place, however many types it is made for
    for k in sorted(kinds): P = [x[:2] for x in kinds[k]]; print(f'  {k}: {places(P)}'); lines(P)
    t = {f for f, l, c, what, w in new if 'compile-time constant' in what}
    print(f'  Files that a 64-bit compiler refuses because of such tables: {len(t)}')
    bad = {x for x in says['i686'] if x[4] == 'error'}; print('  What clang refuses for 32 bits too: ' + '; '.join(sorted({f"{f}:{l} {what[:44]}" for f, l, c, what, w in bad})))

if 'sizes' in args:
    a, b = size['i686'], size['x86_64']; text = '\n'.join(no_comments(t) for t in TEXT.values())
    ours = set(re.findall(r'\b(?:struct|union|class)\s+(?:__declspec\s*\(.*?\)\)?\s*)?(\w+)\s*(?::[^;{]*)?\{', text)) | set(re.findall(r'\}\s*(\w+)\s*;', text))
    mine = {k for k in a if k in b and (k.split('::')[0] in ours or 'unnamed at src/' in k or 'unnamed at include/' in k)}; change = {k for k in mine if a[k][0] != b[k][0]}
    head('Structures that change with 64-bit pointers')
    print(f'  {len(change)} of {len(mine)} structures and unions of the source get another size')
    print('  unions among them (a number and a pointer in one word): ' + ', '.join(sorted(k for k in change if a[k][2] == 'union' and '::' not in k)))
    if VERBOSE:
        for k in sorted(change): print(f'      {k}: {a[k][0]:#x} -> {b[k][0]:#x}')
    for what, L in (("in the game's files", FILES), ('in a saved game', SAVED)):
        print(f'  {what}: {len(L)} known')
        for k in L:
            if k not in a or k not in b: print(f'      {k}: NOT FOUND any more'); failed.append(k)
            elif a[k][0] != b[k][0]: print(f'      {k}: {a[k][0]:#x} -> {b[k][0]:#x}')
            elif a[k][1] != b[k][1]: print(f'      {k}: stays {a[k][0]:#x} bytes, but fields move')
        print('      all others stay as they are')

# ------------------------------------------------------------------------------------------------ Direct3D 8
if 'd3d' in args:
    api = (INC / 'D3D8.H').read_text(errors='replace'); D = 'IDirect3D'
    methods = {m[1]: set(re.findall(r'STDMETHOD(?:_\([^,]+,\s*|\()(\w+)\)', m[2])) for m in re.finditer(r'DECLARE_INTERFACE_\((\w+), \w+\)\s*\{(.*?)\};', api, re.S)}
    calls = collections.defaultdict(list)
    for f, t in TEXT.items():
        if '/shaders/' in f or f == 'include/pc_dshow_base.h': continue
        t = no_comments(t); at = lambda m: (f, t.count('\n', 0, m.start()) + 1); define = lambda m: re.match(r'\s*#\s*define\s+(SET_RS|SET_TSS|RELEASE)\b', t[t.rfind('\n', 0, m.start()) + 1:])
        for m in re.finditer(r'\b(IDirect3D\w*8)_(\w+)\s*\(', t):
            if not define(m): calls[m[1] + ' ' + m[2]].append(at(m))
        for m in re.finditer(r'\b(SET_RS|SET_TSS)\s*\(', t):
            if not define(m): calls['IDirect3DDevice8 ' + {'SET_RS': 'SetRenderState', 'SET_TSS': 'SetTextureStageState'}[m[1]]].append(at(m))
        for m in re.finditer(r'\b(Direct3DCreate8|D3DX(?:Load|Matrix)\w+)\s*\(', t): calls[m[1]].append(at(m))
        if f.endswith('.cpp') and ('IDirect3D' in t or 'd3d_device' in t):
            for m in re.finditer(r'(\w*[\w\])])->(\w+)\s*\(', t):
                who = 'IDirect3DDevice8' if m[1] in ('d3d_device', 'dev') else 'IDirect3DTexture8' if m[1] in ('texture', ']') or re.search(r'pictures\[\w+\]$', t[:m.start(2) - 2]) else \
                      'a texture or buffer' if m[1] in ('buffer', 'first') and 'resource_cache' in f else None
                if who and any(m[2] in v for v in methods.values()): calls[who + ' ' + m[2]].append(at(m))
    inside = lambda P: sum(f.startswith('src/pc') or f == 'include/pc_d3d.h' for f, _ in P)
    head('Direct3D 8: calls written in the source (a macro counts once, where it is defined or used)')
    allp = [p for P in calls.values() for p in P]
    print(f'  {len(calls)} different, {len(allp)} places: {inside(allp)} in src/pc, {len(allp) - inside(allp)} in {len({f for f, _ in allp if not f.startswith("src/pc") and f.startswith("src")})} other files')
    for k, P in sorted(calls.items(), key=lambda x: (x[0].split(' ')[0], -len(x[1]))): print(f'  {k.replace("IDirect3D", ""):42} {len(P):4}   {inside(P):4} in src/pc   ' + ', '.join(sorted({pathlib.Path(f).name for f, _ in P})[:5]) + (' ...' if len({f for f, _ in P}) > 5 else '')); lines(P)
    head('States, after the macros are resolved')
    st = collections.defaultdict(collections.Counter); per = collections.Counter()
    for f in SOURCES:
        r = str(f.relative_to(R))
        if not re.search(r'SET_RS|SET_TSS|SetRenderState|SetTextureStageState', TEXT[r]): continue
        on = False; t = []
        for l in clang(f, 'i686', '-E', '-w').stdout.splitlines():
            m = re.match(r'# \d+ "([^"]*)"', l)
            if m: on = m[1].startswith('src/')
            elif on: t.append(l)
        t = ' '.join(t)
        for m in re.finditer(r'->Set(RenderState|TextureStageState)\([^,]+,\s*(\w+)(?:,\s*(\w+))?', t): st[m[1]][m[2] if m[1] == 'RenderState' else m[3]] += 1; per[r] += 1
    for k, c in st.items(): print(f'  {k}: {sum(c.values())} places, {len(c)} states: ' + ', '.join(f'{n.split("_", 1)[1]} {v}' for n, v in c.most_common()))
    print(f'  of all {sum(per.values())}: ' + ', '.join(f'{pathlib.Path(f).name} {n}' for f, n in per.most_common()))

# ------------------------------------------------------------------------------------------------ doors
def symbols(o):
    """names an object file gives and names it wants"""
    b = o.read_bytes(); u = lambda f, p: struct.unpack_from('<' + f, b, p); sp, ns = u('II', 8); st = sp + 18 * ns; give, want, i = set(), set(), 0
    while i < ns:
        e = b[sp + 18 * i:sp + 18 * i + 18]; n = (e[:8].rstrip(b'\0') if e[:4] != b'\0' * 4 else b[st + struct.unpack_from('<I', e, 4)[0]:].split(b'\0', 1)[0]).decode('latin1'); v, s, _, cl, ax = struct.unpack_from('<IhHBB', e, 8)
        if cl == 2: (want if s == 0 and v == 0 else give).add(n)
        i += 1 + ax
    return give, want
def plain(n):
    if n.startswith('__imp__'): n = n[6:]
    if n.startswith('?'): return '::'.join(n[1:].split('@@')[0].split('@')[::-1])
    return re.sub(r'@\d+$', '', n)[1:]

if 'doors' in args and not any((R / 'build/7.0' / f.relative_to(R).with_suffix('.obj')).exists() for f in SOURCES):
    args = [a for a in args if a != 'doors']; failed.append('doors: there are no object files yet; python3 -I tools/match.py makes them')
    head('What the rest of the game calls in src/pc, and the functions of the system: NOT LISTED')
    print('  This part reads the object files that tools/match.py makes, and there are none yet. Run python3 -I tools/match.py (some minutes), then python3 -I tools/porting_places.py doors')
if 'doors' in args:
    give, want, old = {}, collections.defaultdict(set), 0
    for f in SOURCES:
        o = R / 'build/7.0' / f.relative_to(R).with_suffix('.obj'); r = str(f.relative_to(R))
        if not o.exists(): failed.append(f'{o.relative_to(R)} is missing: python3 -I tools/match.py'); continue
        old += o.stat().st_mtime < f.stat().st_mtime
        g, w = symbols(o)
        for n in g: give.setdefault(n, r)
        for n in w: want[n].add(r)
    if old: print(f'\n(Note: {old} object files are older than their sources; python3 -I tools/match.py makes them again)')
    head('What the rest of the game calls or reads in src/pc')
    by = collections.defaultdict(dict)
    for n, w in want.items():
        g = give.get(n); out = {f for f in w if not f.startswith('src/pc/')}
        if g and g.startswith('src/pc/') and out: by[g][plain(n)] = out
    for g, d in sorted(by.items(), key=lambda x: -len(x[1])):
        print(f'  {g[7:]:24} {len(d):3} names, wanted by {len(set().union(*d.values())):3} files: ' + ', '.join(sorted(d, key=lambda n: (-len(d[n]), n))[:None if VERBOSE else 6]) + ('' if VERBOSE or len(d) <= 6 else ', ...'))
    head('Functions and data of the system that the source wants (* : a function of Windows, loaded from a DLL)')
    seen = collections.defaultdict(set)
    for n, w in want.items():
        if n in give or n.startswith(('?', '??')) or re.match(r'_+(CI|all|aull|ftol|fltused|chkstk|security|except|CxxFrame|real)|@__sec|__Cxx', n): continue
        seen[('* ' if n.startswith('__imp__') else '  ') + plain(n)] |= w
    for n, w in sorted(seen.items(), key=lambda x: x[0].lower()):
        out = [f for f in sorted(w) if not f.startswith('src/pc/')]; print(f'  {n:34} {len(w):3} files' + (', outside src/pc: ' + ' '.join(pathlib.Path(f).name for f in out[:8]) + (' ...' if len(out) > 8 else '') if out else ''))

# ------------------------------------------------------------------------------------------------ the compiler
if 'compiler' in args:
    head("What only Microsoft's compiler of 2002 takes as it stands")
    for what, pat in (('inline assembly', r'__asm\b'), ('structured exceptions', r'__try\b'), ('aligned types and variables', r'__declspec\s*\(\s*align'), ('__forceinline', r'__forceinline\b'),
                      ('#pragma optimize', r'#\s*pragma\s+optimize'), ('__int64', r'__int64\b'), ('letters as a number (\'TGLS\')', r"(?<!\w)'\w{2,4}'"),
                      ('ftoi: x - 0.49 to the nearest whole number', r'(?<!int )\bftoi\s*\('), ('sgMathRandI, mt_rand or rand', r'\b(sgMathRandI|mt_rand|rand)\s*\(')):
        P = [(f, no.count('\n', 0, m.start()) + 1) for f, no in ((f, no_comments(t)) for f, t in TEXT.items()) for m in re.finditer(pat, no)]
        print(f'  {what}: {places(P, 12)}'); lines(P)

if failed: print('\nNOT COMPLETE:\n  ' + '\n  '.join(failed[:12])); sys.exit(1)
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
