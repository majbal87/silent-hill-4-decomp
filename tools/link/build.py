"""Step 1 of the link tools: take a frozen copy of the sources and compile every file once, quietly (2 jobs, low priority).
The sources can change while a link runs; everything the link tools say is about this one copy, whose time is written to work/link/frozen/WHEN.
  python3 -I tools/link/build.py            copy src, include and names to work/link/frozen and compile what changed
  python3 -I tools/link/build.py --keep     compile what is missing, without taking a new copy
Objects: work/link/frozen/obj/<source path>.obj.  List: work/link/objs.tsv (source, object, flags, tie, result, stamp of the sources, checksum of the object).
An object is used again only if the list has it with today's stamp AND the object is the one the list was written for. The list is there only when a build came to its end: a build
begins by renaming it to objs.part.tsv, so after one that was broken off no tool can take the objects for good. The next build goes on from that file.
Same compiler and settings as tools/match.py (/O2 /GS, plus the file's own // FLAGS line). A file marked // TIE is built the way match.py
builds it: with 0 to 64 meaningless declarations in front, keeping the number that gives most functions identical to the game. That number
is a fact the final link needs, so it is written to the list.
Exit status 2: nothing was done, because the compiler, wibo or the game's program is missing or the wrong one, or the command was not understood."""
import sys, os, re, subprocess, pathlib, shutil, time, hashlib, threading, concurrent.futures as cf
sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
from coff import R, Obj, Exe, plain, WORK, lock
sys.path.append(str(R / 'tools')); from setup import need; need('toolchain', 'work/sh4.exe', status=2)
os.nice(15)
F = WORK / 'frozen'; OBJ = F / 'obj'; W = R / 'toolchain/wibo/wibo'
CL = next(p for p in (R / 'toolchain/msvc7.0/Bin').iterdir() if p.name.lower() == 'cl.exe')
FLAGS = ['/O2', '/GS']

def freeze():
    if not shutil.which('rsync'): print('rsync is not there: this copies the sources with it', file=sys.stderr); sys.exit(2)
    F.mkdir(parents=True, exist_ok=True)
    for d in ('src', 'include', 'names'):
        subprocess.run(['rsync', '-a', '--checksum', '--delete', str(R / d), str(F) + '/'], check=True)      # --checksum: else a change of the same length within the same second is passed over
    (F / 'WHEN').write_text(time.strftime('%Y-%m-%d %H:%M:%S') + '\n')

def link_toolchain():   # the compiler of THIS folder: after the project was renamed, moved or copied the link still leads to the old place
    t = F / 'toolchain'; F.mkdir(parents=True, exist_ok=True)
    if t.exists() and os.path.samefile(t, R / 'toolchain'): return
    if t.is_symlink(): t.unlink()
    elif t.exists(): shutil.rmtree(t)          # a copy that was made with the links followed
    t.symlink_to(R / 'toolchain')

def sources():
    return sorted([*(F / 'src').rglob('*.c'), *(F / 'src').rglob('*.cpp')])

def extra(c):
    m = re.search(r'^// FLAGS (.*)', c.read_text(errors='replace'), re.M); return m[1].split() if m else []

_inc = {}
def includes(p):   # the headers a file depends on, itself left out
    if p not in _inc: _inc[p] = re.findall(r'^\s*#\s*include\s*["<]([^">]+)[">]', p.read_text(errors='replace'), re.M)
    return _inc[p]
def stamp(c):   # what the object depends on: the file, the headers it reaches, the flags
    h = hashlib.sha1(c.read_bytes()); seen = set(); todo = [(c.parent, x) for x in includes(c)]
    while todo:
        d, x = todo.pop(); p = next((q for q in (d / x, c.parent / x, F / 'include' / x) if q.is_file()), None)
        if p and p not in seen: seen.add(p); todo += [(p.parent, y) for y in includes(p)]
    for p in sorted(seen): h.update(p.name.encode() + p.read_bytes())
    return h.hexdigest()

def compile_one(c, n=0, out=None):
    o = out or OBJ / c.relative_to(F).with_suffix('.obj'); o.parent.mkdir(parents=True, exist_ok=True); o.unlink(missing_ok=True)
    tie = []
    if n:
        t = F / f'tie/{n}.h'; t.parent.mkdir(exist_ok=True); text = ''.join(f'int tie_{i}(int a, int b);\n' for i in range(n))
        if not t.exists() or t.read_text() != text: q = t.with_name(f'{n}.{threading.get_ident()}.tmp'); q.write_text(text); os.replace(q, t)
        tie = ['/I.', f'/FItie/{n}.h']
    p = subprocess.run([W, CL, '/nologo', '/c', *FLAGS, *extra(c), *tie, '/Iinclude', '/Itoolchain/msvc7.0/Include',
                        f'/Fo{o.relative_to(F)}', str(c.relative_to(F))], cwd=F, capture_output=True, text=True, errors='replace', pass_fds=lock()['pass_fds'])      # a compiler that outlives a killed run keeps the lock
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
    lock(); L = WORK / 'objs.tsv'; part = WORK / 'objs.part.tsv'
    if '--keep' in sys.argv and not (F / 'src').is_dir(): print(f'there is no copy of the sources in {F.relative_to(R)} yet: run this without --keep', file=sys.stderr); sys.exit(2)
    if L.exists(): os.replace(L, part)          # from here to the end there is no list
    link_toolchain()
    if '--keep' not in sys.argv: freeze()
    exe = Exe(); S = sources(); old = {}
    for l in part.read_text(errors='replace').splitlines()[1:] if part.exists() else ():
        q = l.split('\t')
        if len(q) == 7: old[q[0]] = q
    digest = lambda p: hashlib.sha1(p.read_bytes()).hexdigest()
    todo = []; rows = {}
    for c in S:
        rel = str(c.relative_to(F)); st = stamp(c)      # the file and the headers it reaches: a change in one header does not compile all files again
        q = old.get(rel); o = OBJ / c.relative_to(F).with_suffix('.obj')
        if q and q[4:6] == ['ok', st] and q[2] == ' '.join(FLAGS + extra(c)) and o.exists() and digest(o) == q[6]: rows[rel] = q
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
        return rel, [rel, str(o.relative_to(F)) if o else '', ' '.join(FLAGS + extra(c)), str(n), 'ok' if o else 'FAILED', st, digest(o) if o else ''], log
    line = lambda q: '\t'.join(q) + '\n'; head = line(['source', 'object', 'flags', 'tie', 'result', 'stamp', 'object_sha1'])
    with open(part, 'w') as f, cf.ThreadPoolExecutor(2) as ex:
        f.write(head + ''.join(line(rows[k]) for k in sorted(rows))); f.flush()
        for i, (rel, q, log) in enumerate(ex.map(job, todo)):
            rows[rel] = q; f.write(line(q)); f.flush()
            if q[4] != 'ok': print('FAILED', rel, log.strip()[:600], flush=True)
            if i % 50 == 49: print(i + 1, 'done', flush=True)
    part.write_text(head + ''.join(line(rows[k]) for k in sorted(rows))); os.replace(part, L)
    bad = [k for k in rows if rows[k][4] != 'ok']
    print(f'{len(rows) - len(bad)} objects, {len(bad)} failed; ties: ' + ', '.join(f'{k}={rows[k][3]}' for k in rows if rows[k][3] != '0'))

if __name__ == '__main__':
    if set(sys.argv[1:]) - {'--keep'}: print('not understood. The first lines of tools/link/build.py say how it is used', file=sys.stderr); sys.exit(2)
    main()
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
