"""How much of the game's code is inline assembly? Counts the uses, the functions that contain some after inlining, and the bytes.
Usage: python3 -I tools/xbox/asmcount.py [-l]      -l: every function with its uses. The first run builds the tree twice (about two minutes), a later one takes some seconds.
What counts:
  use        a place in the compiled code of a function that has a place in the program (a // XBOX line or tools/xbox/generated.tsv) where the instructions of one `__asm` helper of ours stand
             (sgMathSinF, itof, ftoi ...: HELPERS below), whoever wrote the call; and each `__asm { }` block of several lines, once. Identical functions that share a place count once.
             A function that does not match (tools/xbox/open.txt; today none) counts with our code
  function   one that contains at least one use, after the compiler has put the helpers into their callers. The stand-alone copies of sine, cosine and sgMathDivSqrtF count too
  bytes      those of the instructions that are written in `__asm`, their loads and stores of variables included, against the bytes of all functions with a place
  as a whole a function of which more than half the bytes are such instructions
How a use is found: in a copy of the tree one instruction of each helper is exchanged for another of the same length and kind (a sine for a rounding). The compiler lays the helpers into the same
callers then, and every function keeps its length; where the two builds differ, a helper stands, and the byte says which. The tool proves that on each run: a function of another length, or a
difference that is none of the exchanges, is an error.
Another way of counting gives other numbers (1,547 uses in 577 functions, or 1,449 in 562): marks in front of each helper, `_emit` bytes, looked for in the compiled code. The compiler
decides by the number of instructions whether a helper goes into its caller, and marks are instructions, so some uses became calls. --marks 4 and --marks 8 repeat both: 1,540 in 578 and
1,457 in 566, and show what each lost.
Exit status: 0. 1 if the proof fails."""
import sys, re, struct, shutil, pathlib, collections, bisect, subprocess, concurrent.futures as cf
if any(a in ('-h', '--help') for a in sys.argv[1:]): sys.exit(__doc__)
R = pathlib.Path(__file__).resolve().parent.parent.parent
for p in ('tools/link', 'tools/xbox/behave', 'tools/xbox'): sys.path.insert(0, str(R / p))
import ours, ctext, importlib.util
from coff import plain
_s = importlib.util.spec_from_file_location('xbox_dis', R / 'tools/xbox/dis.py'); _d = importlib.util.module_from_spec(_s); _a = sys.argv; sys.argv = ['x', 'x']; _s.loader.exec_module(_d); sys.argv = _a      # Python has a module `dis` of its own
#          helper          its header       the instruction, what stands in the copy        (old byte, new byte)  the instructions of the helper in front of it and behind it
HELPERS = {'sgMathSinF': ('sg_math.h', 'fsin', 'frndint', (0xfe, 0xfc), 'fld', 'fstp'), 'sgMathCosF': ('sg_math.h', 'fcos', 'f2xm1', (0xff, 0xf0), 'fld', 'fstp'),
           'sgMathAtan2F': ('sg_math.h', 'fpatan', 'fyl2x', (0xf3, 0xf1), 'fld fld', 'fstp'), 'sgMathTanF': ('sg_math.h', 'fptan', 'fsincos', (0xf2, 0xfb), 'fld', 'fstp fstp'),
           'sgMathDivSqrtF': ('sg_math.h', 'rsqrtss xmm1, xmm1', 'rcpss xmm1, xmm1', (0x52, 0x53), 'movss movss', 'mulss movss'), 'itof': ('sg_math.h', 'cvtsi2ss xmm0, eax', 'cvtsi2sd xmm0, eax', (0xf3, 0xf2), 'mov', 'movss'),
           'ftoi4': ('sg_math.h', 'cvtss2si eax, xmm0', 'cvttss2si eax, xmm0', (0x2d, 0x2c), 'movss mulss', ''), 'sgMathClampF': ('sg_math.h', 'maxss xmm0, min', 'addss xmm0, min', (0x5f, 0x58), 'movss', 'minss movss'),
           'sgMathMaxF': ('sg_math.h', 'maxss xmm0, xmm1', 'mulss xmm0, xmm1', (0x5f, 0x59), 'movss movss', 'movss'), 'sgMathMinF': ('sg_math.h', 'minss xmm0, xmm1', 'maxss xmm0, xmm1', (0x5d, 0x5f), 'movss movss', 'movss'),
           'sgSqrt': ('sh4.h', 'fsqrt', 'fxam', (0xfa, 0xe5), 'fld', 'fstp'), 'ftoi': ('sh4.h', 'fsub ftoi_ofs', 'fsubr ftoi_ofs', (0x25, 0x2d), 'fld', 'fistp'),
           'floatExp': ('sh4.h', 'fscale', 'fprem', (0xfd, 0xf8), 'fld fmul fld frndint fsub fxch f2xm1 fadd', 'fstp fstp'), 'RoundF': ('sf_animecontrol.c', 'cvtss2si eax, f', 'cvttss2si eax, f', (0x2d, 0x2c), '', '')}
FILES = {'sg_math.h': 'include/sg_math.h', 'sh4.h': 'include/sh4.h', 'sf_animecontrol.c': 'src/sh4/sys/geometry/sf_animecontrol.c'}
bad = []
def helper_text(t, name):            # the helper's definition: from its name to the end of its body
    x = next((x for x in ctext.split(t)[0] if x.name == name), None)
    if not x: raise SystemExit(f'{name} is not where this tool looks for it: HELPERS must follow')
    return x.start, x.end
def copy(name, change):              # a copy of the tree with every helper changed
    C = R / 'work/xbox' / name; shutil.rmtree(C, ignore_errors=True); C.mkdir(parents=True); [shutil.copytree(R / 'xbox' / d, C / d) for d in ('src', 'include')]
    for i, (n, h) in enumerate(HELPERS.items()):
        p = C / FILES[h[0]]; t = p.read_text(errors='surrogateescape'); a, b = helper_text(t, n); p.write_text(t[:a] + change(i, n, h, t[a:b]) + t[b:], errors='surrogateescape')
    return C
def exchange(i, n, h, text):
    k = f'__asm {{ {h[1]} }}'
    if text.count(k) != 1: raise SystemExit(f'{n}: `{k}` stands {text.count(k)} times in it, not once: HELPERS must follow')
    return text.replace(k, f'__asm {{ {h[2]} }}')
def build(T):                        # -> {file: Obj}
    fs = sorted([*(T / 'src').rglob('*.c'), *(T / 'src').rglob('*.cpp')])
    with cf.ThreadPoolExecutor(4) as ex: return dict(zip([f.relative_to(T).as_posix() for f in fs], ex.map(lambda f: ours.compile_file(f, tree=T), fs)))
def code(o):                         # -> {function: its bytes, the links as zeros}
    out = {}
    for y in o.symbols:
        if not (y and y.type == 0x20 and y.sec > 0): continue
        x = o.sections[y.sec - 1]; end = min([z.value for z in o.symbols if z and z.sec == y.sec and z.type == 0x20 and z.value > y.value] + [x.size]); out[plain(y.name)] = x.data[y.value:end]
    return out
N = ours.names(); GEN = collections.defaultdict(dict)
for l in (R / 'tools/xbox/generated.tsv').read_text().splitlines():
    if l.startswith('0x'): q = l.split('\t'); GEN[q[1]][q[2]] = int(q[0], 16)
def placed(rel): return {**{n: v[0] for n, v in N['lines'].get('xbox/' + rel, {}).items()}, **GEN['xbox/' + rel]}
def blocks():                        # the `__asm { }` blocks of several lines: {(file, function): bytes}, by the compiler's own listing, which puts each line of the source in front of its instructions
    out = {}
    for f in sorted([*(R / 'xbox/src').rglob('*.c'), *(R / 'xbox/src').rglob('*.cpp')]):
        T = f.read_text(errors='replace'); rel = f.relative_to(R / 'xbox').as_posix(); q = ctext.quiet(T); spans = [(q.count('\n', 0, m.start()) + 1, q.count('\n', 0, m.end()) + 1) for m in re.finditer(r'__asm\s*\{[^{}]*\n[^{}]*\}', q)]
        if not spans: continue
        lst = R / 'build/xbox/asmcount' / (f.stem + '.cod'); lst.parent.mkdir(parents=True, exist_ok=True); cl = next(p for p in ours.BIN.iterdir() if p.name.lower() == 'cl.exe'); fl = (re.search(r'^// FLAGS (.*)', T, re.M) or [0, ''])[1].split()
        subprocess.run([str(ours.WIBO), str(cl), '/nologo', '/c', *ours.FLAGS, *fl, '/FAcs', f'/Fa{lst.relative_to(R)}', '/Ixbox/include', '/I' + str(f.parent.relative_to(R)), '/Itoolchain/msvc7.1/Include', '/Itoolchain/msvc7.0/Include', f'/Fo{lst.with_suffix(".obj").relative_to(R)}', str(f.relative_to(R))], cwd=R, capture_output=True)
        fn = None; line = 0; here = False
        for l in lst.read_text(errors='replace').split('\n'):
            m = re.match(r'(\S+)\s+PROC', l)
            if m: fn = plain(m[1])
            m = re.match(r'; File (.*)', l)
            if m: here = m[1].strip().replace('\\', '/').lower().endswith(f.name.lower())
            m = re.match(r'; (\d+)\s+:', l)
            if m: line = int(m[1])
            m = re.match(r'\s+[0-9a-f]{5}\t((?:[0-9a-f]{2} ?)+)', l) or re.match(r'\t((?:[0-9a-f]{2} ?)+)\t', l)
            if m and fn and here and any(a <= line <= b for a, b in spans): out[(rel, fn)] = out.get((rel, fn), 0) + len(m[1].split())
    return out
def count(O, C):
    """-> uses [(place, file, function, helper, bytes)], sizes {place: bytes}"""
    uses = []; sizes = {}; PAIR = {h[3]: n for n, h in HELPERS.items() if n not in ('ftoi4', 'RoundF')}
    for rel, o in O.items():
        P = placed(rel); a, b = code(o), code(C[rel])
        for fn, at in P.items():
            if at in sizes or fn not in a: continue
            x, y = a[fn], b.get(fn); sizes[at] = len(x.rstrip(b'\x90'))
            if y is None or len(x) != len(y): bad.append(f'{fn} in {rel}: {len(x)} bytes, with the instructions exchanged {y and len(y)}: the exchange has changed what the compiler does'); continue
            D = [i for i in range(len(x)) if x[i] != y[i]]
            if not D: continue
            ins = _d.dis(x); L = [i for i, _ in ins] + [len(x)]
            for i in D:
                k = bisect.bisect_right(L, i) - 1; t = lambda j: ins[j][1].split()[0]; n = PAIR.get((x[i], y[i])) or ('RoundF' if (x[i], y[i]) == (0x2d, 0x2c) and '[' in ins[k][1] else 'ftoi4' if (x[i], y[i]) == (0x2d, 0x2c) else None)
                if not n: bad.append(f'{fn} in {rel}: +{i:#x} differs ({x[i]:02x}, {y[i]:02x}) and is none of the exchanges'); continue
                f, g = HELPERS[n][4].split(), HELPERS[n][5].split(); have = [t(j) for j in range(k - len(f), k + len(g) + 1) if j != k]
                if have != f + g: bad.append(f'{fn} in {rel}: +{i:#x} {n}: the instructions round it are {" ".join(have)}'); continue
                uses.append((at, rel, fn, n, L[k + len(g) + 1] - L[k - len(f)]))
    return uses, sizes
def main():
    global bad
    O = build(R / 'xbox')
    if '--marks' in sys.argv:        # what marks of n instructions do to the count
        k = int(sys.argv[sys.argv.index('--marks') + 1]); T = copy('asm-marks', lambda i, n, h, t: t.replace('__asm {', ''.join(f'__asm {{ _emit {v:#04x} }} ' for v in ([0xf1, 0xf1, i + 1, 0xf1] + [0xf1] * (k - 4))) + '__asm {', 1)); M = build(T); C = collections.Counter(); per = set(); less = collections.Counter()
        X = build(copy('asm-exchanged', exchange)); U, S = count(O, X); mine = collections.Counter((u[0], u[3]) for u in U); names = list(HELPERS); done = set()
        for rel, o in M.items():
            b = code(o)
            for fn, at in placed(rel).items():
                if at in done or fn not in b: continue
                done.add(at)
                for m in re.finditer(rb'\xf1\xf1(.)\xf1' + b'\xf1' * (k - 4), b[fn], re.S): n = names[m[1][0] - 1]; C[(at, n)] += 1; per.add(at)
        print(f'with marks of {k} instructions: {sum(C.values())} uses in {len(per)} functions'); d = collections.Counter()
        for q in C.keys() | mine.keys(): d[q[1]] += C[q] - mine[q]
        print('against the count without marks: ' + (', '.join(f'{n} {v:+}' for n, v in d.most_common() if v) or 'the same')); shutil.rmtree(T); shutil.rmtree(R / 'work/xbox/asm-exchanged'); return 0
    T = copy('asm-exchanged', exchange); uses, sizes = count(O, build(T)); shutil.rmtree(T); B = {placed(f)[n]: (f, n, z) for (f, n), z in blocks().items()}
    per = collections.defaultdict(list); [per[u[0]].append(u) for u in uses]; at = per.keys() | B.keys(); asm = {a: sum(u[4] for u in per.get(a, [])) + (B[a][2] if a in B else 0) for a in at}; name = lambda a: per[a][0][2] if per.get(a) else B[a][1]
    total = sum(sizes.values()); C = collections.Counter(u[3] for u in uses); Z = collections.Counter()
    for u in uses: Z[u[3]] += u[4]
    if '-l' in sys.argv:
        for a in sorted(at): print(f'{a:#010x} {name(a)}: {asm[a]} of {sizes[a]} bytes; ' + ', '.join(f'{n} {k}' for n, k in collections.Counter(u[3] for u in per.get(a, [])).most_common()) + (' a block' if a in B else ''))
    print(f'inline assembly: {len(uses) + len(B)} uses ({len(uses)} of helpers, {len(B)} blocks) in {len(at)} of the {len(sizes)} functions with a place of their own (identical functions count once)')
    print(f'bytes: {sum(asm.values())} of {total} = {100 * sum(asm.values()) / total:.2f}%')
    for n, k in C.most_common(): print(f'  {n:15} {k:5} uses in {len({u[0] for u in uses if u[3] == n}):4} functions, {Z[n]:6} bytes')
    print(f'  {"blocks":15} {len(B):5} uses in {len(B):4} functions, {sum(z for _, _, z in B.values()):6} bytes'); no = [n for n in HELPERS if n not in C]
    if no: print('  used nowhere: ' + ', '.join(no))
    W = sorted(a for a in at if 2 * asm[a] > sizes[a]); print(f'functions that are assembly for more than half: {len(W)}, {sum(sizes[a] for a in W)} bytes: ' + ', '.join(f'{name(a)} ({asm[a]} of {sizes[a]})' for a in W))
    for x in bad: print('WRONG  ' + x)
    return bool(bad)
if __name__ == '__main__': sys.exit(main())
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
