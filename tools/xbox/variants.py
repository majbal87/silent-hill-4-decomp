"""variants.py <template.c> <xbox/src/file.c> <function> [limit, default 2000] [-w]: builds every combination of a template and ranks them against the Xbox program.
The template is the function alone (from its first line to its last bracket, as it stands in the file), or a whole file of the tree; it holds
{{a|||b|||c}} alternatives. {{1:a|||b}}: groups with the same number switch together. {{perm@@line@@line@@line}}: the lines in every order.
Prints the best 12: bytes that differ (as the judge counts), far (tools/xbox/trial.py), length, and which alternative each group had.
-w writes the best one's text to build/search/variant.c. More combinations than the limit: a random part of them."""
import sys
if __name__ == '__main__' and len(sys.argv) < 4: sys.exit(__doc__)
import sys, re, itertools, random, pathlib
sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
import trial
def combos(text, lim=2000):
    """[(text, {group: number})] of a template"""
    parts = re.split(r'\{\{((?:(?!\{\{).)*?(?:\|\|\||@@)(?:(?!\{\{).)*?)\}\}(?!\})', text, flags=re.S); G = {}; S = []
    for i in range(1, len(parts), 2):
        p = parts[i]
        if p.startswith('perm@@'): alt = ['\n'.join(x) for x in itertools.permutations(p.split('@@')[1:])]; k = f'p{i // 2 + 1}'
        else: m = re.match(r'(\d+):', p); k = 'g' + m[1] if m else f'{i // 2 + 1}'; alt = (p[m.end():] if m else p).split('|||')
        S.append((i, k, alt)); G[k] = len(alt)
    ks = list(G); n = 1
    for k in ks: n *= G[k]
    if n <= lim: C = list(itertools.product(*[range(G[k]) for k in ks]))
    else: r = random.Random(1); C = list({tuple(r.randrange(G[k]) for k in ks) for _ in range(lim)}); print(f'{n} combinations, {len(C)} of them tried')
    out = []
    for c in C:
        d = dict(zip(ks, c)); q = list(parts)
        for i, k, alt in S: q[i] = alt[d[k]]
        out.append((''.join(q), d))
    return out
def rank(case, L, whole=False):
    """L: [(function's text, or with `whole` the whole file's, note)] -> [(bytes, far, length, note, text)], best first; the same code only once"""
    out = {}; bad = 0
    for (f, d), r in zip(L, case.build([f if whole else case.make(f) for f, _ in L])):
        if r[0] is None: bad += 1; last = r[1]; continue
        s = case.score(r); out.setdefault((r[0], tuple(x[0] for x in r[1])), (s[1], s[0], len(r[0]), d, f))
    if bad: print(f'{bad} of {len(L)} do not build' + (': ' + '\n'.join(l for l in last.splitlines() if 'error' in l)[:400] if bad == len(L) else ''))
    return sorted(out.values(), key=lambda x: (x[0] != 0, x[1], x[0]))
if __name__ == '__main__':
    a = [x for x in sys.argv[1:] if x != '-w']; t = pathlib.Path(a[0]).read_text(errors='surrogateescape'); c = trial.Case(a[1], a[2]); base = c.score(c.reduce()); L = combos(t, int(a[3]) if len(a) > 3 else 2000)
    W = '// XBOX ' in t       # a whole file: built as it stands, so that a change outside the function counts too
    O = rank(c, L, W); print(f'in the source: {base[1]} bytes, far {base[0]}; {len(L)} built, {len(O)} different codes; best:')
    for b, f, n, d, _ in O[:12]: print(f'{b:5} bytes, far {f:4}, length {n} (the Xbox {len(c.game)}): {d}')
    if O and '-w' in sys.argv: (trial.R / 'build/search/variant.c').write_text(O[0][4] + '\n', errors='surrogateescape')
    for x in O:
        if x[0] == 0: print('MATCH in the whole file:' if W or (c.whole(x[4]) or (1, 1))[1] == 0 else 'equal only in the shortened file:', x[3]); break
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
