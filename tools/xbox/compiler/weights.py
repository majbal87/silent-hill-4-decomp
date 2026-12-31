"""weights.py <xbox/src/file.c> <function> [--text form.c] [-b] [-r N] : what the register allocator of compiler 7.1 sees in one function (a reading
copy of its own in work/xbox/compiler/weights; the real compiler alone proves a match). The rule is 7.0's (docs/how-to-do-a-file.md, "Registers"):
priority = for each block (mentions x N x W), less N x W for every block the value lives through without a mention; N = how many values want a register
in the block, W = 2 to the power of the loop depth. They are served by falling priority, at a tie the larger key first; each takes the first of
eax ecx edx esi edi ebx ebp that is free over its whole life.
Prints, round by round, the values in the order they are served: name, priority, mentions, what was free, the register, and what each block gave
(b3:+12). -b: also every block with its source lines and instructions. -r N: one round only."""
import sys
if __name__ == '__main__' and len(sys.argv) < 3: sys.exit(__doc__)
import sys, re, pathlib
HERE = pathlib.Path(__file__).resolve().parent
sys.path.insert(0, str(HERE)); sys.path.insert(1, str(HERE.parent)); sys.path.insert(2, str(HERE.parent.parent))
import trial, order
REG = {1: 'eax', 2: 'ecx', 3: 'edx', 4: 'ebx', 5: 'esp', 6: 'ebp', 7: 'esi', 8: 'edi'}
regs = lambda m: ' '.join(REG[k] for k in (1, 2, 3, 7, 8, 4, 6) if m >> k & 1)
def rounds(L):
    """[{cls, blocks: [{ptr, N, W, ins: [(line, op, text)], refs: {id: mentions}, thru: [id]}], served: [value], aside: [(why, value)], all: [value]}]"""
    S = []; cur = None; b = None
    def value(t):
        m = re.match(r'id(\d+) prio(-?\d+) key(\d+) w(-?\d+) refs(-?\d+) f5=(\w+) sk(-?\d+) (.*) free(\w+) b(\w+)-(\w+)', t)
        return dict(id=int(m[1]), prio=int(m[2]), key=int(m[3]), w=int(m[4]), refs=int(m[5]), f5=int(m[6], 16), sk=int(m[7]), name=m[8].replace('name=', ''), free=int(m[9], 16), first=m[10], last=m[11], reg=None)
    def new(cls=None): S.append(dict(cls=cls, blocks=[], served=[], aside=[], all=[])); return S[-1]
    for l in L:
        k = l[:3]
        if l.startswith('@round'): cur = None
        elif k == '@B ':
            m = re.match(r'@B (\w+) cls(\d+) N(\d+) W(\d+)', l)
            if cur is None or cur['cls'] != int(m[2]) or cur['served'] or any(x['ptr'] == m[1] for x in cur['blocks']): cur = new(int(m[2]))
            b = dict(ptr=m[1], N=int(m[3]), W=int(m[4]), ins=[], refs={}, thru=[]); cur['blocks'].append(b)
        elif k == '@I ': m = re.match(r'@I line(\d+) op(\w+) (.*)', l); b['ins'].append((int(m[1]), int(m[2], 16), m[3].strip()))
        elif k in ('@1 ', '@2 '):
            m = re.match(r'@. id(\d+) s(-?\d+) f6=(\w+)', l)
            if k == '@1 ' or int(m[3], 16) & 0x10: b['refs'][int(m[1])] = int(m[2])
            else: b['thru'].append(int(m[1]))
        elif k == '@L ': (cur or new())['served'].append(value(l[3:]))
        elif k == '@H ': (cur or new())['all'].append(value(l[3:]))
        elif k == '@X ': (cur or new())['aside'].append((l[3:6], value(l[7:])))
        elif k == '@R ':
            m = re.match(r'@R id(\d+) reg(\d+)', l)
            for x in reversed(cur['served'] if cur else []):
                if x['id'] == int(m[1]): x['reg'] = int(m[2]); break
    return S
def gave(r, i):
    o = []
    for k, b in enumerate(r['blocks']):
        nw = b['N'] * b['W']
        if i in b['refs']: o.append(f'b{k}:{b["refs"][i] * nw:+d}')
        elif i in b['thru']: o.append(f'b{k}:{-nw:+d}')
    return ' '.join(o)
def show(S, blocks=False, only=None):
    for n, r in enumerate(S):
        if only is not None and n != only or r['cls'] == 6: continue
        print(f'round {n}: {len(r["blocks"])} blocks')
        N = {}
        for x in r['all'] + r['served'] + [v for _, v in r['aside']]: N[x['id']] = x['name'] if x['name'] != '-' else f'v{x["id"]}'
        nm = lambda t: re.sub(r'\bv(\d+)(\*?)(:[^ ]*)?', lambda m: f'{N.get(int(m[1]), "?")}<{m[1]}>' if N.get(int(m[1]), 'v')[:1] != 'v' else f'v{m[1]}', t)
        if blocks:
            for k, b in enumerate(r['blocks']):
                print(f'  block {k}: N {b["N"]} W {b["W"]}   ' + ' '.join(f'{N.get(i, "v%d" % i)}:{s}' for i, s in b['refs'].items()) + ' | through ' + ' '.join(N.get(i, f'v{i}') for i in b['thru']))
                for ln, op, t in b['ins']: print(f'      {ln:5} {order.opname(op):8} {nm(t)}')
        for w, x in r['aside']: print(f'  looked at ({w}): {x["name"]} <{x["id"]}> prio {x["prio"]} weight {x["w"]}')
        for x in r['served']: print(f'  {x["name"][:28]:28} <{x["id"]:3}> prio {x["prio"]:5} key {x["key"]:5} weight {x["w"]:3} refs {x["refs"]:3} free [{regs(x["free"])}] -> {REG.get(x["reg"], "-"):4} {gave(r, x["id"])}')
if __name__ == '__main__':
    a = sys.argv[1:]; c = trial.Case(a[0], a[1]); f = pathlib.Path(a[a.index('--text') + 1]).read_text().rstrip('\n') if '--text' in a else c.func
    show(rounds(order.log(c, f, 'weights')), '-b' in a, int(a[a.index('-r') + 1]) if '-r' in a else None)
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
