"""state.py <run A> <run B>: did the two programs do the same, wherever the emulator stopped them for a moment? It reads the emulator's log (<run>.log, made by pair.sh). Compared, stop by
stop: which function it was, who called it, what was handed in, and the bytes of the variables below.
  at 0x1318d0                Henry's own function, once a frame: so the variables are compared in every frame in which he is there
  at 0x55bc0 and 0x55c30     EnemyBattleReduceHP and EnemyBattleReduceHPOnly: every loss of life of every enemy, with the amount
  at 0x2f180, 0x49e30 and 0x164fd0: DrawPartNoLight, EilMakeCursedTexture and PackedFileGetInfo. They did not give the original's bytes when the runs of docs/xbox/first-run.md were made; today they do
Printed: how many differ and the first that does; the damage done to enemies; how often each of these three functions was called.
What it does not see: what an enemy does without being hurt, but for what the pictures show.
Exit status: 0 the same. 1 not so."""
import sys, struct
THREE = {'0x0002F180': 'DrawPartNoLight', '0x00049E30': 'EilMakeCursedTexture', '0x00164FD0': 'PackedFileGetInfo'}; HURT = ('0x00055BC0', '0x00055C30'); HENRY = '0x001318D0'
HANDED = {'0x00055BC0': 2, '0x00055C30': 2, '0x0002F180': 1, '0x00049E30': 1, '0x00164FD0': 4}      # how many words are handed in: behind them on the stack lies what is left of other calls
def read(p):
    """-> [(function, [who called it, what was handed in], {address: bytes})]"""
    out = []
    for l in open(p + '.log', errors='replace'):
        if l.startswith('[break] 0x'): out.append((l[8:18], [], {}))
        elif l.startswith('[break]   stack') and out: out[-1][1].extend(l.split(':', 1)[1].split()[:1 + HANDED.get(out[-1][0], 0)])
        elif l.startswith('[break]   mem 0x') and out: a, b = l[16:].split(':'); out[-1][2][a] = b.strip()
    return out
num = lambda r, a, f: struct.unpack('<%d%s' % (len(r[a].split()) // 4, f), bytes.fromhex(r[a])); real = lambda w: struct.unpack('<f', struct.pack('<I', int(w, 16)))[0]
def show(s):
    at, stack, r = s; stage, scene = num(r, '00F9BED0', 'i')
    return 'frame %d, stage %d scene %d, life %.1f, at %s, enemies killed %d' % (num(r, '00FA0224', 'i')[0], stage, scene, num(r, '00CB4FE8', 'f')[0], tuple(round(x) for x in num(r, '00CB5020', 'f')), num(r, '00F9C004', 'i')[0]) \
        + ('' if at == HENRY else f'; in {THREE.get(at, "the damage to an enemy")}, called from {stack[0]} with {" ".join([stack[1], "%.4f" % real(stack[2])] if at in HURT else stack[1:])}')
if len(sys.argv) != 3: sys.exit(__doc__)
A, B = read(sys.argv[1]), read(sys.argv[2]); n = min(len(A), len(B)); d = [i for i in range(n) if A[i] != B[i]]; fa, fb = ([s for s in L if s[0] == HENRY] for L in (A, B)); k = min(len(fa), len(fb)); f = [i for i in range(k) if fa[i] != fb[i]]
print(f'state: {len(fa)} and {len(fb)} frames, {len(f)} of {k} differ; {len(A)} and {len(B)} stops in all, {len(d)} of {n} differ')
if fa: print('  first:', show(fa[0])); print('  last: ', show(fa[-1])); print('  least life: %.1f' % min(num(s[2], '00CB4FE8', 'f')[0] for s in fa))
if d: print('  the first that differs:'); print('    A', show(A[d[0]])); print('    B', show(B[d[0]]))
ha, hb = ([round(real(s[1][2]), 4) for s in L if s[0] in HURT] for L in (A, B)); print(f'  damage to enemies, {len(ha)} and {len(hb)} times' + (', the same' if ha == hb else ', NOT THE SAME') + (f': {", ".join(map(str, ha[:8]))}{" ..." if len(ha) > 8 else ""}' if ha else '') + (f' against {", ".join(map(str, hb[:8]))}{" ..." if len(hb) > 8 else ""}' if ha != hb else ''))
for a, name in THREE.items(): print(f'  calls of {name}: {sum(s[0] == a for s in A)} and {sum(s[0] == a for s in B)}')
print('state: THE SAME' if not d and len(A) == len(B) and A else 'state: NOT THE SAME' if A or B else 'state: nothing was written, so nothing was compared'); sys.exit(bool(d) or len(A) != len(B) or not A)
