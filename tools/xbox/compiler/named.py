"""named.py <xbox/src/file.c> <function> [--text form.c] [-a]: our instructions with the compiler's names of the stack places (its /Fa listing) beside the Xbox
program's with places counted from the frame's lower end, and at the end which variable has which place in the Xbox program. -a: also the instructions."""
import sys
if __name__ == '__main__' and len(sys.argv) < 3: sys.exit(__doc__)
import sys, re, subprocess, pathlib, difflib, collections
A = sys.argv[1:]; sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent.parent))
import trial
sys.argv = [sys.argv[0], 'x', 'x']; import places
from dis import dis
c = trial.Case(A[0], A[1]); f = pathlib.Path(A[A.index('--text') + 1]).read_text().rstrip('\n') if '--text' in A else c.func; R = trial.R; t = trial.tmp(); g = t / f'named{c.sfx}'
g.write_text(c.make(f), errors='surrogateescape')
subprocess.run([str(trial.W), trial.CL, '/nologo', '/c', *trial.FLAGS, *c.flags, '/Ixbox/include', f'/I{c.path.parent.relative_to(R)}', '/Itoolchain/msvc7.1/Include', '/Itoolchain/msvc7.0/Include', f'/Fa{t.relative_to(R)}/', f'/Fo{t.relative_to(R)}/', str(g.relative_to(R))], cwd=R, capture_output=True)
s = (t / 'named.asm').read_text(errors='replace'); m = re.search(r'((?:^\S+ = -?\d+\s*; size = \d+\n)+)(\S+)\s+PROC(?:(?!ENDP).)*?ENDP', s[s.rindex('\n', 0, s.index('; size =')) if '; size =' in s else 0:], re.M | re.S)
P = [x for x in re.finditer(r'((?:^\S+ = -?\d+\s*; size = \d+\n)+)(\S+)\s+PROC(.*?)^\2\s+ENDP', s, re.M | re.S) if trial.plain(x[2]) == c.fn]
if not P: sys.exit('the function is not in the listing, or has no stack')
var = {a: (int(b), int(k)) for a, b, k in re.findall(r'^(\S+) = (-?\d+)\s*; size = (\d+)', P[0][1], re.M)}
O = [re.sub(r'\s+', ' ', l.split(';')[0]).strip() for l in P[0][3].split('\n')]; O = [l for l in O if l and not l.endswith(':') and not re.match(r'NEAR\b|\$|npad|ALIGN|PUBLIC|\S+ (ENDS|SEGMENT)|D[BD] ', l)]
r = c.build([c.make(f)])[0]; ours = bytearray(r[0])
for off, q, k in r[1]: ours[off:off + 4] = b'\x99\x99\x99\0'
X, Y = places.slots(dis(bytes(ours))), places.slots(dis(c.game)); X = [x for x in X if not re.match(r'nop|lea (\w+), \[\1\]$|lea esp, \[S', x[1])] if len(X) != len(O) else X
def norm(x): x = re.sub(r'^(j\w+|call) .*', r'\1', re.sub(r'\b0x[0-9a-f]{5,}\b', 'LINK', x)); x = re.sub(r'(\[e\w\w) \+ LINK\]|(\[e\w\w)\](?=$|,)', r'\1\2]', x); return re.sub(r'\[S[^\]]*\]', '[S]', x)
T = collections.Counter(); k = min(len(X), len(O))
if len(X) != len(O): print(f'the listing has {len(O)} instructions, the code {len(X)}: names may be off')
for tag, i, j, a, b in difflib.SequenceMatcher(None, [norm(x[1]) for x in X[:k]], [norm(x[1]) for x in Y], autojunk=False).get_opcodes():
    for z in range(max(j - i, b - a)):
        l = O[i + z] if i + z < j else ''; q = Y[a + z][1] if a + z < b else ''
        if '-a' in A: print(f'{" " if tag == "equal" else "!"} {l:62} | {q}')
        if tag == 'equal':
            v = re.search(r'([_$t][\w$]*)(?:\+\d+)?\[(?:esp|ebp|e\w\w\+esp|esp\+e\w\w(?:\*\d)?)', l); w = re.search(r'\[S([+-]0x[0-9a-f]+)', q); u = re.search(r'\[S([+-]0x[0-9a-f]+)', X[i + z][1]); d = re.search(re.escape(v[1]) + r'\+(\d+)\[', l) if v else None
            if v and w and u: T[v[1], int(u[1], 16) - (int(d[1]) if d else 0), int(w[1], 16) - (int(d[1]) if d else 0)] += 1
print('variable, size, our place, the Xbox\'s, how often')
for (v, a, b), n in sorted(T.items(), key=lambda x: x[0][1:]): print(f'  {v:24} {var.get(v, (0, 0))[1]:4}  S{a:+#x} -> S{b:+#x}  {n}{"" if a == b else "   *"}')
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
