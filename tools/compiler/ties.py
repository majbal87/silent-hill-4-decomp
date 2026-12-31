"""ties.py <file.c> <function> [old=new ...]: on what a tie hangs (bin_tie). A tie: the bytes turn over when one unused declaration is put in front of the file.
The rule (point 1 measured with small files, 2 and 3 read from C2.DLL, 4 seen in the four functions; right for 64 real builds of each of the four ties, docs/open-functions.md):
1. The first pass numbers every NAME in a file from the first line of the first header on: this is the name's key. One for each variable, typedef,
   tag, member, enumerator, label, function and text; a function's declaration also one for each parameter's type (`void` too) and one for each
   parameter's name; `#define` nothing. So every line of every header counts.
2. The register allocator puts the constants and addresses that a function uses into 64 lists: a number by value mod 64, a name by key mod 64.
   They have numbers 1, 2, 3 ... in the order the function mentions them.
3. Those not worth a register give their numbers back, list 0 first, list 63 last. The function's variables then take them, the one given back
   last first; when none is left, new ones.
4. Where two things are equal otherwise, the order of their numbers decides: which of two loads comes first (the smaller number), which of two
   variables gets which place on the stack.
So a key counts only mod 64, and only its order against the constants. This tool prints the lists, the variables' numbers, and for each pair of the
first variables for which of 0..63 more names in front the first has the smaller number ('<') or the larger ('>')."""
import sys
if __name__=='__main__' and len(sys.argv)<3: sys.exit(__doc__)
import sys, re, pathlib; sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))      # python3 -I leaves this folder out
from exprs import log
def read(src, fn, reps=()):
    on = False; C = []; V = []
    for l in log('bin_tie', src, reps):
        if l.startswith('@T '): on = l.split()[1].lstrip('_').split('@')[0] == fn
        elif on and l.startswith('@C '):
            v = l.split(); C.append(dict(list=int(v[1]), turn=int(v[2]), name=v[9] if v[3] == 'name' else None, value=int(v[4], 16), id=int(v[6]), free=v[8] == '1'))
        elif on and l.startswith('@V '): v = l.split(); V.append((v[2].lstrip('_'), int(v[1])))
    return C, V
def numbers(C, n, more=0, keys=None):
    """the numbers the first n variables get with `more` names in front, or with other keys {name: key}"""
    T = [[] for _ in range(64)]
    for c in sorted(C, key=lambda c: c['turn']): T[((keys or {}).get(c['name'], c['value'] + more) if c['name'] else c['value']) & 63].insert(0, c)
    free = [c['id'] for b in T for c in b if c['free']]; new = max([c['id'] for c in C] + [0]) + 1; out = []
    for _ in range(n):
        if free: out.append(free.pop())
        else: out.append(new); new += 1
    return out
if __name__ == '__main__':
    C, V = read(sys.argv[1], sys.argv[2], [tuple(x.split('=', 1)) for x in sys.argv[3:]])
    if not C: sys.exit('no such function in the file, or it is put inline everywhere')
    for c in C: print(f"list {c['list']:2d}  number {c['id']:3d}  {'given back' if c['free'] else 'kept      '}  " + (f"{c['name'][:60]} (key {c['value']})" if c['name'] else f"the number {c['value']:#x}"))
    assert numbers(C, len(V)) == [v[1] for v in V], 'the rule does not give the numbers the compiler gave: the rule is wrong here'
    print('variables:', ', '.join(f'{n} {i}' for n, i in V)); k = min(len(V), sum(c['free'] for c in C) + 1); N = [numbers(C, k, m) for m in range(64)]
    for a in range(k):
        for b in range(a + 1, k):
            s = ''.join('<' if x[a] < x[b] else '>' for x in N)
            if len(set(s)) > 1: print(f'{V[a][0]:>20s} : {V[b][0]:20s} {s}')
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
