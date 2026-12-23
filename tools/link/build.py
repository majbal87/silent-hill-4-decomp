"""Step 1 of the link tools: take a frozen copy of the sources and compile every file once, quietly (2 jobs, low priority).
The sources can change while a link runs; everything the link tools say is about this one copy, whose time is written to work/link/frozen/WHEN.
  python3 -I tools/link/build.py            copy src, include and names to work/link/frozen and compile what changed
  python3 -I tools/link/build.py --keep     compile what is missing, without taking a new copy
Objects: work/link/frozen/obj/<source path>.obj.  List: work/link/objs.tsv (source, object, flags, tie, result).
Same compiler and settings as tools/match.py (/O2 /GS, plus the file's own // FLAGS line). A file marked // TIE is built the way match.py
builds it: with 0 to 64 meaningless declarations in front, keeping the number that gives most functions identical to the game. That number
is a fact the final link needs, so it is written to the list.
Exit status 2: nothing was done, because the compiler, wibo or the game's program is missing or the wrong one."""
import sys, os, re, subprocess, pathlib, shutil, time, hashlib, concurrent.futures as cf
sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
from coff import R, Obj, Exe, plain, WORK
sys.path.append(str(R / 'tools')); from setup import need; need('toolchain', 'work/sh4.exe', status=2)
os.nice(15)
F = WORK / 'frozen'; OBJ = F / 'obj'; W = R / 'toolchain/wibo/wibo'
CL = next(p for p in (R / 'toolchain/msvc7.0/Bin').iterdir() if p.name.lower() == 'cl.exe')
FLAGS = ['/O2', '/GS']

def freeze():
    if not shutil.which('rsync'): print('rsync is not there: this copies the sources with it', file=sys.stderr); sys.exit(2)
    F.mkdir(parents=True, exist_ok=True)
    for d in ('src', 'include', 'names'):
        subprocess.run(['rsync', '-a', '--delete', str(R / d), str(F) + '/'], check=True)
    if not (F / 'toolchain').exists(): (F / 'toolchain').symlink_to(R / 'toolchain')
    (F / 'WHEN').write_text(time.strftime('%Y-%m-%d %H:%M:%S') + '\n')

def sources():
    return sorted([*(F / 'src').rglob('*.c'), *(F / 'src').rglob('*.cpp')])

def extra(c):
    m = re.search(r'^// FLAGS (.*)', c.read_text(errors='replace'), re.M); return m[1].split() if m else []

_inc = {}
def includes(p):   # the headers a file depends on, itself left out
    if p not in _inc: _inc[p] = re.findall(r'^\s*#\s*include\s+"([^"]+)"', p.read_text(errors='replace'), re.M)
    return _inc[p]
def stamp(c):   # what the object depends on: the file, the headers it reaches, the flags
    h = hashlib.sha1(c.read_bytes()); seen = set(); todo = [(c.parent, x) for x in includes(c)]
    while todo:
        d, x = todo.pop(); p = next((q for q in (d / x, F / 'include' / x) if q.is_file()), None)
        if p and p not in seen: seen.add(p); todo += [(p.parent, y) for y in includes(p)]
    for p in sorted(seen): h.update(p.name.encode() + p.read_bytes())
    return h.hexdigest()

def compile_one(c, n=0, out=None):
    o = out or OBJ / c.relative_to(F).with_suffix('.obj'); o.parent.mkdir(parents=True, exist_ok=True)
    tie = []
    if n:
        t = F / f'tie/{n}.h'; t.parent.mkdir(exist_ok=True)
        if not t.exists(): t.write_text(''.join(f'int tie_{i}(int a, int b);\n' for i in range(n)))
        tie = ['/I.', f'/FItie/{n}.h']
    p = subprocess.run([W, CL, '/nologo', '/c', *FLAGS, *extra(c), *tie, '/Iinclude', '/Itoolchain/msvc7.0/Include',
                        f'/Fo{o.relative_to(F)}', str(c.relative_to(F))], cwd=F, capture_output=True, text=True, errors='replace')
    return o if p.returncode == 0 and o.exists() else None, p.stdout + p.stderr

def pc_lines(c):
    return [(int(a, 16), n) for a, _, n in re.findall(r'//\s*PC (0x[0-9a-fA-F]+)[^\n]*\n([^\n(]*?)([\w:~]+)\s*\(', c.read_text(errors='replace'))]

def score(o, c, exe):   # how many of the file's functions have the game's bytes, links left out
    if o is None: return -1
    ob = Obj(o); by = {}
    for s in ob.sections:
        if s.kind() == '.text' and s.data:
            for y in ob.syms_in(s.num):
                if y.is_func(): by[plain(y.name)] = (s, y)
    good = 0
    for a, n in pc_lines(c):
        if n not in by: continue
        s, y = by[n]; d = s.data[y.value:]; g = exe.rd(a, len(d)); mask = {i for r in s.relocs for i in range(r[0] - y.value, r[0] - y.value + 4)}
        good += all(d[i] == g[i] for i in range(len(d)) if i not in mask) if len(g) == len(d) else 0
    return good

def main():
    if '--keep' not in sys.argv: freeze()
    exe = Exe(); S = sources(); old = {}
    L = WORK / 'objs.tsv'
    if L.exists():
        for l in L.read_text().splitlines()[1:]:
            q = l.split('\t'); old[q[0]] = q
    todo = []; rows = {}
    for c in S:
        rel = str(c.relative_to(F)); st = stamp(c)      # the file and the headers it reaches: a change in one header does not compile all files again
        q = old.get(rel)
        if q and q[5] == st and q[4] == 'ok' and (F / q[1]).exists(): rows[rel] = q[:5] + [st]
        else: todo.append((c, st))
    print(f'{len(S)} source files, {len(todo)} to compile', flush=True)
    def job(t):
        c, st = t; rel = str(c.relative_to(F)); o, log = compile_one(c); n = 0
        if o is not None and re.search(r'^// TIE', c.read_text(errors='replace'), re.M):
            want = len(pc_lines(c)); best = score(o, c, exe)
            for k in range(1, 65):
                if best >= want: break
                o2, _ = compile_one(c, k, OBJ / c.relative_to(F).with_suffix(f'.tie{k}.obj'))
                s2 = score(o2, c, exe)
                if s2 > best: best = s2; n = k; shutil.copy(o2, o)
                if o2: o2.unlink()
        return rel, [rel, str(o.relative_to(F)) if o else '', ' '.join(FLAGS + extra(c)), str(n), 'ok' if o else 'FAILED', st], log
    with cf.ThreadPoolExecutor(2) as ex:
        for i, (rel, q, log) in enumerate(ex.map(job, todo)):
            rows[rel] = q
            if q[4] != 'ok': print('FAILED', rel, log[-600:], flush=True)
            if i % 50 == 49: print(i + 1, 'done', flush=True)
    with open(L, 'w') as f:
        f.write('source\tobject\tflags\ttie\tresult\tstamp\n'); [f.write('\t'.join(rows[k]) + '\n') for k in sorted(rows)]
    bad = [k for k in rows if rows[k][4] != 'ok']
    print(f'{len(rows) - len(bad)} objects, {len(bad)} failed; ties: ' + ', '.join(f'{k}={rows[k][3]}' for k in rows if rows[k][3] != '0'))

if __name__ == '__main__': main()
