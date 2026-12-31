"""Is docs/our-names.tsv, the list of the names that are ours, true? Compares three things: what src/ and include/ define, the names in the PS2
prototype's program file, and the list.
Usage: python3 -I tools/our_names.py             says what is wrong with the list; exit status 0: nothing, 1: something, 2: the prototype is missing
       python3 -I tools/our_names.py <name> ...  where the source defines a name, what the prototype has under it, and its rows in the list
       python3 -I tools/our_names.py --unsure    the fields of which it cannot tell whose name they have, and which the list leaves out
       python3 -I tools/our_names.py --rows      the rows that are missing, ready to be put into the list once somebody has read them

What it looks for:
  missing     the source defines the name, the prototype does not have it, and the list has no row for it in that file
  theirs      the list calls a name ours that the prototype has for the same kind of thing
  gone        the list has a name that its file does not define
  kind        the list calls it something else than the source does
  says not    the prototype has the name, but for another thing (a field, say, and ours is a function): the row's reason has to say so
  file        a row "file, all ours" for a file that defines a name of the developers' (a header: defines or declares), or a file whose own name the
              prototype does not know and that has no row

What counts as a name of the source: functions (inline ones and those of classes too), macros, constants (#define and enum), types (structures, their
tags, typedefs), variables at file level, static variables inside functions, and the fields of structures. NOT looked for: parameters and the other
local variables, a #define without a value (the guards of headers, NO_PC_FLOATS), the names that the macros of scene_obj_data.h put together from a
word and a line number, and package/. The names of the headers themselves are not compared: the prototype names only two.

What counts as a name of the developers': every name in the prototype's symbol table and in its debug data, for the same kind of thing, and a constant
that one of its texts spells out. Three limits. The debug data has no macros and no typedefs, so a #define or a typedef that the developers had is
ours here unless the name is known in another way. The comparison goes by the name: that a name of the developers' stands on the right thing it cannot
see. And a field is looked up in the prototype's structure of the same name. Many structures have no name there; then the nameless one that shares
most fields with ours is taken for the same (it must be 60 in 100, counting both). Where there is none, and a field of that name in some other
structure, the tool cannot tell whose the name is (--unsure lists those that are not in the list, but for files whose names are all ours): such a
field may stand in the list and need not. A type X counts as the developers' too if the prototype has a structure _X with at least half of its fields.

The names in LIBRARY are neither: Microsoft's and Sony's, repeated in our source."""
import sys, pathlib, re, struct, csv, collections
R = pathlib.Path(__file__).resolve().parent.parent; sys.path.insert(0, str(R / 'tools'))
from setup import need
from ps2_dwarf import Dwarf
PROTO = 'original/ps2-e3-prototype/SLUS_208.73'; LIST = 'docs/our-names.tsv'; ALL, MIXED = 'file, all ours', 'file, mixed'

LIBRARY = {   # file: the names in it (None: all but those after "but"), and whose they are
    'include/pc_dshow_base.h': (None, {'AtlRegKeywords'}, "Microsoft's DirectShow base classes and ATL, see the file's head"),
    'include/pc_d3d.h': ({'gsTex0.' + x for x in 'TBP0 TBW PSM TW TH TCC TFX CBP CPSM CSM CSA CLD'.split()}, (), "Sony's names for the parts of the register TEX0"),
    'include/game_misc.h': ({'SCE_GS_SET_ALPHA'}, (), "Sony's macro"),
    'include/sf_filter.h': ({'SCE_GS_SET_RGBAQ'}, (), "Sony's macro"),
    'include/pc_sound.h': ({'DIRECTSOUND_VERSION'}, (), "Microsoft's, asked for by dsound.h"),
    'src/pc/input.cpp': ({'DIRECTINPUT_VERSION'}, (), "Microsoft's, asked for by dinput.h"),
    'src/pc/d3d_state_names.c': ({'D3DRS_POSITIONORDER', 'D3DRS_NORMALORDER'}, (), "Microsoft's, from a later d3d8types.h; the program has them as texts"),
    'src/pc/main.c': ({'WinMain'}, (), "Microsoft's name for where a Windows program begins"),
    'src/pc/movie_graph.cpp': ({'CTextureRenderer', 'CLSID_TextureRenderer', 'GetPin', *('CTextureRenderer.' + x for x in 'm_lVidWidth m_lVidHeight m_lVidPitch'.split()),
                                *('CTextureRenderer::' + x for x in 'CheckMediaType SetMediaType DoRenderSample'.split())}, (), "from Microsoft's sample Texture3D and DirectShow's documentation"),
    'src/pc/resource_cache.cpp': ({'_String_base::_Xlen', '_String_base::_Xran'}, (), "of Visual C++'s <string>"),
    'include/sys_sound.h': ({'ADXT_STAT_' + x for x in 'STOP DECINFO PREP PLAYING DECEND PLAYEND ERROR'.split()}, (), "CRI's names for the states of an ADX player"),
    'include/ps2_sys.h': ({'INTC_VBLANK_S'}, (), "Sony's name for the interrupt at the start of the vertical blank"),
}

# ---------------------------------------------------------------- the prototype
FUNC = {'sym function', 'func', 'sfunc'}; VAR = {'sym variable', 'sym', 'gvar', 'static'}; TYPE = {'struct', 'union', 'enum'}; CONST = {'constant', 'text'}
SAME = {'function': FUNC, 'macro': FUNC, 'constant': CONST | FUNC | VAR, 'type': TYPE, 'variable': VAR, 'field': {'member'}}
WORD = {'sym function': 'function', 'func': 'function', 'sfunc': 'function', 'sym variable': 'variable', 'sym': 'symbol', 'gvar': 'variable', 'static': 'static variable in a function',
        'lvar': 'local variable', 'param': 'parameter', 'member': 'field', 'struct': 'structure', 'union': 'union', 'enum': 'enum', 'constant': 'enum constant', 'text': 'word in a text'}
class Prototype:
    """names: name -> kind -> the files it is in (empty where only the symbol table has it); files: its source files; said: files only an error message names (kt_libpad.c); fields: structure -> its fields, those of nameless structures inside it too; nameless: the fields of each structure without a name"""
    def __init__(s):
        d = Dwarf(str(R / PROTO)); b, u = d.b, d.u; s.names = collections.defaultdict(lambda: collections.defaultdict(set)); s.files = set(); s.said = set(); s.nameless = set(); s.fields = collections.defaultdict(set)
        cs = lambda o: b[o:b.index(b'\0', o)].decode('latin1')
        S = [u('10I', u('I', 32)[0] + 40 * i) for i in range(u('H', 48)[0])]; t = next(x for x in S if x[1] == 2)
        for i in range(0, t[5], 16):
            n, v, z, inf, _, sh = u('IIIBBH', t[4] + i)
            if n and inf & 15 < 3: s.names[re.sub(r'[.$]\d+$', '', cs(S[t[6]][4] + n))][('sym', 'sym variable', 'sym function')[inf & 15]]   # prev.12: a static in a function
        for m in re.finditer(rb'[\x20-\x7e\n]{5,}', b[:min(x[4] for x in S if x[1] == 3)]):   # the program itself, before the tables of symbols
            for w in re.findall(r'\b[A-Z]\w*_\w+', m[0].decode()): s.names[w]['text']
            if re.fullmatch(rb'\w+\.c', m[0]): s.said.add(m[0].decode())
        for unit in d.units:
            f = unit['name'].replace('\\', '/').split('/')[-1].lower(); s.files.add(f); s.walk(d, unit, f)
        s.names = {n: dict(k) for n, k in s.names.items()}
    def walk(s, d, e, f):
        for k in e['kids']:
            n = k.get('name'); t = k['tag']
            if t == 'enum':
                for c, _ in d.enum(k): s.names[c]['constant'].add(f)
            if t in ('struct', 'union'):
                if n and n[0] != '@': s.inside(d, k, s.fields[n], set())
                else: x = set(); s.inside(d, k, x, set()); s.nameless |= {frozenset(x), frozenset(m['name'] for m in k['kids'] if m['tag'] == 'member' and m.get('name'))}     # with and without those inside
            if t == 'lvar' and (d.loc(k) or ' ')[0] == 'mem': t = 'static'
            if n and t in WORD: s.names[n][t].add(f)
            s.walk(d, k, f)
    def inside(s, d, e, to, seen):
        if e['pos'] in seen: return
        seen.add(e['pos'])
        for m in e['kids']:
            if m['tag'] != 'member': continue
            if m.get('name'): to.add(m['name'])
            t = m['type']
            while t and t[0] == 'u' and d.E.get(t[1], {}).get('tag') == 'array': t = d.dims(d.E[t[1]])[1]
            x = d.E.get(t[1]) if t and t[0] == 'u' else None
            if x and x['tag'] in ('struct', 'union') and x.get('name', '@')[0] == '@': s.inside(d, x, to, seen)

# ---------------------------------------------------------------- the source: enough of C and C++ to find what a file defines
TOK = re.compile(r'L?"(?:\\.|[^"\\\n])*"|L?\'(?:\\.|[^\'\\\n])*\'|[A-Za-z_]\w*|\.?\d[\w.]*|::|->|\S'); CLOSE = {'(': ')', '[': ']', '{': '}'}
SKIP = set('static extern const volatile register inline __inline __forceinline __cdecl __stdcall __fastcall WINAPI CALLBACK virtual explicit mutable STDMETHODCALLTYPE'.split())
CALL = {'__cdecl', '__stdcall', '__fastcall', 'WINAPI', 'CALLBACK'}
Name = collections.namedtuple('Name', 'name kind line how')     # how: 'define', 'body', 'static', 'extern' (only declared), 'method', 'local static', or ''
class Group:
    def __init__(s, b, line): s.b = b; s.k = []; s.line = line
def group(x, b=None): return isinstance(x, Group) and (b is None or x.b == b)
def word(x): return x[0] if isinstance(x, tuple) else None
def ident(x): return isinstance(x, tuple) and (x[0][0].isalpha() or x[0][0] == '_') and x[0][-1] not in '"\''
def without_comments(t):
    return re.sub(r'//[^\n]*|/\*.*?\*/|"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\'', lambda m: m[0] if m[0][0] in '"\'' else re.sub(r'[^\n]', ' ', m[0]), t, flags=re.S)
class Source:
    def __init__(s, path):
        s.path = path; s.out = []; keep = []; guard = None; lines = without_comments(path.read_text(errors='replace')).split('\n'); i = 0
        while i < len(lines):
            l = lines[i]; first = i + 1; keep.append(l)
            if re.match(r'\s*#', l):
                keep[-1] = ''
                while l.rstrip().endswith('\\') and i + 1 < len(lines): i += 1; l = l.rstrip()[:-1] + ' ' + lines[i]; keep.append('')
                m = re.match(r'\s*#\s*ifndef\s+(\w+)\s*$', l)
                if m and guard is None: guard = m[1]
                m = re.match(r'\s*#\s*define\s+(\w+)(\()?', l)
                if m and m[1] != guard and l[m.end():].strip(): s.add(m[1], 'macro' if m[2] else 'constant', first, 'define')
            i += 1
        stack = [Group('{', 0)]
        for n, l in enumerate(keep, 1):
            for m in TOK.finditer(l):
                x = m[0]
                if x in CLOSE: g = Group(x, n); stack[-1].k.append(g); stack.append(g)
                elif x in ')]}':
                    if len(stack) < 2 or CLOSE[stack[-1].b] != x: raise SystemExit(f'{path}:{n}: a bracket too many; the tool cannot read this file')
                    stack.pop()
                else: stack[-1].k.append((x, n))
        if len(stack) > 1: raise SystemExit(f'{path}:{stack[-1].line}: a bracket is not closed; the tool cannot read this file')
        s.block(stack[0].k, None, 'file')
    def add(s, name, kind, line, how=''): s.out.append(Name(name, kind, line, how))
    def block(s, ks, owner, where):
        """the statements of a file or of a structure"""
        cur = []
        for x in ks:
            ws = [word(c) for c in cur]
            if word(x) == ';': s.statement(cur, owner, where, False); cur = []
            elif where == 'struct' and word(x) == ':' and len(cur) == 1 and ws[0] in ('public', 'private', 'protected'): cur = []
            elif group(x, '{') and '=' not in ws and not s.type_begins(cur):
                if ws[:1] == ['extern'] and len(ws) == 2 or ws[:1] == ['namespace']: s.block(x.k, owner, where)
                elif any(group(c, '(') for c in cur): s.statement(cur, owner, where, True); s.body(x.k)
                else: raise SystemExit(f'{s.path}:{x.line}: the tool does not understand this')
                cur = []
            elif where == 'file' and group(x, '(') and ws[-1:] in (['LIST'], ['LIST_FIRST']): s.add(x.k[0][0], 'variable', x.line); cur = []     # scene_obj_data.h
            elif where == 'file' and group(x, '(') and len(cur) == 1 and ws[0].isupper(): cur = []        # another macro at file level
            else: cur.append(x)
        if cur and not (where == 'file' and s.path.name.startswith('scene_obj_data')): s.statement(cur, owner, where, False)
    def type_begins(s, cur):
        for j in range(len(cur) - 1, -1, -1):
            if word(cur[j]) in ('struct', 'union', 'class', 'enum'):
                r = cur[j + 1:]
                if r and word(r[0]) == '__declspec': r = r[2:]
                return not r or len(r) == 1 and ident(r[0]) or len(r) > 1 and word(r[1]) == ':'
        return False
    def body(s, ks):
        """in a function: types, statics, and what is declared extern"""
        i = 0
        while i < len(ks):
            x = ks[i]
            if group(x): s.body(x.k)
            elif word(x) in ('static', 'extern', 'typedef', 'struct', 'union', 'enum', 'class'):
                j = i
                while j < len(ks) and word(ks[j]) != ';': j += 1
                if word(x) in ('static', 'extern', 'typedef') or any(group(c, '{') for c in ks[i:j][:4]): s.statement(ks[i:j], None, 'file' if word(x) == 'extern' else 'function', False)
                i = j
            i += 1
    def statement(s, d, owner, where, has_body):
        if not d: return
        td = False; how = ''; r = []; i = 0
        if word(d[0]) == 'template':
            depth = 0
            while i < len(d):
                depth += {'<': 1, '>': -1}.get(word(d[i]), 0); i += 1
                if depth == 0 and word(d[i - 1]) == '>': break
        while i < len(d):
            x = word(d[i])
            if x == 'typedef': td = True
            elif x == '__declspec': i += 1
            elif x in SKIP: how = x if x in ('static', 'extern') else how
            else: r.append(d[i])
            i += 1
        if not r or word(r[0]) in ('using', 'friend', 'return', 'goto'): return
        if word(r[0]) in ('struct', 'union', 'class', 'enum'):
            i = 1; tag = None
            if i < len(r) and ident(r[i]): tag = r[i]; i += 1
            if i < len(r) and word(r[i]) == ':' and any(group(c, '{') for c in r[i:]):
                while not group(r[i], '{'): i += 1
            inner = r[i] if i < len(r) and group(r[i], '{') else None
            if inner is None and i == len(r):
                if tag: s.add(tag[0], 'type', tag[1], 'extern')
                return
            if inner is not None:
                i += 1; called = tag[0] if tag else next((word(c) for c in r[i:] if ident(c)), '')
                if tag: s.add(tag[0], 'type', tag[1])
                if word(r[0]) == 'enum':
                    new = True
                    for c in inner.k:
                        if new and ident(c): s.add(c[0], 'constant', c[1]); new = False
                        elif word(c) == ',': new = True
                else: s.block(inner.k, owner if where == 'struct' and not tag else called or owner, 'struct')     # a nameless structure's fields count for the structure around it
            r = r[i:]; first = False
        else: first = True
        parts = [[]]; angle = 0
        for c in r:
            angle += {'<': 1, '>': -1}.get(word(c), 0)
            if word(c) == ',' and angle <= 0: parts.append([])
            else: parts[-1].append(c)
        for p in parts:
            q = []
            for c in p:
                if word(c) in ('=', ':'): break
                q.append(c)
            g = next((n for n, c in enumerate(q) if group(c, '(')), None); cls = name = None; function = False
            star = g is not None and any(word(c) == '*' for c in q[g].k[:3]) and (word(q[g].k[0]) == '*' or word(q[g].k[0]) in CALL or g > 0 and not ident(q[g - 1]))
            if star:                                              # a pointer to a function or to an array, or a function that gives one
                name = next((c for c in reversed(q[g].k) if ident(c) and word(c) not in SKIP), None); function = any(group(c, '(') for c in q[g].k)
            else:
                pre = [c for c in (q if g is None else q[:g]) if not group(c)]; n_ids = sum(map(ident, pre)); function = g is not None
                if pre and ident(pre[-1]): name = pre[-1]
                if name and len(pre) > 1 and word(pre[-2]) == '::': cls = word(pre[-3])
                if name and (len(pre) > 1 and word(pre[-2]) == '~' or function and name[0] in (owner, cls) or 'operator' in map(word, pre)): name = None      # con- and destructors, operators
                elif name and first and n_ids < 2 and not has_body: name = None           # no type in front of it: a macro's call
            first = False
            if not name: continue
            if td: s.add(name[0], 'type', name[1])
            elif function and (where == 'struct' or cls): s.add(f'{cls or owner}::{name[0]}', 'function', name[1], 'method')
            elif function: s.add(name[0], 'function', name[1], 'body' if has_body else 'extern')
            elif where == 'struct': s.add(f'{owner}.{name[0]}', 'field', name[1])
            else: s.add(name[0], 'variable', name[1], 'local static' if where == 'function' else how)
def source_files(): return sorted(p for d in ('src', 'include') for p in (R / d).rglob('*') if p.suffix in ('.c', '.cpp', '.h'))

# ---------------------------------------------------------------- the comparison
class Compare:
    def __init__(s):
        s.proto = Prototype(); s.src = {}; s.rows = []; s.by = collections.defaultdict(list)
        for p in source_files(): s.src[str(p.relative_to(R))] = Source(p).out
        for n, r in enumerate(csv.DictReader(open(R / LIST, encoding='utf-8'), delimiter='\t', quoting=3), 2):
            r['row'] = n; s.rows.append(r); s.by[r['name']].append(r)
        s.all_ours = {r['file'] for r in s.rows if r['kind'] == ALL}; s.have = {pathlib.Path(f).name.lower() for f in s.src}
        defined = {(n.name, n.kind) for ns in s.src.values() for n in ns if n.how != 'extern'}; s.defs = collections.defaultdict(dict); once = {}
        for f, ns in s.src.items():
            for n in ns:
                if n.how != 'extern': s.defs[n.name, n.kind].setdefault(f, n)
                elif (n.name, n.kind) not in defined: once.setdefault((n.name, n.kind), (f, n))   # declared and nowhere defined: the first place counts
        for k, (f, n) in once.items(): s.defs[k][f] = n
        s.kinds = collections.defaultdict(list); s.structs = collections.defaultdict(set); s.twins = {}
        for f, ns in s.src.items():
            for n in ns:
                if n.kind == 'field': s.structs[n.name.rpartition('.')[0], f].add(n.name.rpartition('.')[2])
        for n, k in s.defs: s.kinds[n].append(k)
    def library(s, name, file):
        names, but, _ = LIBRARY.get(file, ((), (), '')); return name not in but if names is None else name in names
    def verdict(s, n, file):
        """'theirs', 'library', 'other: ...' (the prototype has the name for another thing), 'unsure' (a field, see above) or 'ours'"""
        if s.library(n.name, file): return 'library'
        if n.how == 'method': return 'ours'                          # the prototype is C: it has no classes
        own, _, field = n.name.rpartition('.')
        have = s.proto.names.get(field, {})
        if n.kind == 'type' and not have and '_' + field in s.proto.fields: return 'theirs' if s.tag(field, file) else f'other: a structure _{field} with other fields'
        if n.kind == 'field' and 'member' in have: return s.field(own, field, file)
        same = {k: v for k, v in have.items() if k in SAME[n.kind]}
        if n.kind == 'field': return 'ours'
        if n.how == 'local static' and pathlib.Path(file).name.lower() in have.get('lvar', ()): return 'theirs'      # static on the PC only
        if same:
            files = set().union(*same.values()); mine = pathlib.Path(file).name.lower()
            if n.how in ('static', 'local static') and files and mine in s.proto.files and mine not in files and not files - s.have: return 'other: ' + s.what(same)
            return 'theirs'
        return 'other: ' + s.what(have) if have else 'ours'
    def tag(s, name, file):
        """typedef struct _X X: the debug data has only the _X. It is the same if at least half of our fields are in it"""
        theirs, mine = s.proto.fields.get('_' + name), s.structs.get((name, file), ())
        return '_' + name if theirs is not None and 2 * len(theirs & set(mine)) >= len(mine) else None
    def field(s, own, field, file):
        for o in (own, s.tag(own, file)):
            if o in s.proto.fields: return 'theirs' if field in s.proto.fields[o] else 'ours'
        if (own, file) not in s.twins:                               # the nameless structures it could be: those that share fields with it, the likest one first
            mine = s.structs[own, file]; like = [(2 * len(x & mine) / (len(x) + len(mine)), sorted(x)) for x in s.proto.nameless if len(x & mine) > 1 or x == mine]
            s.twins[own, file] = sorted(like, reverse=True)
        like = s.twins[own, file]
        if not like or like[0][0] < 0.6: return 'unsure'
        if any(field in x for share, x in like if share >= 0.6): return 'theirs'
        return 'unsure' if any(field in x for _, x in like) else 'ours'
    def what(s, have): return '; '.join(sorted({WORD[k] + (' in ' + ', '.join(sorted(v)[:3]) + (' ...' if len(v) > 3 else '') if v else '') for k, v in have.items()}))
    def missing(s):
        for (name, kind), places in sorted(s.defs.items()):
            for f, n in places.items():
                v = s.verdict(n, f)
                if v in ('theirs', 'library', 'unsure') or f in s.all_ours and not v.startswith('other'): continue
                if not any(r['file'] == f for r in s.by.get(name, ())): yield f, n, v
    def faults(s):
        for f, n, v in s.missing(): yield 'missing', f'{f}:{n.line}', f'{n.name} ({n.kind})' + (f'; the prototype has the name for another thing: {v[7:]}' if v.startswith('other') else '')
        seen = set()
        for r in s.rows:
            at = f'{LIST}:{r["row"]}'; name, f, kind = r['name'], r['file'], r['kind']
            if (name, f, kind) in seen: yield 'twice', at, name
            seen.add((name, f, kind))
            if r['sure'] not in ('meaning known', 'guess', 'from the code'): yield 'column', at, f'"{r["sure"]}" is none of the words for the column "sure"'
            if f not in s.src: yield 'gone', at, f'{f} does not exist'; continue
            if kind in (ALL, MIXED):
                theirs = [n.name for n in s.src[f] if (n.how != 'extern' or f.endswith('.h')) and n.kind != 'field' and s.verdict(n, f) == 'theirs']
                if kind == ALL and theirs: yield 'file', at, f'{f} is said to have only names of ours, but the prototype has {", ".join(theirs[:4])}'
                continue
            ns = [s.defs[name, k][f] for k in sorted(s.kinds.get(name, ()), key=lambda k: k != kind) if f in s.defs[name, k]]      # its own kind first
            if not ns: yield 'gone', at, f'{f} does not define {name}'; continue
            if ns[0].kind != kind: yield 'kind', at, f'{name} is a {ns[0].kind}, not a {kind}'
            v = s.verdict(ns[0], f)
            if v == 'theirs': yield 'theirs', at, f'{name}: {s.what({k: x for k, x in (s.proto.names.get(name.rpartition(".")[2]) or s.proto.names["_" + name]).items() if k in SAME[ns[0].kind]})}'
            if v == 'library': yield 'theirs', at, f'{name}: {LIBRARY[f][2]}'
            if v.startswith('other') and 'prototype' not in r['reason']: yield 'says not', at, f'{name}: the prototype has the name for another thing: {v[7:]}'
        for f in s.src:
            if f.startswith('src/') and not f.endswith('.h') and pathlib.Path(f).name.lower() not in s.proto.files | s.proto.said and not any(r['kind'] in (ALL, MIXED) for r in s.by.get(f, ())):
                yield 'file', f, "the prototype knows no file of this name, and the list has no row for it"
def main():
    need(PROTO, status=2); c = Compare(); args = sys.argv[1:]
    if args == ['--rows']:
        for f, n, v in c.missing(): print(n.name, f, n.kind, 'from the code', f'the prototype has this name for another thing: {v[7:]}' if v.startswith('other') else '', sep='\t')
        return 0
    if args == ['--unsure']:
        for (name, _), pl in sorted(c.defs.items()):
            for f, n in pl.items():
                if f not in c.all_ours and c.verdict(n, f) == 'unsure' and not any(r['file'] == f for r in c.by.get(name, ())): print(f'{f}:{n.line}  {name}')
        return 0
    if args and args[0].startswith('-'): sys.exit(__doc__)
    for a in args:
        p = [(k, f, n) for (x, k), pl in c.defs.items() if x == a or x.endswith(('.' + a, '::' + a)) for f, n in pl.items()]
        for k, f, n in p: print(f'{n.name}: {k}, {f}:{n.line}: {c.verdict(n, f)}')
        if not p: print(f'{a}: the source defines nothing of this name (parameters and local variables are not looked for)')
        print('  the prototype:', c.what(c.proto.names[a]) if a in c.proto.names else 'does not have it')
        for r in c.rows:
            if r['name'] == a or r['name'].endswith(('.' + a, '::' + a)): print(f'  the list, row {r["row"]}: {r["name"]}, {r["file"]}, {r["kind"]}, {r["sure"]}: {r["reason"]}')
    if args: return 0
    bad = collections.Counter(); v = collections.Counter()
    for what, at, text in c.faults(): bad[what] += 1; print(f'{what:9} {at}  {text}')
    for (_, k), pl in c.defs.items():
        for f, n in pl.items(): v[k, c.verdict(n, f).split(':')[0].replace('other', 'ours')] += 1
    print(f'\nThe source defines, in {len(c.src)} files (a name that two files define counts twice):')
    for k in SAME: print(f'  {k + "s":10} {v[k, "theirs"]:6,} the developers\', {v[k, "ours"]:5,} ours, {v[k, "library"]:3} a library\'s' + (f', {v[k, "unsure"]:,} that it cannot tell' if v[k, "unsure"] else ''))
    print(f'The list: {len(c.rows):,} rows, {sum(r["kind"] == ALL for r in c.rows)} of them for files whose names are all ours.')
    print('The list is true, as far as this tool sees.' if not bad else 'The list is NOT true: ' + ', '.join(f'{n} {k}' for k, n in bad.most_common()) + '. The words are explained at the top of this tool.')
    return 1 if bad else 0
if __name__ == '__main__': sys.exit(main())
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
