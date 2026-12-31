"""blocks.py <xbox/src/file.c> <function> [-n most builds, default 3000] [-o form.c] [--text form.c] [name ...]: tries the locals of a function in blocks of their own.
Why: where a function has inline assembly (sgMathSinF, CosF, SqrtF, ClampF ...), every local whose address was handed on counts two mentions more for each
such call that stands in its { } block, and the counts decide its place in the frame (tools/xbox/compiler/frame.py). So the frame shows how far
the developers' { } blocks reached. For each local without a starting value (or only the named ones) it tries: where it stands; a block from its first
use to its last; a block from its first use to the end of the block it is declared in. Every combination, or a random part of them. Prints the best."""
import sys
if __name__ == '__main__' and len(sys.argv) < 3: sys.exit(__doc__)
import sys, re, itertools, random, pathlib
sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
import trial, cread, variants
def forms(case, func, names=(), top=3000, arrays=True, seed=1):
    tn = cread.typenames(trial.R, case.text); root, P = cread.read(func, tn); V = []
    for n in cread.walk(root):
        if n.kind != 'decl' or n.up.kind != 'block' or 'static' in n.v: continue
        for v in n.k:
            nm = v.v[0]
            if v.k or names and nm not in names or not names and arrays and not (v.v[2] or re.search(r'Vec|Mat|Line|Plane|Sphere|Box|\bQ\b', n.v)): continue
            b = n.up; U = [q for q in b.k if q.kind != 'decl' and any(x.kind == 'id' and x.v == nm for x in cread.walk(q))]
            if U: V.append((nm, n, v, b, U[0], U[-1]))
    n = 1
    for _ in V: n *= 3
    C = list(itertools.product(range(3), repeat=len(V))) if n <= top else [tuple(0 if j != i else k for j in range(len(V))) for i in range(len(V)) for k in (1, 2)] + list({tuple(random.Random(seed * 100000 + z).choices(range(3), k=len(V))) for z in range(top)})
    out = []
    for c in C:
        cuts = {}; opens = {}; closes = {}; D = {}
        for (nm, d, v, b, a, z), k in zip(V, c):
            if not k: continue
            D.setdefault(id(d), [d, []])[1].append(v); e = z if k == 1 else b.k[-1]
            opens.setdefault(a.s, []).append((e.e, f'{d.v} {v.v[1]}{nm}{v.v[2]};')); closes.setdefault(e.e, []).append(a.s)
        # blocks that would cross each other are left out
        R_ = [(s, e) for s, L in opens.items() for e, _ in L]
        if any(a[0] < b[0] < a[1] < b[1] for a in R_ for b in R_): continue
        ed = []
        for d, L in D.values():
            rest = [v for v in d.k if v not in L]; ed.append((d.s, d.e, f'{d.v} ' + ', '.join(func[v.s:v.e] for v in rest) + ';' if rest else ''))
        for s, L in opens.items():
            G = {}
            for e, t in L: G.setdefault(e, []).append(t)
            ed.append((s, s, ''.join('{ ' + ' '.join(G[e]) + ' ' for e in sorted(G, reverse=True))))
        for e in {e for s, L in opens.items() for e, _ in L}: ed.append((e, e, ' }' * len({s for s, L in opens.items() for x, _ in L if x == e})))
        f = func
        for s, e, t in sorted(ed, key=lambda x: (-x[0], -x[1])): f = f[:s] + t + f[e:]
        out.append((f, {nm: ('', 'first to last use', 'first use to the end')[k] for (nm, *_), k in zip(V, c) if k}))
    return out
if __name__ == '__main__':
    a = sys.argv[1:]; opt = {}
    for k in ('-n', '-o', '--text'):
        if k in a: i = a.index(k); opt[k] = a[i + 1]; del a[i:i + 2]
    c = trial.Case(a[0], a[1]); c.reduce(); f = pathlib.Path(opt['--text']).read_text().rstrip('\n') if '--text' in opt else c.func
    L = forms(c, f, a[2:], int(opt.get('-n', 3000))); O = variants.rank(c, L); print(f'{len(L)} built, {len(O)} different codes; the Xbox has {len(c.game)} bytes')
    for b, r, n, d, _ in O[:12]: print(f'{b:5} bytes, far {r:4}, length {n}: {d or "as it stands"}')
    if O: (trial.R / opt.get('-o', 'build/search/blocks.c')).write_text(O[0][4] + '\n')
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
