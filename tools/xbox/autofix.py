"""Try the known, mechanical rewrites on every function of the Xbox tree that does not match yet, and keep a rewrite only when the judge then
calls the function MATCH. What is left then is what needs thinking.

A function of ours often differs from the Xbox program's only in a choice the PC source made otherwise. The choices tried here, all of them
forms that already stand in xbox/include (nothing is invented):
  vec     a vector helper as a call or calculated in the caller: sgVectorCopy, sgVector3Sub, sgVector3Add, sgVector3Scale, sgVector3Length,
          sgVector3Normalize, sgVectorSub, sgVector3Dot and sgPlaneDistance against their ...Inline twins, call site by call site
  clear   four zeros written out against sgVectorClear(v)
  copy3   three numbers copied (sgVector3CopyXYZ, sgVector3Set(d, s[0], s[1], s[2]), three assignments) against sgVector3Copy(d, s)
  rand    sgMathRandI() against the C library's rand(), call site by call site
  aspect  sfSysEnvPixelAspect() against SCR_PIXEL_ASPECT
  size    a literal 512 or 448 (512.0f, 448.0f) against sfSysEnvDrawBufferWidth() or Height()
  align   __declspec(align(16)) put back on a local variable that has it in the PC source (src/, same file and function), when the Xbox
          function sets up its frame with `and esp, -10h` and ours does not
  itof    (float)i against itof(i), where the Xbox program stores the number, reads it back and runs cvtsi2ss

It is directed, not blind: what our function calls is compared with what the Xbox function at its place calls, and only as many call sites are
changed as the counts say. A trial builds one file and judges it with the judge's own code (tools/xbox/match.py: bytes, and every link by what
it points to; the addresses of other files' functions come from their // XBOX lines, those of variables from the last whole run of the judge,
work/xbox/match-symbols.tsv). Every open function of a file tries one form per build, so a file needs few builds. A rewrite that makes its
function match is kept only if no function of the file that matched before is lost by it.
What a kept rewrite proves: the function's bytes and links are the Xbox program's. Whether the Xbox source had exactly this wording it cannot say.

Usage: python3 -I tools/xbox/autofix.py [--jobs 3] [--dry] [--survey] <folder or file of xbox/src> ...
       --dry      change no source file, only report      --survey   no trials: sort the open functions by what they seem to need
Writes work/xbox/autofix/result.tsv (file, function, address, result, rewrites, trials) and prints the counts; --survey writes survey.tsv, which also
names for each open function the calls the Xbox function has more (+) or fewer (-) than ours.
Run the whole judge afterwards: python3 -I tools/xbox/match.py."""
import sys
if __name__ == '__main__' and len(sys.argv) < 2: sys.exit(__doc__)
import re, os, struct, subprocess, pathlib, collections, itertools, math, time, json
R = pathlib.Path(__file__).resolve().parent.parent.parent
OUT = R / 'work/xbox/autofix'
BUDGET = 36          # trials per function at most
ALLCOMB = 10         # up to this many combinations of call sites all are tried; above it one site at a time

def load_judge():
    """The judge's own functions, without running it: the text of tools/xbox/match.py up to the point where it starts to build, and its judge()."""
    src = (R / 'tools/xbox/match.py').read_text(); argv = sys.argv; sys.argv = ['match.py']
    a = src.index('\nok=tot=okb=0\n'); j = src.index('\ndef judge(f,o,log):'); e = src.index("\n(R/'build/tie').mkdir")
    G = {'__file__': str(R / 'tools/xbox/match.py'), '__name__': 'xbox_judge'}
    exec(compile(src[:a] + src[j:e] + '\n', 'match.py', 'exec'), G); sys.argv = argv
    for l in (R / 'work/xbox/match-symbols.tsv').read_text().splitlines()[1:] if (R / 'work/xbox/match-symbols.tsv').exists() else []:
        q = l.split('\t')
        if len(q) == 3 and ' from ' not in q[2] and ':table ' not in q[2] and int(q[0], 16): G['syms'].setdefault(q[1], (int(q[0], 16), q[2]))   # only what matching code showed, as in the judge's own pass over the functions
    return G

class Res:
    __slots__ = 'matched code rel calls itof aligned line score'.split()

class Fixer:
    def __init__(s, worker=0):
        s.G = G = load_judge(); s.w = worker; s.X = G['X']; s.known = G['known']; s.syms = G['syms']
        s.size = {}
        gh = R / 'work/xbox/ghidra/functions.tsv'
        if gh.exists():
            for l in gh.read_text().splitlines()[1:]:
                q = l.split('\t')
                try: s.size[int(q[0], 16)] = int(q[2])
                except ValueError: pass
        import importlib; sys.path.insert(0, str(R / 'tools/xbox')); s.starts = importlib.import_module('starts')
        s.fstarts = set(s.size) | set(s.known.values()) | set(s.starts.starts())
        k = s.known; rand = s.syms.get('rand', (0x178d86,))[0]; s.rand = rand; s.fstarts.add(rand)
        s.A = {n: k[n] for n in ('sgVectorCopy', 'sgVector3Sub', 'sgVector3Add', 'sgVector3Scale', 'sgVector3Length', 'sgVector3Normalize', 'sgVectorSub', 'sceVu0InnerProduct',
                                  'sgVectorClear', 'sgVector3Copy', 'sgMathRandI', 'sfSysEnvPixelAspect', 'sfSysEnvDrawBufferWidth', 'sfSysEnvDrawBufferHeight') if n in k}
        s.A['rand'] = rand; s.tracked = set(s.A.values()); s.lib = {}
        ln = R / 'work/xbox/libnames.tsv'   # Microsoft's functions, for the survey's words only
        for l in ln.read_text().splitlines()[1:] if ln.exists() else []:
            q = l.split('\t')
            try: s.lib[int(q[0], 16)] = q[1]
            except (ValueError, IndexError): pass
        # source names of each helper: (address name, [(the call's name, its twin calculated in place)])
        s.VEC = [('sgVectorCopy', [('sgVectorCopy', 'sgVectorCopyInline')]), ('sgVector3Sub', [('sgVector3Sub', 'sgVector3SubInline')]), ('sgVector3Add', [('sgVector3Add', 'sgVector3AddInline')]),
                 ('sgVector3Scale', [('sgVector3Scale', 'sgVector3ScaleInline')]), ('sgVector3Length', [('sgVector3Length', 'sgVector3LengthInline')]),
                 ('sgVector3Normalize', [('sgVector3Normalize', 'sgVector3NormalizeInline')]), ('sgVectorSub', [('sgVectorSub', 'sgVectorSubInline')]),
                 ('sceVu0InnerProduct', [('sgVector3Dot', 'sgVector3DotInline'), ('sgPlaneDistance', 'sgPlaneDistanceInline')])]

    # ---- one build of one text, judged
    def evaluate(s, f, text):
        G = s.G; rel = f.relative_to(R).as_posix(); T = R / 'build/xbox/autofix-src' / f'w{s.w}' / f.relative_to(R / 'xbox'); T.parent.mkdir(parents=True, exist_ok=True)
        T.write_text(text, errors='surrogateescape'); o = R / 'build/xbox/autofix' / f'w{s.w}' / f.relative_to(R / 'xbox').with_suffix('.obj'); o.parent.mkdir(parents=True, exist_ok=True); o.unlink(missing_ok=True)
        CL = G['CL']; inc = str(CL.parent.parent.relative_to(R) / 'Include')
        p = subprocess.run([G['W'], CL, '/nologo', '/c', *G['A'].flags.split(), *G['extra'](T), '/I' + str(f.parent.relative_to(R)), '/Ixbox/include', '/I' + inc, '/Itoolchain/msvc7.0/Include',
                            f'/Fo{o.relative_to(R)}', str(T.relative_to(R))], cwd=R, capture_output=True, text=True, errors='replace')
        s.builds += 1
        if p.returncode or not o.exists(): return None
        tr = T.relative_to(R).as_posix()
        if tr not in G['mine']:   # the trial file stands for the real one: same places, same file-private names
            G['mine'][tr] = G['mine'][rel]
            for n, v in list(G['syms'].items()):
                if n.startswith(rel + ' '): G['syms'][tr + n[len(rel):]] = v
        G['per'][T] = G['per'][f]
        before = set(G['syms'])
        L = G['judge'](T, o, '')[3]; F = G['funcs'](o); out = {}
        for n in set(G['syms']) - before:   # what a trial showed is not knowledge for the next trial
            del G['syms'][n]
        for l in L:
            q = l.split()
            if q[0] in ('MATCH', 'DIFFERENT') and q[2] in F:
                r = Res(); r.matched = q[0] == 'MATCH'; r.line = l; r.code, r.rel = F[q[2]]; out[q[2]] = r
        return out

    def describe(s, f, n, a, r):
        """What our function calls against what the Xbox function calls, and the score of how far it is: (calls that differ, bytes of length, bytes that differ)."""
        G = s.G; local = G['mine'][f.relative_to(R).as_posix()]; plain = G['plain']; ours = collections.Counter()
        for off, t, k in r.rel:
            if k == 0x14 and off >= 1 and r.code[off - 1] in (0xe8, 0xe9):
                nm = plain(t); ours[local.get(nm, s.known.get(nm, s.syms.get(nm, (nm,))[0]))] += 1
        g, theirs = s.xbox(a)
        r.calls = ours; pat = rb'(?:\x8b\x44\x24.|\x8b\x45.|\x8b\x84\x24....|\x8b\x85....)\xf3\x0f\x2a\xc0'
        r.itof = len(re.findall(pat, r.code, re.S)); r.aligned = b'\x83\xe4\xf0' in r.code[:16]
        xi = len(re.findall(pat, g, re.S)); xa = b'\x83\xe4\xf0' in g[:16]
        mism = sum(abs(ours.get(k, 0) - theirs.get(k, 0)) for k in s.tracked) + abs(r.itof - xi) + (r.aligned != xa)
        open_ = set(i for off, t, k in r.rel for i in range(off, off + 4)); c = r.code; gl = len(g.rstrip(b'\xcc'))
        if len(c) == gl or len(c) <= len(g) and not g[len(c):].strip(b'\xcc\x90'): bd = sum(1 for i in range(len(c)) if i not in open_ and c[i] != g[i]); ld = 0
        else: ld = abs(len(c) - gl); bd = 0
        r.score = (mism, ld, bd)
        return theirs, xi, xa

    def xbox(s, a):
        if a in s._x: return s._x[a]
        n = s.size.get(a) or s.starts.size(a); g = s.X.rd(a, n); theirs = collections.Counter()
        for m in re.finditer(rb'[\xe8\xe9]', g):
            p = m.start()
            if p + 5 <= len(g):
                to = (a + p + 5 + struct.unpack_from('<i', g, p + 1)[0]) & 0xffffffff
                if to in s.fstarts and not a <= to < a + n: theirs[to] += 1
        s._x[a] = (g, theirs); return s._x[a]

    # ---- the rewrites: each gives the texts to try for one function, from the counts
    def moves(s, key, body, r, theirs, xi, xa, pcbody):
        A = s.A; d = lambda nm: r.calls.get(A[nm], 0) - theirs.get(A[nm], 0) if nm in A else 0
        def pick(sites, k, sub):   # sites: match objects; change k of them
            if not sites or k <= 0: return []
            k = min(k, len(sites)); sets = list(itertools.combinations(range(len(sites)), k)) if math.comb(len(sites), k) <= ALLCOMB else [(i,) for i in range(min(len(sites), 16))]
            out = []
            for c in sets:
                t = body
                for i in sorted(c, reverse=True): m = sites[i]; t = t[:m.start()] + sub(m) + t[m.end():]
                out.append(t)
            return out
        if key[0] == 'vec':
            nm, names = key[1], dict(next(v for k_, v in s.VEC if k_ == key[1])); x = d(nm)
            if x > 0: return pick(list(re.finditer(r'\b(' + '|'.join(names) + r')(?=\s*\()', body)), x, lambda m: names[m[1]])
            back = {v: k_ for k_, v in names.items()}
            if x < 0: return pick(list(re.finditer(r'\b(' + '|'.join(back) + r')(?=\s*\()', body)), -x, lambda m: back[m[1]])
        Z = r'0(?:\.0?f?)?'; E = r'[A-Za-z_][\w.\->\[\]]*?'
        if key == ('clear',):
            x = d('sgVectorClear')
            if x < 0:
                st = list(re.finditer(r'sgVectorSet\(\s*([^,;()]+?)\s*,\s*' + r'\s*,\s*'.join([Z] * 4) + r'\s*\)', body)); sub = [lambda m: f'sgVectorClear({m[1]})'] * len(st)
                st2 = list(re.finditer(r'(' + E + r')\[0\] = ' + Z + r';\s*\1\[1\] = ' + Z + r';\s*\1\[2\] = ' + Z + r';\s*\1\[3\] = ' + Z + r';', body))
                st3 = [m for m in re.finditer(r'(' + E + r')\[(\d)\] = \1\[(\d)\] = \1\[(\d)\] = \1\[(\d)\] = ' + Z + r';', body) if sorted(m.group(2, 3, 4, 5)) == list('0123')]
                # a local declared with four zeros: the declaration loses them, and the call comes after the declarations that follow it
                D = r'[ \t]*(?!(?:return|goto|break|continue|else|case|default|if|for|while|do|switch)\b)(?:(?:static|const|unsigned|signed|struct)\s+)*[A-Za-z_]\w*[ \t\*]+\w[^;\n(]*;[^\n]*\n'
                st4 = list(re.finditer(r'(?m)^([ \t]*)(sgVec4 (\w+)|float (\w+)\[4\]) = \{ ?' + r', ?'.join([Z] * 4) + r' ?\};([^\n]*\n)((?:' + D + r')*)', body))
                allm = sorted(st + st2 + st3 + st4, key=lambda m: m.start())
                def sub_clear(m):
                    if m.re.groups >= 6: return f'{m[1]}{m[2]};{m[5]}{m[6]}{m[1]}sgVectorClear({m[3] or m[4]});\n'
                    return f'sgVectorClear({m[1]})' + (';' if m[0].endswith(';') else '')
                return pick(allm, -x, sub_clear)
            if x > 0: return pick(list(re.finditer(r'sgVectorClear\(\s*([^;()]+?)\s*\)', body)), x, lambda m: f'sgVectorSet({m[1]}, 0.0f, 0.0f, 0.0f, 0.0f)')
        if key == ('copy3',):
            x = d('sgVector3Copy')
            if x < 0:
                a1 = list(re.finditer(r'sgVector3CopyXYZ\(\s*([^,;()]+?)\s*,\s*([^,;()]+?)\s*\)', body))
                a2 = list(re.finditer(r'sgVector3Set\(\s*([^,;()]+?)\s*,\s*(' + E + r')\[0\]\s*,\s*\2\[1\]\s*,\s*\2\[2\]\s*\)', body))
                a3 = list(re.finditer(r'(' + E + r')\[0\] = (' + E + r')\[0\];\s*\1\[1\] = \2\[1\];\s*\1\[2\] = \2\[2\];', body))
                return pick(sorted(a1 + a2 + a3, key=lambda m: m.start()), -x, lambda m: f'sgVector3Copy({m[1]}, {m[2]})' + (';' if m[0].endswith(';') else ''))
            if x > 0: return pick(list(re.finditer(r'\bsgVector3Copy(?=\s*\()', body)), x, lambda m: 'sgVector3CopyXYZ')
        if key == ('rand',):
            x, y = d('sgMathRandI'), d('rand')
            if x > 0 and y < 0: return pick(list(re.finditer(r'\bsgMathRandI\(\)', body)), min(x, -y), lambda m: 'rand()')
            if x < 0 and y > 0: return pick(list(re.finditer(r'(?<![\w.])rand\(\)', body)), min(-x, y), lambda m: 'sgMathRandI()')
        if key == ('aspect',):
            x = d('sfSysEnvPixelAspect')
            if x > 0: return pick(list(re.finditer(r'\bsfSysEnvPixelAspect\(\)', body)), x, lambda m: 'SCR_PIXEL_ASPECT')
        if key[0] == 'size':
            num, fn = key[1]; x = d(fn)
            if x < 0: return pick(list(re.finditer(r'(?<![\w.])' + num + r'(\.0f)?(?![\w.])', body)), -x, lambda m: ('(float)' if m[1] else '') + fn + '()')
        if key == ('align',):
            if xa and not r.aligned and pcbody:
                lines = [l for l in pcbody.split('\n') if '__declspec(align(16))' in l]; pairs = []
                for l in lines:
                    bare = re.sub(r'__declspec\(align\(16\)\)[ \t]*', '', l)
                    if body.count('\n' + bare + '\n') == 1: pairs.append((bare, l))
                out = []
                for sel in ([pairs] if pairs else []) + ([[p] for p in pairs] if len(pairs) > 1 else []):
                    t = body
                    for bare, l in sel: t = t.replace('\n' + bare + '\n', '\n' + l + '\n')
                    out.append(t)
                return out
        if key == ('itof',):
            x = r.itof - xi
            if x < 0:
                st = []
                for m in re.finditer(r'\(float\)\s*', body):
                    e = operand(body, m.end())
                    if e: st.append((m.start(), e, body[m.end():e]))
                class M:   # a stand-in for a match object
                    def __init__(q, a_, b_, t): q.a, q.b, q.t = a_, b_, t
                    def start(q): return q.a
                    def end(q): return q.b
                def strip(t): return t[1:-1] if t.startswith('(') and matching(t, 0) == len(t) - 1 else t
                return pick([M(a_, b_, t) for a_, b_, t in st], -x, lambda m: f'itof({strip(m.t)})')
            if x > 0: return pick(list(re.finditer(r'\bitof(?=\s*\()', body)), x, lambda m: '(float)')
        return []

    KEYS = [('align',)] + [('vec', k) for k in ('sgVectorCopy', 'sgVector3Sub', 'sgVector3Add', 'sgVector3Scale', 'sgVector3Length', 'sgVector3Normalize', 'sgVectorSub', 'sceVu0InnerProduct')] + \
           [('clear',), ('copy3',), ('rand',), ('aspect',), ('size', ('512', 'sfSysEnvDrawBufferWidth')), ('size', ('448', 'sfSysEnvDrawBufferHeight')), ('itof',)]

    def search(s, f, n, a, body0, r0, pcbody):
        """A generator: gives one text of the function to try, gets its result, and ends with (text, matched, rewrites used, trials)."""
        cur_b, cur = body0, r0; tried = {body0}; dead = set(); used = []; trials = 0
        while trials < BUDGET:
            theirs, xi, xa = s.describe(f, n, a, cur); mv = None
            for key in s.KEYS:
                if key in dead: continue
                c = [b for b in s.moves(key, cur_b, cur, theirs, xi, xa, pcbody) if b not in tried]
                if c: mv = (key, c); break
            if not mv: break
            key, cands = mv; best = None
            for b in cands:
                if trials >= BUDGET: break
                tried.add(b); trials += 1; r = yield b
                if r is None: continue
                s.describe(f, n, a, r)
                if r.matched: return b, True, used + [key], trials
                if best is None or r.score < best[1].score: best = (b, r)
            if best and best[1].score < cur.score: cur_b, cur = best; used.append(key)
            else: dead.add(key)
        return body0, False, [], trials

    def spans(s, text, names):
        out = {}
        for m in re.finditer(r'//\s*XBOX (0x[0-9a-fA-F]+)[^\n]*\n([^\n(]*?)([\w:~]+)\s*\(', text):
            if m[3] in names and m[3] not in out:
                e = text.find('\n}\n', m.end())
                if e > 0: out[m[3]] = (m.start(), e + 3)
        return out

    def run_file(s, f, dry=False, survey=False):
        G = s.G; s._x = {}; text0 = f.read_text(errors='surrogateescape'); per = G['per'][f]; rows = []
        if not per: return rows
        base = s.evaluate(f, text0)
        if base is None: return [(f, '', 0, 'FILE DOES NOT BUILD', '', 0)]
        sp = s.spans(text0, {n for a, n in per}); pc = R / 'src' / f.relative_to(R / 'xbox/src'); pct = pc.read_text(errors='surrogateescape') if pc.exists() else ''
        def pcbody(n):
            m = re.search(r'//\s*PC(?:-EDITED)? 0x[0-9a-fA-F]+[^\n]*\n[^\n(]*?\b' + re.escape(n) + r'\s*\(', pct)
            if not m: return ''
            e = pct.find('\n}\n', m.end()); return pct[m.start():e + 3] if e > 0 else ''
        tg = [(a, n) for a, n in per if n in base and not base[n].matched and n in sp]
        if survey:
            for a, n in tg:
                r = base[n]; theirs, xi, xa = s.describe(f, n, a, r); need = [k for k in s.KEYS if s.moves(k, text0[sp[n][0]:sp[n][1]], r, theirs, xi, xa, pcbody(n))]
                other = sum(abs(r.calls.get(k, 0) - theirs.get(k, 0)) for k in set(r.calls) | set(theirs) if k not in s.tracked)
                if not hasattr(s, 'name_at'):
                    s.name_at = collections.defaultdict(list)
                    for nm, ad in s.known.items(): s.name_at[ad].append(nm)
                    for ad, nm in s.lib.items(): s.name_at[ad].append(nm)
                    s.name_at[s.rand] = ['rand']
                nm = lambda k: k if isinstance(k, str) else sorted(s.name_at[k])[0] if k in s.name_at else f'{k:#x}'
                det = [f'{nm(k)}{theirs.get(k, 0) - r.calls.get(k, 0):+d}' for k in sorted(set(r.calls) | set(theirs), key=str) if theirs.get(k, 0) != r.calls.get(k, 0)]
                if r.itof != xi: det.append(f'itof{xi - r.itof:+d}')
                if r.aligned != xa: det.append('aligned frame' + ('+1' if xa else '-1'))
                g = s.xbox(a)[0]; mm = len(re.findall(rb'\xf3\x0f[\x5d\x5f]', g)) - len(re.findall(rb'\xf3\x0f[\x5d\x5f]', r.code))   # minss and maxss: not a rewrite of this tool, only counted
                if mm: det.append(f'minss/maxss{mm:+d}')
                rows.append((f, n, a, 'OPEN', ' '.join('/'.join(map(str, k)) if len(k) > 1 and not isinstance(k[1], tuple) else k[0] for k in need), 0, r.score, other, ' '.join(det), r.line))
            return rows
        order = sorted(sp, key=lambda n: sp[n][0])
        def assemble(bodies):
            t = text0
            for n in reversed(order):
                if n in bodies: t = t[:sp[n][0]] + bodies[n] + t[sp[n][1]:]
            return t
        gens = {}; pend = {}; done = {}
        for a, n in tg:
            g = s.search(f, n, a, text0[sp[n][0]:sp[n][1]], base[n], pcbody(n))
            try: pend[n] = next(g); gens[n] = g
            except StopIteration as e: done[n] = e.value
        while pend:
            res = s.evaluate(f, assemble(pend))
            if res is None:   # one of the texts does not compile: each alone
                res = {}
                for n in pend:
                    one = s.evaluate(f, assemble({n: pend[n]}))
                    if one and n in one: res[n] = one[n]
            for n in list(pend):
                try: pend[n] = gens[n].send(res.get(n))
                except StopIteration as e: done[n] = e.value; del pend[n]
        won = {n: v for n, v in done.items() if v[1]}; kept = {}
        if won:
            basem = {n for n, r in base.items() if r.matched}
            fin = s.evaluate(f, assemble({n: v[0] for n, v in won.items()}))
            if fin and basem <= {n for n, r in fin.items() if r.matched} and all(n in fin and fin[n].matched for n in won): kept = dict(won)
            else:   # the rewrites do not hold together: one after the other, each must hold with those kept before
                for n in sorted(won, key=lambda n: sp[n][0]):
                    one = s.evaluate(f, assemble({**{k: v[0] for k, v in kept.items()}, n: won[n][0]}))
                    if one and basem <= {m for m, r in one.items() if r.matched} and all(k in one and one[k].matched for k in [*kept, n]): kept[n] = won[n]
            if kept and not dry: f.write_text(assemble({n: v[0] for n, v in kept.items()}), errors='surrogateescape')
        for a, n in tg:
            v = done.get(n, (None, False, [], 0)); ks = ' '.join(sorted({k[0] + (':' + k[1] if k[0] == 'vec' else '') for k in v[2]}))
            rows.append((f, n, a, 'WON' if n in kept else 'won alone, not kept: it costs another function of the file' if n in won else 'OPEN', ks if n in won else '', v[3]))
        return rows

def matching(t, i):   # the index of the bracket that closes the one at i
    d = 0; pair = {'(': ')', '[': ']'}; o = t[i]; c = pair[o]
    for j in range(i, len(t)):
        if t[j] == o: d += 1
        elif t[j] == c:
            d -= 1
            if d == 0: return j
    return -1
def operand(t, i):   # where the operand of a cast that begins at i ends: a name, number or bracket, with what hangs on it ([..], (..), .name, ->name)
    if i >= len(t): return 0
    if t[i] == '(':
        j = matching(t, i)
        if j < 0: return 0
        j += 1
    else:
        m = re.match(r'[A-Za-z_]\w*', t[i:])
        if not m: return 0
        j = i + m.end()
    while j < len(t):
        if t[j] in '([':
            k = matching(t, j)
            if k < 0: return 0
            j = k + 1
        elif t[j] == '.' and re.match(r'\.[A-Za-z_]', t[j:]): j += 1 + re.match(r'\w+', t[j + 1:]).end()
        elif t.startswith('->', j): j += 2 + re.match(r'\w*', t[j + 2:]).end()
        else: break
    return j

def collect(args):
    files = []
    for a in args:
        p = pathlib.Path(a).resolve()
        if p.is_dir(): files += sorted([*p.rglob('*.c'), *p.rglob('*.cpp')])
        elif p.is_file(): files.append(p)
        else: sys.exit(f'{a}: there is no such file or folder')
    for f in files:
        if R / 'xbox/src' not in f.parents: sys.exit(f'{f}: does not lie in xbox/src')
    return files

if __name__ == '__main__':
    sys.path.insert(0, str(R / 'tools/xbox')); from known import only_xbox; only_xbox(); os.nice(10)
    argv = sys.argv[1:]; dry = '--dry' in argv; survey = '--survey' in argv; jobs = 3; worker = None
    if '--jobs' in argv: i = argv.index('--jobs'); jobs = int(argv[i + 1]); del argv[i:i + 2]
    if '--worker' in argv: i = argv.index('--worker'); worker = tuple(map(int, argv[i + 1].split('/'))); del argv[i:i + 2]
    files = collect([a for a in argv if not a.startswith('--')]); OUT.mkdir(parents=True, exist_ok=True)
    if worker is None and jobs > 1 and len(files) > 1:
        t0 = time.time(); flags = [x for x in ('--dry', '--survey') if x in argv]
        ps = [subprocess.Popen([sys.executable, '-I', __file__, '--worker', f'{i}/{jobs}', *flags, *[a for a in argv if not a.startswith('--')]]) for i in range(jobs)]
        for p in ps: p.wait()
        rows = [l for i in range(jobs) for l in (OUT / f'part-{i}.tsv').read_text().splitlines()]
        (OUT / ('survey.tsv' if survey else 'result.tsv')).write_text('file\tfunction\txbox_address\tresult\trewrites\ttrials' + ('\tscore\tother_calls_that_differ\tcalls_the_xbox_has_more_or_fewer\tjudge' if survey else '') + '\n' + '\n'.join(rows) + '\n')
        c = collections.Counter(l.split('\t')[3] for l in rows); k = collections.Counter(w for l in rows if l.split('\t')[3] == 'WON' for w in l.split('\t')[4].split())
        builds = sum(int((OUT / f'builds-{i}.txt').read_text()) for i in range(jobs))
        print(f'{len(files)} files, {len(rows)} functions that did not match: ' + ', '.join(f'{n} {w}' for w, n in c.most_common()) + f'; {builds} builds, {time.time() - t0:.0f} seconds')
        if k: print('rewrites in the functions won (a function can need several): ' + ', '.join(f'{w} {n}' for w, n in k.most_common()))
        sys.exit(0)
    i, n = worker or (0, 1); fx = Fixer(i); fx.builds = 0; out = []
    for f in files[i::n]:
        try: rows = fx.run_file(f, dry, survey)
        except Exception as e: rows = [(f, '', 0, f'TOOL FAILED: {type(e).__name__} {e}', '', 0)]
        for r in rows: out.append('\t'.join([r[0].relative_to(R).as_posix(), r[1], f'{r[2]:#x}', r[3], r[4], str(r[5]), *map(str, r[6:])]))
        (OUT / f'part-{i}.tsv').write_text('\n'.join(out) + ('\n' if out else '')); (OUT / f'builds-{i}.txt').write_text(str(fx.builds))
    if worker is None:
        (OUT / ('survey.tsv' if survey else 'result.tsv')).write_text('file\tfunction\txbox_address\tresult\trewrites\ttrials\n' + '\n'.join(out) + '\n')
        c = collections.Counter(l.split('\t')[3] for l in out); print(f'{len(files)} files, {len(out)} functions that did not match: ' + ', '.join(f'{m} {w}' for w, m in c.most_common()) + f'; {fx.builds} builds')
        for l in out:
            if l.split('\t')[3] != 'OPEN': print('  ' + l)
