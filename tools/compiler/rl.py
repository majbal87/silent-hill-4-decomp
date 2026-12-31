"""rl.py: what the compiler's register allocator sees for one function (built with the logging copy bin_reg, see make.py / reglog.c).
From the shell:  python3 -I tools/compiler/rl.py <file.c> <function> [-b] [-r N]
  the lifetimes in the order they get a register, each with its priority and the register; -b adds every block with its
  instructions and what each block gave to each priority; -r N shows allocation round N only (default: the first of class 0).
From Python: fn = run(text_or_path, 'name'); fn is a list of rounds; see show().
How the numbers come about (read from C2.DLL, P2\\color.c, FUN_10725e1e):
  block weight W = 1 << loop depth. A reference to a variable counts 2, to a constant 1 when the other operand is memory, else 0.
  N = number of lifetimes alive in or referenced by the block.
  priority = sum over blocks of (references in the block) * N * W, minus N * W for every block it lives through without a reference.
  Lifetimes are taken by falling priority; among equals the larger key first. Registers are tried in the order
  eax ecx edx esi edi ebx ebp; the first free one with the lowest preference score wins."""
import sys
if __name__=='__main__' and len(sys.argv)<3: sys.exit(__doc__)
import sys, re, subprocess, pathlib, os
R = pathlib.Path(__file__).resolve().parent.parent.parent; D = R / 'work/try'; D.mkdir(parents=True, exist_ok=True)
if not (R / 'toolchain/patched/bin_reg/C2.DLL').exists(): raise SystemExit('toolchain/patched is not there: python3 -I tools/compiler/make.py makes it')
sys.path.insert(0, str(R / 'tools/compiler'))
REG = {1: 'eax', 2: 'ecx', 3: 'edx', 4: 'ebx', 5: 'esp', 6: 'ebp', 7: 'esi', 8: 'edi'}
_names = None
def opname(op):
    global _names
    if _names is None:
        import c2ops; _names = c2ops.names
    return _names[op] if 0 <= op < len(_names) else hex(op)

def compile_log(text, suffix='.c', extra=(), bindir='toolchain/patched/bin_reg'):
    c = D / f'rl-{os.getpid()}{suffix}'; c.write_text(text); o = c.with_suffix('.obj')
    p = subprocess.run([R / 'toolchain/wibo/wibo', f'{bindir}/CL.EXE', '/nologo', '/c', '/O2', '/GS', *extra, '/Iinclude', '/Itoolchain/msvc7.0/Include',
                        f'/Fo{o.relative_to(R)}', str(c.relative_to(R))], cwd=R, capture_output=True, text=True, errors='replace')
    log = p.stdout + p.stderr
    names = []
    if o.exists():
        t = subprocess.run(['xcrun', 'llvm-objdump', '-d', '--x86-asm-syntax=intel', str(o)], capture_output=True, text=True).stdout
        names = [m[1].lstrip('_').split('@')[0] for m in re.finditer(r'^[0-9a-f]+ <([^$>][^>]*)>:', t, re.M)]
        o.unlink()
    else:
        print(log[-1500:])
    c.unlink()
    return log, names

def parse(log):
    """-> list of functions; a function = list of rounds; a round = dict(blocks=[...], alloc=[...])"""
    fns = []; rnd = None; blk = None; ins = None
    for l in log.split('\n'):
        if not l.startswith('@'): continue
        k = l[1]; v = l[3:].split()
        g = lambda key: next(int(x[len(key):], 16 if key in ('f', 'f5=', 'f6=', 'sym', 'av', 'm') else 10) for x in v if re.match(re.escape(key) + r'-?[0-9a-f]+$', x))
        if k == 'F': fns.append([]); rnd = None
        elif k == 'B':
            if rnd is None or rnd['alloc'] or (rnd['blocks'] and rnd['cls'] != g('cls')) or any(b['ptr'] == v[0] for b in rnd['blocks']):
                rnd = dict(cls=g('cls'), blocks=[], alloc=[]); fns[-1].append(rnd)
            blk = dict(ptr=v[0], N=g('N'), W=g('W'), d=g('d'), ins=[], l1=[], l2=[]); rnd['blocks'].append(blk)
        elif k == 'I': ins = dict(op=int(v[1][2:], 16), s=[], d=[]); blk['ins'].append(ins)
        elif k == 'O': ins[v[0]].append(dict(kind=g('k'), cls=g('c'), ltk=g('lt'), id=g('id'), sub=g('sub'), f=g('f'), v=g('v')))
        elif k == '1': blk['l1'].append(dict(id=g('id'), s=g('s'), f6=g('f6='), m=g('m'), prio=g('prio')))
        elif k == '2': blk['l2'].append(dict(id=g('id'), s=g('s'), f6=g('f6='), prio=g('prio')))
        elif k == 'L':
            if rnd is None: rnd = dict(cls=-1, blocks=[], alloc=[]); fns[-1].append(rnd)
            rnd['alloc'].append(dict(id=g('id'), prio=g('prio'), key=int(next(x for x in v if x.startswith('key'))[3:]), w=g('w'), refs=g('refs'), f5=g('f5='), f6=g('f6='), sk=g('sk'), cv=g('cv'), av=g('av'), reg=None))
        elif k == 'H':
            if rnd is None: rnd = dict(cls=-1, blocks=[], alloc=[]); fns[-1].append(rnd)
            rnd.setdefault('all', []).append(dict(id=g('id'), cls=g('c'), refs=g('refs'), w=g('w'), key=g('key'), prio=g('prio'), sk=g('sk'), av=g('av')))
        elif k == 'X':
            if rnd is None: rnd = dict(cls=-1, blocks=[], alloc=[]); fns[-1].append(rnd)
            rnd.setdefault('aside', []).append(dict(site=g('site'), id=g('id'), refs=g('refs'), w=g('w'), f5=g('f5=')))
        elif k == 'R':
            for a in rnd['alloc']:
                if a['id'] == g('id'): a['reg'] = g('reg')
    return fns

def run(src, fn, reps=(), extra=()):
    """compile (a variant of) a source file and give back the rounds of function fn"""
    text = pathlib.Path(src).read_text() if '\n' not in str(src) else src
    for a, b in reps:
        assert a in text, a; text = text.replace(a, b, 1)
    log, names = compile_log(text, extra=extra)
    fns = parse(log)
    if len(fns) != len(names): print(f'note: {len(fns)} allocations for {len(names)} functions'); return None
    return fns[names.index(fn)] if fn in names else None

def operand(o):
    if o['kind'] == 1:
        if o['ltk'] == 2: return f"v{o['id']}" + ('*' if o['sub'] else '')
        if o['ltk'] == 1: return 'flags' if o['cls'] == 8 else f"r{o['id']}"
        return 'reg?'
    return {2: 'mem', 4: 'label', 5: 'ea', 6: 'ea', 7: f"#{o['v']}", 11: 'k11', 12: 'k12'}.get(o['kind'], f"k{o['kind']}")

def contributions(rnd):
    """per lifetime: list of (block index, change of priority)"""
    C = {}
    for bi, b in enumerate(rnd['blocks']):
        nw = b['N'] * b['W']
        for e in b['l1']:
            if e['m'] == 0: C.setdefault(e['id'], []).append((bi, e['s'] * nw))
        for e in b['l2']:
            C.setdefault(e['id'], []).append((bi, e['s'] * nw if e['f6'] & 0x10 else -nw))
    return C

def show(rounds, blocks=False, only=None):
    for ri, rnd in enumerate(rounds):
        if only is not None and ri != only: continue
        print(f"round {ri} (class {rnd['cls']}, {len(rnd['blocks'])} blocks)")
        C = contributions(rnd)
        if blocks:
            for bi, b in enumerate(rnd['blocks']):
                print(f"  block {bi}: N {b['N']} W {b['W']}")
                for i in b['ins']:
                    print(f"      {opname(i['op']):7} {', '.join(operand(o) for o in i['s'])}  ->  {', '.join(operand(o) for o in i['d'])}")
                refs = ' '.join(f"v{e['id']}:{e['s']}" for e in b['l1'] + b['l2'] if e.get('m', 0) == 0 and (e['f6'] & 0x10))
                thru = ' '.join(f"v{e['id']}" for e in b['l2'] if not e['f6'] & 0x10)
                print(f"      refs {refs} | through {thru}")
        SITE = {1: 'no register free', 2: 'under 2 refs', 3: '2 refs', 4: 'no register free (4)', 5: 'no register free (5)'}
        for x in rnd.get('aside', []):
            print(f"  v{x['id']:<3} set aside: {SITE[x['site']]}; refs {x['refs']} weight {x['w']} flags {x['f5']:x}")
        if '-a' in sys.argv:
            for x in sorted(rnd.get('all', []), key=lambda x: -x['prio']):
                print(f"  (v{x['id']:<3} class {x['cls']} prio {x['prio']:5} key {x['key']:3} weight {x['w']:4} refs {x['refs']:2} kind {x['sk']} free {x['av']:x})  " + ' '.join(f"b{bi}:{d:+d}" for bi, d in C.get(x['id'], []) if d))
        for a in rnd['alloc']:
            c = C.get(a['id'], [])
            what = f"const {a['cv']}" if a['sk'] == 13 else 'var'
            print(f"  v{a['id']:<3} prio {a['prio']:5} key {a['key']:3} weight {a['w']:4} refs {a['refs']:2} {what:9} free {a['av']:3x} -> {REG.get(a['reg'], '-'):4}  " + ' '.join(f"b{bi}:{d:+d}" for bi, d in c))

if __name__ == '__main__':
    a = [x for x in sys.argv[1:] if not x.startswith('-')]
    r = run(a[0], a[1])
    if r is not None:
        only = int(sys.argv[sys.argv.index('-r') + 1]) if '-r' in sys.argv else None
        show(r, blocks='-b' in sys.argv, only=only)
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
