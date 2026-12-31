"""state.py <run A> <run B>: did the two programs do the same, wherever the emulator stopped them for a moment? It reads the emulator's log (<run>.log, made by pair.sh). Compared, stop by
stop: which function it was, who called it, what was handed in, and the bytes of the variables below.
  at 0x1318d0                Henry's own function, once a frame: so the variables are compared in every frame in which he is there
  at 0x55bc0 and 0x55c30     EnemyBattleReduceHP and EnemyBattleReduceHPOnly: every loss of life of every enemy, with the amount
  at 0x2f180, 0x49e30 and 0x164fd0: DrawPartNoLight, EilMakeCursedTexture and PackedFileGetInfo: how often each is called
Printed: how many differ and the first that does; the damage done to enemies; how often each of these three functions was called.
A program made by tools/xbox/link/free.py has the game at other addresses: then <run>.tsv, free.py's list of them, lies beside the log (pair.sh puts it there), and every address of such a program,
also of a caller and of what is handed in, is turned into the original's before anything is compared: a place in a function or variable into the same place of it there. Of one that you changed only
the beginning is turned, because behind it nothing says which place is the same. An address that the list does not have stays as it is, and so differs.
  state.py --points <list.tsv> 1318d0,cb5020:c ...      turns the original's addresses into those of the program that the list belongs to, for the emulator's XERMU_BREAK and XERMU_BREAK_MEM
What it does not see: what an enemy does without being hurt, but for what the pictures show.
Exit status: 0 the same. 1 not so."""
import sys, os, struct, bisect
THREE = {'0x0002F180': 'DrawPartNoLight', '0x00049E30': 'EilMakeCursedTexture', '0x00164FD0': 'PackedFileGetInfo'}; HURT = ('0x00055BC0', '0x00055C30'); HENRY = '0x001318D0'
HANDED = {'0x00055BC0': 2, '0x00055C30': 2, '0x0002F180': 1, '0x00049E30': 1, '0x00164FD0': 4}      # how many words are handed in: behind them on the stack lies what is left of other calls
class Moved:
    """free.py's list: where each function and variable is in its program, and where the original has it"""
    def __init__(s, path):
        L = [l.split('\t') for l in open(path).read().splitlines()[1:]]; s.rows = [(int(q[0], 16), int(q[1]), int(q[2], 16)) for q in L if q[0] and q[2] and q[3] == 'the same']
        s.rows += [(int(q[0], 16), 1, int(q[2], 16)) for q in L if q[0] and q[2] and q[3] == 'changed']      # one byte long: its beginning
        s.new = sorted(s.rows); s.old = sorted((g, n, a) for a, n, g in s.rows); s.changed = {int(q[2], 16): q[4] for q in L if q[2] and q[3] == 'changed'}
    @staticmethod
    def find(L, v):
        i = bisect.bisect_right(L, (v, 1 << 40)) - 1
        while i >= 0 and v >= L[i][0]:      # small things can stand at the same place (functions made one): the first that holds it
            if v < L[i][0] + L[i][1]: return L[i][2] + v - L[i][0]
            if v - L[i][0] > 0x200000: break
            i -= 1
        return None
    def back(s, v): return v if (w := s.find(s.new, v)) is None else w
def read(p):
    """-> [(function, [who called it, what was handed in], {address: bytes})]"""
    out = []; M = Moved(p + '.tsv') if os.path.exists(p + '.tsv') else None; memo = {}
    def was(w):
        if M is None: return w
        if w not in memo: memo[w] = '%08X' % M.back(int(w, 16))
        return memo[w]
    for l in open(p + '.log', errors='replace'):
        if l.startswith('[break] 0x'): out.append(('0x' + was(l[10:18]), [], {}))
        elif l.startswith('[break]   stack') and out: out[-1][1].extend(was(w) for w in l.split(':', 1)[1].split()[:1 + HANDED.get(out[-1][0], 0)])
        elif l.startswith('[break]   mem 0x') and out: a, b = l[16:].split(':'); out[-1][2][was(a)] = b.strip()
    return out
num = lambda r, a, f: struct.unpack('<%d%s' % (len(r[a].split()) // 4, f), bytes.fromhex(r[a])); real = lambda w: struct.unpack('<f', struct.pack('<I', int(w, 16)))[0]
def show(s):
    at, stack, r = s; stage, scene = num(r, '00F9BED0', 'i')
    return 'frame %d, stage %d scene %d, life %.1f, at %s, enemies killed %d' % (num(r, '00FA0224', 'i')[0], stage, scene, num(r, '00CB4FE8', 'f')[0], tuple(round(x) for x in num(r, '00CB5020', 'f')), num(r, '00F9C004', 'i')[0]) \
        + ('' if at == HENRY else f'; in {THREE.get(at, "the damage to an enemy")}, called from {stack[0]} with {" ".join([stack[1], "%.4f" % real(stack[2])] if at in HURT else stack[1:])}')
if len(sys.argv) == 4 and sys.argv[1] == '--points':
    M = Moved(sys.argv[2]); out = []
    for w in sys.argv[3].split(','):
        a, _, n = w.partition(':'); v = M.find(M.old, int(a, 16))
        if v is None:
            g = max((g for g in M.changed if g <= int(a, 16)), default=None)
            sys.exit(f'{sys.argv[2]} does not say where the program has {a}' + (f'. The last thing that begins in front of it there is {M.changed[g]}, which you changed: only its beginning, {g:x}, can be named' if g is not None and not any(g < o[0] <= int(a, 16) for o in M.old) else ''))
        out.append('%x' % v + (':' + n if n else ''))
    print(','.join(out)); sys.exit(0)
if len(sys.argv) != 3: sys.exit(__doc__)
A, B = read(sys.argv[1]), read(sys.argv[2]); n = min(len(A), len(B)); d = [i for i in range(n) if A[i] != B[i]]; fa, fb = ([s for s in L if s[0] == HENRY] for L in (A, B)); k = min(len(fa), len(fb)); f = [i for i in range(k) if fa[i] != fb[i]]
print(f'state: {len(fa)} and {len(fb)} frames, {len(f)} of {k} differ; {len(A)} and {len(B)} stops in all, {len(d)} of {n} differ')
if fa: print('  first:', show(fa[0])); print('  last: ', show(fa[-1])); print('  least life: %.1f' % min(num(s[2], '00CB4FE8', 'f')[0] for s in fa))
if d: print('  the first that differs:'); print('    A', show(A[d[0]])); print('    B', show(B[d[0]]))
ha, hb = ([round(real(s[1][2]), 4) for s in L if s[0] in HURT] for L in (A, B)); print(f'  damage to enemies, {len(ha)} and {len(hb)} times' + (', the same' if ha == hb else ', NOT THE SAME') + (f': {", ".join(map(str, ha[:8]))}{" ..." if len(ha) > 8 else ""}' if ha else '') + (f' against {", ".join(map(str, hb[:8]))}{" ..." if len(hb) > 8 else ""}' if ha != hb else ''))
for a, name in THREE.items(): print(f'  calls of {name}: {sum(s[0] == a for s in A)} and {sum(s[0] == a for s in B)}')
print('state: THE SAME' if not d and len(A) == len(B) and A else 'state: NOT THE SAME' if A or B else 'state: nothing was written, so nothing was compared'); sys.exit(bool(d) or len(A) != len(B) or not A)
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
