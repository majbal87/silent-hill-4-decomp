"""places.py <xbox/src/file.c> <function> [-s] [--text form.c]: the stack of one function of the Xbox tree. Differences with stack places left out, and with -s a table
of which of our places is which of the game's. Places are counted from the frame's lower end, pushes followed (S+0x10), so a pushed argument does not
shift them; a place at or above the size of the frame is a register that was saved, the return address or a parameter.
--text: a file with another wording of the function (what mutate.py and variants.py write) in place of the source's.
places.py <address> <bytes>: the game's instructions with every [esp + x] turned into its place in the frame (tools/compiler/slots.py for the Xbox)."""
import sys
if __name__ == '__main__' and len(sys.argv) < 3: sys.exit(__doc__)
import sys, re, pathlib, difflib, collections
A = sys.argv[1:]; sys.argv = [sys.argv[0], 'x', 'x']; sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
import trial
from dis import dis
def slots(L):
    """[(address, text)] -> the texts with [esp + x] as [S+x]; S: esp behind the first `sub esp`"""
    out = []; sp = 0; low = None; know = {}
    for a, x in L:
        x = x.split(' #')[0]; sp = know.pop(a, sp)
        def fix(m):
            q = int(m[2] or '0', 0) + sp - (low or 0); return f'[S{q:+#x}{m[1] or ""}]'
        y = re.sub(r'\[esp((?: \+ e\w\w(?:\*\d)?)?)(?: \+ (0x[0-9a-f]+|\d+))?\]', fix, x); y = re.sub(r'\[(e\w\w) \+ esp(?: \+ (0x[0-9a-f]+|\d+))?\]', lambda m: f'[S{int(m[2] or "0", 0) + sp - (low or 0):+#x} + {m[1]}]', y); out.append((a, y))
        if x.startswith('push'): sp -= 4
        elif x.startswith('pop'): sp += 4
        m = re.match(r'(add|sub) esp, (-?0x[0-9a-f]+|-?\d+)', x)
        if m:
            sp += int(m[2], 0) * (1 if m[1] == 'add' else -1)
            if low is None and m[1] == 'sub': low = sp
        if low is None and re.match(r'push ecx', x) and len(out) < 3: low = sp
        m = re.match(r'j\w+ (0x[0-9a-f]+|\d+)', x)
        if m and int(m[1], 0) > a: know.setdefault(int(m[1], 0), sp)
    return out
if __name__ == '__main__':
    if re.fullmatch(r'(0x)?[0-9a-fA-F]+', A[0]):
        a = int(A[0], 16)
        for at, s in slots(dis(trial.X.rd(a, int(A[1], 0)), a)): print(f'{at:08x}  {s}')
        sys.exit()
    c = trial.Case(A[0], A[1]); f = pathlib.Path(A[A.index('--text') + 1]).read_text().rstrip('\n') if '--text' in A else c.func; r = c.build([c.make(f)])[0]
    if r[0] is None: sys.exit(r[1])
    ours = bytearray(r[0]); g = c.game
    for off, t, k in r[1]: ours[off:off + 4] = b'\x99\x99\x99\0'
    def norm(x, place=True):
        x = re.sub(r'^(j\w+|call) .*', r'\1', re.sub(r'\b0x[0-9a-f]{5,}\b', 'LINK', x)); x = re.sub(r'(\[e\w\w) \+ LINK\]|(\[e\w\w)\](?=$|,)', r'\1\2]', x); return re.sub(r'\[S[^\]]*\]', '[S]', x) if place else x
    P, Q = slots(dis(bytes(ours))), slots(dis(g)); p, q = [norm(x) for _, x in P], [norm(x) for _, x in Q]; m = difflib.SequenceMatcher(None, p, q, autojunk=False); T = collections.Counter(); n = 0
    print(f'{A[1]}: ours {len(r[0])} bytes, {len(P)} instructions; the Xbox {len(g)}, {len(Q)}; with stack places left out {sum(b.size for b in m.get_matching_blocks())} the same')
    for t, i, j, k, l in m.get_opcodes():
        if t == 'equal':
            for x, y in zip(P[i:j], Q[k:l]):
                for v, w in zip(re.findall(r'\[S[^\]]*\]', x[1]), re.findall(r'\[S[^\]]*\]', y[1])): T[v, w] += 1
            continue
        print(f'-- {P[i][0] if i < len(P) else 0:#x} / {Q[k][0] + c.addr if k < len(Q) else 0:#x}')
        for z in range(max(j - i, l - k)): print(f'  {P[i + z][1] if i + z < j else "":50}| {Q[k + z][1] if k + z < l else ""}')
    if '-s' in A:
        print('our place -> the Xbox\'s, how often')
        for (v, w), z in sorted(T.items(), key=lambda x: int(re.match(r'\[S([+-]0x[0-9a-f]+)', x[0][0])[1], 16)): print(f'  {v:16} -> {w:16} {z}{"" if v == w else "   *"}')
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
