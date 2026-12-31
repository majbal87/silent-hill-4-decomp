"""An Xbox program of your own, with changes of any size: longer functions, new functions and files, new variables, numbers and texts, changed tables.
  python3 -I tools/xbox/link/free.py                 compiles xbox/ as it stands and links it -> work/xbox/link/free.xbe
  python3 -I tools/xbox/link/free.py --tree FOLDER   another copy of the tree, a folder inside this project with src and include -> work/xbox/link/free-<name of the folder>.xbe
  python3 -I tools/xbox/link/free.py -o OUT.xbe      another file for the result. In the project only below work/ and build/, never over a file that is no Xbox program or, outside the project, over the original's, and not with the
                                                     ending .txt or .tsv. A program that is there already is removed at the start, before anything is compiled
  python3 -I tools/xbox/link/free.py --test          the check of the checks: plants changes and faults in a copy of the tree; each must be reported
  --jobs N: so many compilers at once (4)
Beside the program: .txt, the report with all lists in full, and .tsv, every function and variable: where it is now and where the original has it. Those of the run before are kept as
.before.txt and .before.tsv. A run that is stopped on its way leaves no program: until the checks are done and the report is written the file is called <name>.part.
own.py is another thing: it puts single functions into the original's program, in place, and all else stays the original's. final.py and complete.py build the original to prove the source.

What is made, and from what:
  1. The game's part comes from the source, all of it. Only the files that have changed, or whose headers have, are compiled again. Microsoft's linker gets the compiled files whole and lays code, tables
     and variables one behind the other, wherever there is room: behind the end of the original's memory. Nothing of the game has a fixed address. The files keep the game's order; a new file stands behind them.
  2. Microsoft's library (graphics, sound, films, files, the C library) has no source here. It is taken from your default.xbe and stays at the addresses that it has there, because nothing in the file
     says where else in it addresses stand. tools/xbox/link/library-part.tsv lists what belongs to it, and the 26 places where it leads into the game: the linker fills these anew.
  3. The pictures of tools/xbox/pictures.tsv are game data. They come from your default.xbe into the variables that the source has for them, unless you put a picture of your own there.
     The headers' signature, certificate, logo and settings, the title picture, and the list of Microsoft's functions behind the program (.XTLID) are your file's too.
  Where the original's code and variables were, the program has no memory; in the pages that they shared with Microsoft's part stands CC. So whatever still went to an old address would stop the program or
  find nonsense at once.
  Of the compiled files the tool changes two things before the link: the pictures, and the line on which a file's variables begin (put_on_line below).
The library could be linked from its source as well (tools/xbox/link/complete.py does it). That needs the second repository, which not everybody has, and gives nothing more for a change of the game.

Then the result is read back and checked; any of this ends with "CHECK FAILED" and exit status 1:
  - every link of every function and table leads to the thing whose name stands in the compiled file, and Microsoft's part leads to the new functions
  - no address in the program leads to a place that is empty now
  - the instructions that work only on 16-byte lines (movaps and its like) find their variables on such lines
  - the source has no number that is used as an address of the program, and no function that is known by its address was made one with another. The first is read from the text: a number
    written out behind a cast to a pointer, `*(int *)0x2a2ef4`. One behind a #define, or behind a type that has its own name (`(F)0x277f0`), is not seen
  - the places where the source leans on what stands beside a variable, or on the line that it stands on (LEANS, BEHIND and LINE16 below)
  - the file: its sections, checksums, start; and that it takes no more memory than the console has (above what was tried it only warns: MEMORY)
Each function and each variable is laid beside the original's, addresses followed: WHAT DIFFERS names all that is not the same, and what was taken out or became shorter. Only one thing it can
miss: room without a value that is gone, if it is less than 16 bytes or if no list names the variable.
Exit status: 0 made, and all checks passed. 1 made, but look at what a check says. 2 not made. That the program RUNS is shown by none of this: docs/xbox/first-run.md."""
import sys, os
if os.name == 'nt' and __name__ == '__main__' and not hasattr(sys, 'sh4_windows'): import subprocess, pathlib; sys.exit(subprocess.run([sys.executable, '-I', pathlib.Path(__file__).resolve().parents[3] / 'tools/windows.py', *sys.argv]).returncode)   # on Windows: through tools/windows.py
import sys, os, re, struct, shutil, hashlib, pathlib, bisect, argparse, collections, subprocess, fcntl, time, concurrent.futures as cf
R = pathlib.Path(__file__).resolve().parents[3]
for p in ('tools/xbox', 'tools/link', 'tools/xbox/link', 'tools/xbox/behave'): sys.path.insert(0, str(R / p))
import xbewrite, known, ours, x86len
from coff import Obj, plain
from mkobj import write_obj, TEXT
from xbe import Xbe, DEFAULT, SHA1
u = lambda b, f, o=0: struct.unpack_from('<' + f, b, o)
up = lambda v, a: (v + a - 1) // a * a
WIBO = R / 'toolchain/wibo/wibo'; BIN = R / 'toolchain/msvc7.1/Bin'; FLAGS = ['/O2', '/arch:SSE']; PART = R / 'tools/xbox/link/library-part.tsv'; OUT = R / 'work/xbox/link'
DIR32, REL32 = 6, 0x14
BLANK = 0xCC                     # what stands in the pages of Microsoft's part where the game's was: `int 3`, so that it stops whoever goes there

# Where the source reads beyond a variable, into whatever stands beside it. All were made by the developers, by mistake, and do no harm as long as the same bytes stand there (as in
# tools/link/own.py, for the PC): (file, variable, from, to: bytes from its beginning, what happens). If one fails, give the variable what it lacks instead of keeping the order.
LEANS = [
    ('src/sh4/sys/sound/sf_sound.c', 'labelTable', 16, 28, 'sdCheckMenuVolume looks for a -1 that the table does not have, and finds it in seqMan behind it'),
    ('src/sh4/game/eileen/eileen_event.c', 'forest_words', 800, 804, 'ForestReadEventCreate goes over 17 entries, and there are 16: the scene of the 17th is a number in the table behind it'),
    ('src/sglib/renderer/TErender/model3_env.c', 'test_kinds', -16, -12, 'Model3EnvSetTEST takes the number in front of the table when it does not find a value')]
# The same with variables that have no value at the start, so that no bytes can be compared: (file, variable, from, to, the file whose variables must stand there, what happens)
BEHIND = [('src/sh4/game/gamemain/save_data.c', 'save_data', 0x53d4, 0x5a30, 'src/sh4/game/gamemain/access_data/scene_access_hs.c',
           'EncodeSaveData and DecodeSaveData go 0x65c bytes too far: what stands behind save_data is written over when a game is loaded. In the original that is nothing that anybody reads')]
# A variable that must begin on a 16-byte line: (file, variable, the header that declares it, what happens). The source asks for the line, and in the header it must: without the request there the compiler
# goes by that declaration, and the one where the variable is defined has no effect (tried)
LINE16 = [('src/sh4/sys/apps/sf_obj.c', 'sf_obj_work', 'include/sys_apps.h', 'the characters of all objects lie in it, and sfCharacterDraw leaves out, without a word, one that does not begin on a 16-byte line')]

class Stop(Exception): pass
def stop(msg): raise Stop(msg)

# ---------------------------------------------------------------- 1. the compiler
def headers_of(c, tree):
    """the headers of the tree that a file reads, itself or through another header. The compiler's own (toolchain/) do not change and are left out"""
    seen = []; todo = [c]
    while todo:
        p = todo.pop(0)
        for a, b in re.findall(r'^[ \t]*#[ \t]*include[ \t]*(?:"([^"\n]+)"|<([^>\n]+)>)', p.read_text(errors='replace'), re.M):
            q = next((q for q in ([p.parent / a, c.parent / a] if a else []) + [tree / 'include' / (a or b)] if q.is_file()), None)
            if q and q.resolve() not in seen: seen.append(q.resolve()); todo.append(q.resolve())
    return seen

def compiler(c, o, tree, *more):
    x = re.search(r'^// FLAGS (.*)', c.read_text(errors='replace'), re.M); cl = next(p for p in BIN.iterdir() if p.name.lower() == 'cl.exe'); rel = lambda p: str(p.relative_to(R))
    p = subprocess.run([str(WIBO), str(cl), '/nologo', '/c', *more, *FLAGS, *(x[1].split() if x else []), '/I' + rel(tree / 'include'), '/Itoolchain/msvc7.1/Include', '/Itoolchain/msvc7.0/Include', '/Fo' + rel(o), rel(c)], cwd=R, capture_output=True, text=True, errors='replace')
    return p.returncode, p.stdout + p.stderr

def build(files, tree, where, jobs):
    """compiles what is new -> (objects in the order of the files, how many were compiled). An object is kept with a checksum of the text, the headers and the settings, not by dates"""
    text = {}
    def sum_of(p): text[p] = text.get(p) or hashlib.sha1(p.read_bytes()).hexdigest(); return text[p]
    def one(c):
        o = (where / c.relative_to(tree if tree in c.parents else R)).with_suffix('.obj'); kf = o.with_suffix('.key'); o.parent.mkdir(parents=True, exist_ok=True)
        key = hashlib.sha1('\n'.join([*FLAGS, sum_of(c), *(f'{h.relative_to(tree) if tree in h.parents else h} {sum_of(h)}' for h in headers_of(c, tree))]).encode()).hexdigest()
        if o.exists() and kf.exists() and kf.read_text() == key: return o, 0, ''
        q = R / 'build/xbox/free' / o.relative_to(where); kq = q.with_suffix('.key')      # a copy of the tree takes what is the same in xbox/ from there
        if q != o and q.exists() and kq.exists() and kq.read_text() == key: shutil.copyfile(q, o); kf.write_text(key); return o, 0, ''
        kf.unlink(missing_ok=True); tmp = o.with_suffix(f'.{os.getpid()}.tmp.obj'); r, log = compiler(c, tmp, tree)
        if r or not tmp.exists(): tmp.unlink(missing_ok=True); return None, 1, log
        os.replace(tmp, o); kf.write_text(key); return o, 1, ''
    with cf.ThreadPoolExecutor(jobs) as ex: L = list(ex.map(one, files))
    bad = [(c, log) for c, (o, n, log) in zip(files, L) if o is None]
    if bad: stop(f'the compiler refused {len(bad)} files:\n' + '\n'.join('   ' + l.strip()[:300] for c, log in bad[:12] for l in ([l for l in log.splitlines() if re.search(r'\berror\b', l)] or [f'{c}: ' + ' '.join(log.split())[-250:]])[:5]))
    return [o for o, n, log in L], sum(n for o, n, log in L)

WARN = 40                          # so many files with changed functions are compiled once more for the warnings, one after the other
def warnings_of(files, tree, where):
    """what the compiler says about files with changed functions: a function that nobody declared, a variable without a value, a way out without a result"""
    out = set()
    for c in files:
        for l in compiler(c, where / 'warnings.obj', tree, '/W4')[1].splitlines():
            m = re.search(r'\((\d+)\) : warning (C4013|C4700|C4701|C4715|C4716|C4133|C4047|C4024): (.*)', l)
            if m and pathlib.Path(l.split('(')[0].strip().replace('\\', '/')).name.lower() == c.name.lower(): out.add((c.relative_to(tree).as_posix(), int(m[1]), m[3]))
    (where / 'warnings.obj').unlink(missing_ok=True); return [f'{f}, line {n}: {t}' for f, n, t in sorted(out)]

# ---------------------------------------------------------------- 2. what the lists of the project say about the original
class Original:
    """the owner's program, and what tools/xbox/places.tsv, rooms.tsv and library-part.tsv say about it"""
    def __init__(s):
        try: s.X = Xbe()
        except (SystemExit, struct.error, IndexError, ValueError, StopIteration) as x: stop(f'your default.xbe cannot be read as an Xbox program ({x}): xbox/README.md, "Set it up", says how to take it out of your disc')
        s.P = known.Places(); s.rows = collections.defaultdict(list)
        if not s.X.right: stop(s.X.wrong)
        if not s.P.rows: stop('tools/xbox/places.tsv is not there or empty: git checkout tools/xbox/places.tsv brings it back')
        for l in PART.read_text().splitlines():
            q = l.split('\t')
            if l[:1] != '#' and len(q) == 4: s.rows[q[0]].append((int(q[1], 16), int(q[2]), q[3]))
        s.rooms = {(q[0][5:], q[1]): (int(q[2], 16), int(q[3])) for q in (l.split('\t') for l in (R / 'tools/xbox/rooms.tsv').read_text().splitlines()) if q[0].startswith('xbox/')}
        s.stops = sorted({a for a in s.P.syms.values()} | {a + e for a, n in s.rooms.values() for e in (0, n)})      # where a variable can end: at the next one that is known, or at the end of its file's block
        s.lib = {q[0]: int(q[2], 16) for q in (l.split('\t') for l in (R / 'tools/xbox/libnames.txt').read_text().splitlines()) if len(q) > 2 and q[2].startswith('0x')}      # Microsoft's names, as the compiler writes them
        s.declared = {v[0]: a for a, v in ours.library().items()}      # ... and those that the headers declare with their address, but the game does not use
        s.end = up(s.X.base + s.X.image, 0x1000)                       # behind the original's memory: there the new program's own part begins
    def library(s, n):
        """the address of a function or variable of Microsoft's by the compiler's name, or None"""
        return s.lib.get(n) or s.declared.get(ours.base_name(n))
    def order(s, files):
        """the files in the game's order: by their first function; one without a function behind the file whose variables stand in front of its own; then the new ones"""
        first = {}; many = collections.Counter(r.address for r in s.P.rows if r.kind != 'name')
        for r in s.P.rows:
            if r.kind in ('function', 'static') and r.address < 0x172251 and many[r.address] == 1: first[r.file[5:]] = min(first.get(r.file[5:], 1 << 32), r.address)
        data = sorted((a, f) for (f, part), (a, n) in s.rooms.items() if part == '.data'); key = {}; last = 0
        for a, f in data:
            if f in first: last = max(last, first[f])
            else: key[f] = (last, 1, a)
        place = lambda f: (first[f], 0, 0) if f in first else key.get(f) or (1 << 32, 0 if any(k[0] == f for k in s.rooms) or any(f == r.file[5:] for r in s.P.rows) else 1, f)
        return sorted(files, key=lambda f: (place(f)[0], place(f)[1], str(place(f)[2]).rjust(20), f))

def put_on_line(objs, G, out):
    """The original has blocks of variables at addresses that fit larger lines than our compiled files ask for: for some its source must have asked, others stand so by chance. For one it matters (LINE16). So each file's block gets the line that the
    original has it on, up to 32 bytes: another number in the section's head, nothing else. out: {file: the object's bytes}, where they differ from the compiled ones -> how many"""
    n = 0
    for (rel, part), (a, size) in G.rooms.items():
        o = objs.get(rel); L = [x for x in o.sections if x.name == part and not x.sel and x.size] if o else []; line = min(a & -a, 32)
        if len(L) != 1 or L[0].align >= line: continue
        b = out.setdefault(rel, bytearray(o.b)); at = 20 + u(o.b, 'H', 16)[0] + 40 * L[0].num - 4; struct.pack_into('<I', b, at, u(b, 'I', at)[0] & ~0xf00000 | line.bit_length() << 20); n += 1
    return n

def pictures(objs, G, said):
    """the pictures from the owner's file into our variables -> {file: the object's bytes with them}, bytes"""
    out = {}; n = 0
    for l in (R / 'tools/xbox/pictures.tsv').read_text().splitlines():
        if not l.startswith('0x'): continue
        a, size, what = l.split('\t'); a = int(a, 16); size = int(size, 16); m = re.match(r'(\w+)(?: of ([\w.]+))?:', what); hits = []
        for rel, o in objs.items():
            if m[2] and rel.rsplit('/', 1)[-1] != m[2]: continue
            hits += [(rel, o, y) for y in o.symbols if y and y.sec > 0 and y.cls in (2, 3) and plain(y.name) == m[1] and o.sections[y.sec - 1].data is not None]
        if len(hits) != 1: said.append(f'the picture {m[1]}{" of " + m[2] if m[2] else ""} is left out: the source has {"no variable" if not hits else "more than one variable"} with a value of that name'); continue
        rel, o, y = hits[0]; x = o.sections[y.sec - 1]; have = x.data[y.value:y.value + size]; g = G.X.rd(a, size)
        if len(have) < size: said.append(f'the picture {m[1]} of {rel} is left out: its variable has only {len(have):,} of {size:,} bytes'); continue
        if any(p and p != q for p, q in zip(have, g)): said.append(f'the picture {m[1]} of {rel} is the source\'s own: nothing was taken for it'); continue
        b = out.setdefault(rel, bytearray(o.b)); at = u(o.b, 'I', 20 + u(o.b, 'H', 16)[0] + 40 * x.num - 20)[0] + y.value; b[at:at + size] = g; n += size
    return out, n

# ---------------------------------------------------------------- 3. the link
class Program:
    """the linked program, and where each piece of our objects stands in it"""
    def __init__(s, G, objs, objbytes, extra, D):
        s.G = G; s.D = D; s.objs = dict(objs); s.objs.update(extra); s.order = G.order(list(objs)) + list(extra); s.low = G.end
        s.files = {f'f{i:03d}.obj': rel for i, rel in enumerate(s.order)}; shutil.rmtree(D, ignore_errors=True); D.mkdir(parents=True)
        for f, rel in s.files.items(): (D / f).write_bytes(objbytes.get(rel) or s.objs[rel].b)
        s.libnames(); s.link(); s.read(); s.place()

    def libnames(s):
        """Microsoft's names for the linker: an object that stands for its part of the program, with each name at its address and with nothing in it. Its few links into the game are the linker's to
        fill. (Names with a fixed address and no object behind them would be simpler, but the linker refuses to let a call lead to one)"""
        have = set(); want = collections.defaultdict(list)
        for rel, o in s.objs.items():
            for y in o.symbols:
                if y and y.cls == 2: (have.add(y.name) if y.sec or y.value else want[y.name].append(rel))
        s.used = {n: a for n in want if n not in have for a in [s.G.library(n)] if a}; need = [n for a, k, n in s.G.rows['call']]; s.missing = {n: f for n, f in want.items() if n not in have and n not in s.used and n != '__fltused'}
        for n in need:
            if n not in have: s.missing[n] = ["Microsoft's library"]
        if s.missing: stop('names that are used and that nothing defines:\n' + '\n'.join(f'   {plain(n)}, used in {", ".join(sorted(set(f))[:4])}' for n, f in sorted(s.missing.items())[:40])
                           + '\nA function of the C library or of the console can be used only if the original program has it: tools/xbox/libnames.txt lists those that the game uses. Any other you have to write yourself.')
        s.start0, s.start1 = (a for a, n, w in s.G.rows['start']); s.base = 0x170000; lo = s.base + 0x1000; hole = bytearray(s.low - lo)          # the linker's own headers take the first 0x1000 bytes
        links = [(a - lo, n, REL32) for a, k, n in s.G.rows['call']] + [(s.start0 - lo, '_free_start', DIR32)]
        write_obj(s.D / 'library.obj', [dict(name='.text', data=bytes(hole), flags=TEXT, align=16, relocs=links)], [(n, 1, a - lo, 2) for n, a in sorted(s.used.items())] + [(n, 0, 0, 2) for n in sorted({n for o, n, t in links})] + [('__fltused', -1, 0x9875, 2)])

    def link(s):
        exe = next(p for p in BIN.iterdir() if p.name.lower() == 'link.exe')
        (s.D / 'link.rsp').write_text('\n'.join(['/NOLOGO', '/SUBSYSTEM:WINDOWS', f'/BASE:{s.base:#x}', '/FIXED:NO', '/NODEFAULTLIB', '/INCREMENTAL:NO', '/OPT:REF', '/OPT:ICF', '/MERGE:.CRT=.data', '/ENTRY:main', '/MAP:out.map', '/OUT:out.exe', 'library.obj', *s.files]) + '\n')
        p = subprocess.run([str(WIBO), str(exe), '@link.rsp'], cwd=s.D, capture_output=True, text=True, errors='replace')
        s.said = [re.sub(r'\bf\d{3,}\.obj', lambda m: s.files.get(m[0], m[0]), l.strip()) for l in (p.stdout + p.stderr).splitlines() if l.strip() and 'LNK4096' not in l]      # 4096: Windows 95 could not run a program at this address
        if p.returncode or not (s.D / 'out.exe').exists() or not (s.D / 'out.map').exists(): stop('the linker made no program:\n' + '\n'.join('   ' + l[:300] for l in s.said[:30]))

    def read(s):
        b = s.b = (s.D / 'out.exe').read_bytes(); pe = u(b, 'I', 60)[0]; n = u(b, 'H', pe + 6)[0]; so = pe + 24 + u(b, 'H', pe + 20)[0]; s.sec = []
        for i in range(n):
            nm, vs, va, rs, ro = u(b, '8s4I', so + 40 * i); s.sec.append((nm.rstrip(b'\0').decode(), s.base + va, vs, ro, min(rs, vs)))
        # ---- every address that the linker wrote: its own list for moving a program
        s.moved = []; rel = next((q for q in s.sec if q[0] == '.reloc'), None); at = rel[3] if rel else 0; e = at + (rel[4] if rel else 0)
        while at + 8 <= e and u(b, 'I', at + 4)[0]:
            page, size = u(b, 'II', at); s.moved += [s.base + page + (v & 0xfff) for v in u(b, f'{(size - 8) // 2}H', at + 8) if v >> 12 == 3]; at += size
        s.pub = {}; s.static = {}; s.from_ = {}
        for m in re.finditer(r'^ [0-9a-f]{4}:[0-9a-f]{8}\s+(\S+)\s+([0-9a-f]{8})\s[f ]\s?[i ]?\s*(\S+)$', (s.D / 'out.map').read_text(errors='replace'), re.M):
            n, a, f = m[1], int(m[2], 16), s.files.get(m[3].lower()); s.static[(f, n)] = a      # publics and, in the list at the end, the static functions
            if n not in s.pub: s.pub[n] = a; s.from_[n] = f
    def rd(s, a, n):
        for nm, va, vs, ro, rs in s.sec:
            if va <= a < va + vs: return (s.b[ro + a - va:ro + min(a - va + n, rs)] if a - va < rs else b'').ljust(n, b'\0')
        return b''

    def place(s):
        """where each section of each object stands: by the names in the linker's map, then by the links that lead to it. Every link must agree"""
        s.at = {}; s.bad = []; todo = collections.deque(); s.links = 0
        def give(rel, num, a, who):
            k = (rel, num); have = s.at.get(k)
            if have is None: s.at[k] = a; todo.append(k)
            elif have != a: s.bad.append(f'{who} leads to {a:#x}, but what it names stands at {have:#x}')
        for rel in s.order:
            o = s.objs[rel]
            for y in o.symbols:
                if not y or y.sec <= 0 or y.cls not in (2, 3): continue
                if y.cls == 2 and s.from_.get(y.name) == rel: s.at.setdefault((rel, y.sec), s.pub[y.name] - y.value)
                elif y.cls == 3 and y.type == 0x20 and (rel, y.name) in s.static: s.at.setdefault((rel, y.sec), s.static[(rel, y.name)] - y.value)
        todo.extend(s.at)
        while todo:
            rel, num = todo.popleft(); o = s.objs[rel]; x = o.sections[num - 1]; a = s.at[(rel, num)]
            if x.data is None: continue
            d = s.rd(a, x.size); pos = 0
            for off, k, t in sorted(x.relocs):
                if d[pos:off] != s.want(rel, x, pos, off): s.bad.append(f'{s.title(rel, num)} at {a:#x} has other bytes than its compiled file')
                pos = off + 4; y = o.symbols[k]; v = u(d, 'I', off)[0] if len(d) >= off + 4 else 0; to = ((a + off + 4 + v if t == REL32 else v) - u(x.data, 'i', off)[0]) & 0xffffffff; who = f'{s.title(rel, num)}, link at +{off:#x} to {plain(y.name)},'; s.links += 1
                if y.cls == 105: y = o.symbols[u(y.aux, 'I', 0)[0]] if y.name not in s.pub else y      # a second name for another one
                if y.sec > 0 and not (y.cls == 2 and s.from_.get(y.name, rel) != rel): give(rel, y.sec, (to - y.value) & 0xffffffff, who)
                elif y.sec != -1:
                    w = s.used.get(y.name, s.pub.get(y.name))
                    if w != to: s.bad.append(f'{who} leads to {to:#x}' + (f', but that stands at {w:#x}' if w else ', and the linker\'s map does not have it'))
            if d[pos:] != s.want(rel, x, pos, x.size): s.bad.append(f'{s.title(rel, num)} at {a:#x} has other bytes than its compiled file')
    def want(s, rel, x, a, b): return s.pict[rel][x.num][a:b] if x.num in s.pict.get(rel, {}) else x.data[a:b]
    pict = {}                      # set by main(): {file: {section: its bytes with the pictures in}}
    def title(s, rel, num):
        o = s.objs[rel]; y = next((y for y in o.syms_in(num) if not y.name.startswith('$')), None); return f'{plain(y.name) if y else o.sections[num - 1].name} ({rel})'
    def where(s, rel, y):
        """the address of what a symbol of an object names in the new program, or None"""
        if y.sec > 0 and (rel, y.sec) in s.at: return s.at[(rel, y.sec)] + y.value
        return s.used.get(y.name, s.pub.get(y.name)) if y.cls == 2 else None

# ---------------------------------------------------------------- 4. the file
SPLIT = 0x10000                    # where so much in a row of a section of the original is the game's, the program gets no memory there
def assemble(G, L):
    """the sections of the new file: Microsoft's from the owner's, at their places, the links into the game filled in, what was the game's blanked or left out; then the new ones -> (sections, count)"""
    X = G.X; keep = sorted((a, a + n) for k in ('stay', 'memory', 'number') for a, n, w in G.rows[k]); out = []; count = collections.Counter(); flags = {n: fl for n, va, vs, ra, rs, fl in X.sec}
    fill = {a: L.rd(a, 4) for a, n, w in G.rows['call']}; fill.update({L.start0: L.rd(L.start0, 4), L.start1: bytes(4)}); count['numbers'] = sum(n for a, n, w in G.rows['number'])
    for name, va, size, at, in_file, fl in X.sec:
        whole = X.b[at:at + in_file]
        if name in ('$$XTIMAGE', '.XTLID'): out.append(dict(name=name, va=va, size=size, data=whole, flags=fl)); count['title picture' if name[0] == '$' else 'list of functions'] += size; continue
        runs = []
        for a, b in keep:
            if not va <= a < va + size: continue
            if runs and a - runs[-1][1] < SPLIT: runs[-1][1] = max(b, runs[-1][1])
            else: runs.append([a, b])
        for i, (lo, hi) in enumerate(runs):
            lo = max(va, lo // 32 * 32); hi = va + size if va + size - hi < SPLIT else up(hi, 4); d = bytearray([BLANK]) * max(0, min(hi, va + in_file) - lo)
            for a, b in keep:
                e = min(b, va + in_file)
                if lo <= a < hi and a < e: d[a - lo:e - lo] = whole[a - va:e - va]
            for a, v in fill.items():
                if lo <= a < lo + len(d): d[a - lo:a - lo + 4] = v
            out.append(dict(name=name if not i else f'{name}{i + 1}', va=lo, size=hi - lo, data=bytes(d), flags=fl))
    count['library'] = sum(n for a, n, w in G.rows['stay'])
    for nm, like, new in (('.text', '.text', 'GAME'), ('.rdata', '.rdata', 'GAME_RD'), ('.data', '.data', 'GAME_RW')):
        q = next(q for q in L.sec if q[0] == nm); lo = max(q[1], L.low); out.append(dict(name=new, va=lo, size=q[1] + q[2] - lo, data=L.rd(lo, max(0, min(q[4], q[2]) - (lo - q[1]))), flags=flags[like]))
    other = [q[0] for q in L.sec if q[0] not in ('.text', '.rdata', '.data', '.reloc')]
    if other: stop(f'the linker made sections that this tool has no place for: {", ".join(other)}. A #pragma that names a section of its own is the likely reason')
    out.sort(key=lambda q: q['va'])
    for i, q in enumerate(out):      # no section of the original is without bytes in the file; and which of its end pages is read only depends on the neighbour that shares it
        if not q['data'].rstrip(b'\0'): q['data'] = bytes(min(4, q['size'])); q['keep'] = True
        if not q['flags'] & 1:
            head = i and up(out[i - 1]['va'] + out[i - 1]['size'], 4096) > q['va'] // 4096 * 4096 and out[i - 1]['flags'] & 1; tail = i + 1 < len(out) and up(q['va'] + q['size'], 4096) > out[i + 1]['va'] and out[i + 1]['flags'] & 1
            q['flags'] = q['flags'] & ~0x30 | (0 if head else 0x10) | (0 if tail else 0x20)
    return out, count

def write_file(G, S):
    d = G.X.b; c = xbewrite.carried(d); b, marks, lay = xbewrite.write(S, c, G.X.entry, G.X.thunk, u(d, 'I', 0x12c)[0], u(d, 'I', 0x180)[0], placed=True); return b, xbewrite.count(marks, u(b, 'I', 0x108)[0])

TRIED = 843776                    # so many bytes more than the original a program took that still ran (docs/xbox/first-run.md, "The moved program")
CONSOLE = 64 << 20                # the console's memory, in bytes
def pages(sections, base, headers):
    """how much memory a program takes, in bytes: whole pages, those of sections that are loaded with it"""
    P = set(range(base // 4096, up(base + headers, 4096) // 4096))
    for va, size, fl in sections:
        if fl & 2: P |= set(range(va // 4096, up(va + size, 4096) // 4096))
    return 4096 * len(P)

# ---------------------------------------------------------------- 5. the checks
def check_file(G, L, S, out, fail):
    """the finished file, read back"""
    x = Xbe(out); X = G.X; lo = L.low
    if [q[0] for q in x.sec] != [q['name'] for q in S]: fail(f'the file has the sections {[q[0] for q in x.sec]}'); return x
    end = x.base + x.hdr
    for q, (n, va, vs, ra, rs, fl) in zip(S, x.sec):
        if va < end or va + vs > x.base + x.image: fail(f'section {n} lies over another one or beyond the program')
        end = va + vs; b = x.b[ra:ra + rs]
        if (va, vs) != (q['va'], q['size']) or b.ljust(vs, b'\0') != bytes(q['data']).ljust(vs, b'\0'): fail(f'section {n} is not in the file as it was made')
        i = next(i for i in range(len(S)) if S[i] is q)
        if hashlib.sha1(struct.pack('<I', rs) + b).digest() != x.b[u(x.b, 'I', 0x120)[0] - x.base + 0x38 * i + 36:][:20]: fail(f'the checksum of section {n} is wrong')
    if (x.entry, x.thunk, x.tls) != (X.entry, X.thunk, X.tls): fail('the start address, the kernel\'s table or the threads\' table is not the original\'s')
    # ---- Microsoft's part: byte for byte the owner's, but for the links into the game; and these lead to the new functions
    link = {a: n for a, k, n in G.rows['call']}; skip = {i for a in link for i in range(a, a + 4)}
    for k in ('stay', 'number'):
        for a, n, w in G.rows[k]:
            if any(p != q and a + i not in skip for i, (p, q) in enumerate(zip(x.rd(a, n), X.rd(a, n)))) or len(x.rd(a, n)) != n: fail(f'Microsoft\'s part at {a:#x} is not the original\'s')
    for a, n in link.items():
        to = a + 4 + u(x.rd(a, 4), 'i')[0] & 0xffffffff; old = a + 4 + u(X.rd(a, 4), 'i')[0] & 0xffffffff; names = {r.name for r in G.P.at.get(old, {}).values()}
        if to != L.pub.get(n): fail(f'the call at {a:#x} in Microsoft\'s part leads to {to:#x} and not to {plain(n)}')
        if ours.base_name(n) not in names: fail(f'tools/xbox/link/library-part.tsv has a call of {plain(n)} at {a:#x}, but the original does not call it there')
    if x.u32(L.start0) != L.pub['_free_start'] or x.u32(L.start1): fail('the C library\'s list of what to call at the start does not lead to free_start')
    # ---- every address that the linker wrote leads into the game's new part or to something of Microsoft's
    stay = sorted((a, a + n) for k in ('stay', 'memory', 'number') for a, n, w in G.rows[k]); starts = [q[0] for q in stay]; new = [(q['va'], q['va'] + q['size']) for q in S if q['va'] >= lo]
    for a in L.moved:
        if a < lo: continue
        v = x.u32(a); i = bisect.bisect_right(starts, v) - 1
        if not any(p <= v <= q for p, q in new) and not (i >= 0 and v < stay[i][1]): fail(f'at {a:#x} ({whose(L, a)}) stands the address {v:#x}, where the program has nothing')
    return x

def whose(L, a):
    if not hasattr(L, 'spans'): L.spans = sorted((at, at + L.objs[r].sections[n - 1].size, r, n) for (r, n), at in L.at.items())
    i = bisect.bisect_right(L.spans, (a, 1 << 33)) - 1
    while i >= 0 and i > bisect.bisect_right(L.spans, (a, 1 << 33)) - 6:
        lo, hi, r, n = L.spans[i]
        if lo <= a < hi: return L.title(r, n)
        i -= 1
    return 'unknown'

ALIGNED = {0x14, 0x15, 0x28, 0x29, 0x2b, 0x51, 0x52, 0x53, 0x54, 0x55, 0x56, 0x57, 0x58, 0x59, 0x5c, 0x5d, 0x5e, 0x5f, 0xc2, 0xc6}      # 0f xx, for four numbers at once: a place in memory must be on a 16-byte line
def lines_of_16(L, fail):
    """the original's own code has no such instruction with a variable; code of yours can have one, and the variable may stand elsewhere after the next change"""
    n = 0
    for (rel, num), a in L.at.items():
        o = L.objs[rel]; x = o.sections[num - 1]; d = x.data; R_ = {off: k for off, k, t in x.relocs if t == DIR32}
        if not x.flags & 0x20 or not d or not any(d[i] == 0x0f and d[i + 1] in ALIGNED for off in R_ for i in range(max(0, off - 4), off - 2)): continue
        i = 0
        while i < len(d) and (q := x86len.one(d, i, i)):      # from the function's start on, instruction by instruction; behind the last one stand its tables
            off = next((j for j in range(i + 3, i + q[0]) if j in R_), None) if d[i] == 0x0f and d[i + 1] in ALIGNED else None; i += q[0]
            if off is None: continue
            y = o.symbols[R_[off]]; to = L.where(rel, y); n += 1; to = None if to is None else to + u(d, 'I', off)[0] & 0xffffffff
            if to is not None and to % 16: fail(f'{L.title(rel, num)} uses an instruction for four numbers at once on {plain(y.name)}, and that stands at {to:#x}, on no 16-byte line: give it __declspec(align(16))')
    return n

def leans(G, L, fail):
    n = 0
    for rel, var, x, y, what in LEANS:
        o = L.objs.get(rel); z = next((z for z in o.symbols if z and z.sec > 0 and z.name == '_' + var), None) if o else None
        if z is None: fail(f'{rel} has no {var} any more, on which something leans ({what}). If it has another name now, correct LEANS in tools/xbox/link/free.py'); continue
        a = L.where(rel, z); g = G.P.syms.get(f'xbox/{rel} {var}') or G.P.syms.get(var)
        if a is None: continue                   # nothing uses it any more
        if g is None or L.rd(a + x, y - x) != G.X.rd(g + x, y - x): fail(f'{rel}, {var}: {what}. Now other bytes stand there')
        else: n += 1
    for rel, var, x, y, other, what in BEHIND:
        o = L.objs.get(rel); z = next((z for z in o.symbols if z and z.sec > 0 and z.name == '_' + var), None) if o else None; a = L.where(rel, z) if z else None
        if not any(f == other and p <= a + x and a + y <= p + L.objs[f].sections[k - 1].size for (f, k), p in L.at.items()) if a is not None else z is None: fail(f'{rel}, {var}: {what}. Now something else can stand there: give {var} the room that it lacks')
        else: n += 1
    for rel, var, header, what in LINE16:
        o = L.objs.get(rel); z = next((z for z in o.symbols if z and z.sec > 0 and z.name == '_' + var), None) if o else None; a = L.where(rel, z) if z else None
        if z is None or a is not None and a % 16: fail(f'{rel}, {var}: {what}. ' + (f'Now it stands at {a:#x}: it needs __declspec(align(16)) in {header} and in its own file' if z else 'It is not there any more: if it has another name now, correct LINE16 in tools/xbox/link/free.py'))
        else: n += 1
    return n

def known_by_address(L, fail):
    """a pointer compared with a function's address: if the linker made that function one with another, both would be taken for it"""
    names = collections.defaultdict(set); F = set()
    for (rel, num), a in L.at.items(): names[a] |= {plain(y.name) for y in L.objs[rel].syms_in(num) if y.type == 0x20 and not y.value}
    for (f, n), a in L.static.items(): names[a].add(plain(n)) if a in names else None
    for (rel, num), a in L.at.items():
        o = L.objs[rel]; x = o.sections[num - 1]; d = x.data
        if not x.flags & 0x20 or not d: continue
        for off, k, t in x.relocs:
            if t != DIR32 or not (off and d[off - 1] == 0x3d or off > 1 and d[off - 2] == 0x81 and (d[off - 1] >= 0xf8 or 0x38 <= d[off - 1] < 0x40) or off > 2 and d[off - 3] == 0x81 and 0x78 <= d[off - 2] < 0x80 or off > 3 and d[off - 4] == 0x81 and d[off - 3] == 0x7c or off > 5 and d[off - 6] == 0x81 and (d[off - 5] == 0x3d or 0xb8 <= d[off - 5] < 0xc0)): continue
            y = o.symbols[k]; to = L.where(rel, y)
            if y.type == 0x20 and to in names: F.add(to)
    for a in F:
        if len(names[a]) > 1: fail(f'a pointer is compared with the address of a function that the linker made one with others of the same code: {", ".join(sorted(names[a])[:5])}. Give them different code')
    return len(F)

def numbers_as_addresses(G, tree, fail):
    rx = re.compile(r'/\*.*?\*/|//[^\n]*|"(?:\\.|[^"\\\n])*"', re.S); n = 0
    for p in sorted(q for d in ('src', 'include') for e in ('*.c', '*.cpp', '*.h') for q in (tree / d).rglob(e)):
        t = rx.sub(lambda m: re.sub(r'[^\n]', ' ', m[0]), p.read_text(errors='replace'))
        for m in re.finditer(r'\*+\s*(?:const\s*)?\)\s*\(?\s*(0[xX][0-9a-fA-F]+|[1-9]\d{4,})', t):
            v = int(m[1], 0)
            if not G.X.base <= v < G.end: n += 1
            else: fail(f'{p.relative_to(tree)}, line {t.count(chr(10), 0, m.start()) + 1}: the number {m[1]} is used as an address of the program. Nothing of the game stands at a fixed place here: use the name')
    return n

# ---------------------------------------------------------------- 6. what differs from the original
def nice(n): m = re.match(r'\?(\w+)@\?\w+\?\?(\w+)@', n); return f'{m[1]} in {m[2]}' if m else re.sub(r'\$\d+$', '', plain(n))
class Compare:
    def __init__(s, G, L):
        s.G = G; s.L = L; s.new = []; s.changed = []; s.vars = []; s.gone = []; s.gone_v = []; s.rows = []; s.same = s.same_v = 0; done = set(); there = set()
        for (rel, num), a in sorted(L.at.items(), key=lambda q: q[1]):
            o = L.objs[rel]; x = o.sections[num - 1]; f = 'xbox/' + rel
            if x.flags & 0x20:
                for y in o.syms_in(num):
                    if y.type != 0x20 or (a, rel, y.name) in done: continue
                    done.add((a, rel, y.name)); n = plain(y.name); size = min([z.value for z in o.syms_in(num) if z.type == 0x20 and z.value > y.value] + [x.size]) - y.value
                    row = G.P.fn.get((f, n)); g = row.address if row else G.P.pub.get(n) if y.cls == 2 else G.P.syms.get(f'{f} {n}'); there.add((f, n))
                    if rel not in s.L.game: s.rows.append((a + y.value, size, None, 'of the tool', n, rel)); continue
                    w = 'new' if g is None else s.function(rel, x, y, size, g, row); s.rows.append((a + y.value, size, g, 'the same' if w is None else 'new' if g is None else 'changed', n, rel))
                    if w is None: s.same += 1
                    elif g is None: s.new.append((rel, n, a + y.value, None, f'{size:,} bytes'))
                    else: s.changed.append((rel, n, a + y.value, g, w))
        there |= {(f'xbox/{f}', plain(n)) for f, n in L.static if f}; names = {n for f, n in there}; stands = {r.address for r in G.P.rows if (r.file, r.name) in there}      # (several functions of the same code stand at one place, there and here)
        has = {('xbox/' + rel, plain(y.name)) for rel, o in L.objs.items() for y in o.symbols if y and y.type == 0x20 and y.sec > 0}
        for r in G.P.rows:
            if r.kind in ('function', 'static') and (r.file, r.name) not in there and not (r.kind == 'function' and r.name in names) and not ((r.file, r.name) in has and r.address in stands): s.gone.append((r.file[5:], r.name, None, r.address, 'nothing in the program uses it' if (r.file, r.name) in has else 'the compiled file does not have it: the source has it no more, or nothing in its file uses it'))
        s.blocks(); s.left()

    def leads(s, a, off, t, add): g = u(s.G.X.rd(a + off, 4) or bytes(4), 'I')[0]; return ((a + off + 4 + g if t == REL32 else g) - add) & 0xffffffff      # where the original's link at a + off leads
    def is_it(s, rel, y, to, here=None):
        """does the original have at `to` what this symbol of ours names?"""
        P = s.G.P; f = 'xbox/' + rel; o = s.L.objs[rel]; n = plain(y.name); b = ours.base_name(y.name)
        if here and y.sec == here[0]: return to == here[1] + y.value
        if y.name.startswith(('__real@', '??_C', '__xmm@')) or y.name.startswith('$') and y.sec > 0:      # a number, a text, a table without a name: by what is in it
            x = o.sections[y.sec - 1] if y.sec > 0 else next((q.sections[z.sec - 1] for q in s.L.objs.values() for z in q.symbols if z and z.name == y.name and z.sec > 0), None)
            if x is None or x.data is None: return False
            d = x.data[y.value:] if y.name[0] != '$' else x.data[y.value:min([z.value for z in o.syms_in(y.sec) if z.value > y.value] + [x.size])]; return d.rstrip(b'\0') == s.G.X.rd(to, len(d)).rstrip(b'\0')
        if y.name in s.L.used: return to == s.L.used[y.name]
        for g in ((P.fn[(f, n)].address if (f, n) in P.fn else None), P.syms.get(f'{f} {b}') if y.cls == 3 else None, P.pub.get(n) if y.cls == 2 else None, P.syms.get(b) if y.cls == 2 else None):
            if g is not None: return g == to
        room = s.G.rooms.get((rel, o.sections[y.sec - 1].name)) if y.sec > 0 else None      # a variable that no list names: by its place in the file's block
        return room is not None and to == room[0] + y.value and room[1] == o.sections[y.sec - 1].size
    def function(s, rel, x, y, size, g, row):
        """None: the function is the original's but for addresses. Else in words what differs"""
        d = x.data[y.value:y.value + size]; G = s.G.X; old = row.bytes if row and row.bytes != '-' else size
        if old != size: return f'{old:,} bytes before, {size:,} now'
        pos = 0; e = G.rd(g, size); uses = []; o = s.L.objs[rel]
        for off, k, t in sorted(x.relocs):
            if not y.value <= off < y.value + size: continue
            off -= y.value
            if d[pos:off] != e[pos:off]: return 'other instructions'
            pos = off + 4; z = o.symbols[k]; to = s.leads(g, off, t, u(d, 'i', off)[0])
            if not s.is_it(rel, z, to, (x.num, g - y.value)): uses.append(nice(z.name) if not z.name.startswith(('__real@', '??_C')) else s.shown(rel, z))
        if d[pos:] != e[pos:]: return 'other instructions'
        return 'uses something else: ' + ', '.join(list(dict.fromkeys(uses))[:4]) if uses else None
    def shown(s, rel, y):
        if y.name.startswith('__real@'): h = bytes.fromhex(y.name[7:])[::-1]; return 'the number %g' % u(h, 'f' if len(h) == 4 else 'd')[0]
        o = s.L.objs[rel]; return 'the text ' + repr(o.sections[y.sec - 1].data[y.value:].split(b'\0')[0][:30].decode('latin1')) if y.sec > 0 else 'a text'

    def blocks(s):
        """the variables, a file's block at a time"""
        P = s.G.P; X = s.G.X; seen = set()
        for rel in s.L.order:
            o = s.L.objs[rel]; f = 'xbox/' + rel
            if rel not in s.L.game: continue
            for x in o.sections:
                if x.name not in ('.data', '.rdata', '.bss') or x.sel or not x.size: continue
                ys = [y for y in o.syms_in(x.num) if y.cls in (2, 3)]; V = [(y, y.value, e) for y, e in zip(ys, [z.value for z in ys[1:]] + [x.size]) if e > y.value]; room = s.G.rooms.get((rel, x.name)); at = s.L.at.get((rel, x.num)); prev = room[0] if room else None; whole = room and room[1] == x.size
                for y, lo, hi in V:
                    b = ours.base_name(y.name); g = P.syms.get(f'{f} {b}') if y.cls == 3 else P.syms.get(b); a = at + lo if at is not None else None; n = nice(y.name)
                    if g is None and whole: g = room[0] + lo
                    if g is None and prev and x.data is not None and s.contents(rel, x, lo, hi, prev) is None: g = prev      # no list names it, but it stands there right behind the one before
                    w = ('new' if x.data is not None else 'new (or one that nothing in the original leads to)') if g is None else s.contents(rel, x, lo, hi, g, room); prev = None if g is None else g + hi - lo; seen.add((f, b)); s.rows.append((a or 0, hi - lo, g, 'the same' if w is None else 'new' if g is None else 'changed', n, rel))
                    if w is None: s.same_v += 1
                    else: s.vars.append((rel, n, a, g, w))
            for y in o.symbols:            # of a C file, without `static` and without a value: the linker places each by itself
                if not y or y.cls != 2 or y.sec or not y.value or y.name in seen: continue
                seen.add(y.name); b = ours.base_name(y.name); g = P.syms.get(b); a = s.L.pub.get(y.name); size = s.G.rooms.get((rel, 'common ' + b), (0, None))[1]
                w = 'new' if g is None else None if size in (None, y.value) else f'{size:,} bytes before, {y.value:,} now'; s.rows.append((a or 0, y.value, g, 'the same' if w is None else 'new' if g is None else 'changed', b, rel)); s.same_v += w is None
                if w: s.vars.append((rel, b, a, g, w))
    def contents(s, rel, x, lo, hi, g, room=None):
        """None: the original has the variable x[lo:hi] at g. Else what differs"""
        X = s.G.X; o = s.L.objs[rel]; i = bisect.bisect_right(s.G.stops, g); old = s.G.stops[i] - g if i < len(s.G.stops) else hi - lo; n = hi - lo
        size = f'{old:,} bytes at the most before, {n:,} now'
        if x.data is None: return ('a value before, none now' if any(X.rd(g, n)) else size if n > old else None)
        d = s.L.want(rel, x, lo, hi); e = X.rd(g, n); pos = 0
        if room and g == room[0] + room[1]: return 'new'
        for off, k, t in sorted(x.relocs):
            if not lo <= off < hi: continue
            off -= lo
            if d[pos:off] != e[pos:off]: return size if n > old else 'other contents'
            pos = off + 4; y = o.symbols[k]
            if not s.is_it(rel, y, s.leads(g, off, t, u(d, 'i', off)[0])): return size if n > old else f'other contents: {nice(y.name) if not y.name.startswith("??_C") else s.shown(rel, y)}'
        if d[pos:] != e[pos:]: return size if n > old else 'other contents'
        return size if n > old and any(X.rd(g + old, n - old)) else None
    def left(s):
        """what of the original's variables none of ours stands for: one that was taken out, or the end of a table that became shorter. Looked for where a file's block has another size than the original's"""
        names = collections.defaultdict(set); T = []; stops = s.G.stops
        for k, a in s.G.P.syms.items(): names[a].add(k.rsplit(' ', 1)[-1])
        for a, n, g, w, m, f in s.rows:
            if g is not None: T.append((g, g + n if w == 'the same' else min([g + n, *stops[bisect.bisect_right(stops, g):][:1]]), m))
        T.sort()
        for (rel, part), (a, size) in s.G.rooms.items():
            o = s.L.objs.get(rel); xs = [x for x in o.sections if x.name == part and not x.sel] if o else []
            if part[0] == '.' and sum(x.size for x in xs) == size: continue
            at = a; last = None
            for g, e, m in T[bisect.bisect_left(T, (a,)):bisect.bisect_left(T, (a + size,))] + [(a + size, 0, None)]:
                cut = [at, *(z for z in stops if at < z < g), g] if g > at else []
                for p, q in zip(cut, cut[1:]):
                    if names[p]: s.gone_v.append((rel, ', '.join(sorted(map(nice, names[p]))), None, p, 'no variable of the source stands for it any more'))
                    elif any(s.G.X.rd(p, q - p)) or last and q - p >= 16: s.gone_v.append((rel, last or 'the first variable', None, p, f'{q - p:,} bytes of the original\'s are not there any more: it is shorter now, or one behind it that no list names was taken out or stands among the new ones'))
                at = max(at, e); last = m or last

def output(p, tree):
    """may the result go there? The owner's file is what every proof rests on, and a source file is gone when a program is written over it"""
    q = p.resolve()
    if q.is_dir(): stop(f'-o {p}: that is a folder')
    if q.suffix.lower() in ('.txt', '.tsv'): stop(f'-o {p}: the report and the list of addresses are written beside the program with the endings .txt and .tsv, so the program needs another one')
    if q.exists() and q.samefile(DEFAULT) or any(d.exists() and d.samefile(R / 'original') for d in q.parents if (R / 'original').exists()): stop(f'-o {p}: the folder of the original game is not written to')
    if R in q.parents and q.relative_to(R).parts[0] not in ('work', 'build') or tree in q.parents: stop(f'-o {p}: in the project the result goes below work/ or build/ only, which git leaves alone')
    if q.exists() and q.open('rb').read(4) != b'XBEH': stop(f'-o {p}: that file is there and is no Xbox program')
    if q.exists() and R not in q.parents and hashlib.sha1(q.read_bytes()).hexdigest() == SHA1: stop(f'-o {p}: that is the original game\'s program, and it would be gone. Give the result another name')
    return q

def main(argv, spoil=None):
    ap = argparse.ArgumentParser(prog='free.py', usage='python3 -I tools/xbox/link/free.py [--tree FOLDER] [-o OUT.xbe] [--jobs N] | --test      (-h: what it does)', add_help=False, allow_abbrev=False)
    ap.add_argument('--tree', default=os.environ.get('SH4_XBOX_TREE', 'xbox')); ap.add_argument('-o'); ap.add_argument('--jobs', type=int, default=4); A = ap.parse_args(argv)
    tree = (R / A.tree).resolve(); tag = '' if tree == R / 'xbox' else '-' + re.sub(r'[^A-Za-z0-9]+', '-', tree.name)
    if A.jobs < 1: stop('--jobs: one compiler at least')
    if not (tree / 'src').is_dir() or not (tree / 'include').is_dir() or R not in tree.parents: stop(f'{tree}: a tree is a folder in this project with src and include in it')
    lack = [str(p.relative_to(R)) for p in (WIBO, BIN, R / 'toolchain/msvc7.0/Include', DEFAULT) if not p.exists() and not (p == WIBO and os.name == 'nt')]
    if lack: stop(f'missing: {", ".join(lack)} (xbox/README.md, "Set it up")')
    out = output(pathlib.Path(A.o), tree) if A.o else OUT / f'free{tag}.xbe'; out.parent.mkdir(parents=True, exist_ok=True); OUT.mkdir(parents=True, exist_ok=True)
    lock = open(OUT / f'free{tag}.lock', 'w'); fcntl.flock(lock, fcntl.LOCK_EX)      # two runs on one tree would write over each other's objects: the second waits
    beside = lambda e: out.with_suffix(e)
    for e in ('.txt', '.tsv'):
        if beside(e).exists(): beside(e).replace(beside('.before' + e))
    part = out.with_name(out.name + '.part')    # the program has this name until the checks are done and the report is written: a run that is stopped leaves no file with the result's name
    out.unlink(missing_ok=True); part.unlink(missing_ok=True)      # an old result must not pass for a new one
    text = []; faults = []; notes = []
    def say(s): print('  ' + s, flush=True); text.append('  ' + s)
    def fail(s): faults.append(s)
    print(f'THE SOURCE AS IT STANDS in {tree.relative_to(R)}/', flush=True); G = Original(); where = R / f'build/xbox/free{tag}'
    files = sorted(q for e in ('*.c', '*.cpp') for q in (tree / 'src').rglob(e)); rels = [f.relative_to(tree).as_posix() for f in files]
    if len({r.rsplit('.', 1)[0].lower() for r in rels}) != len(rels): stop('two source files differ only in the end of their names (.c, .cpp): their compiled files would be one')
    B, n = build(files + [R / 'tools/xbox/link/free_start.c'], tree, where, A.jobs); objs = {r: Obj(o) for r, o in zip(rels, B)}; extra = {'tools/xbox/link/free_start.c': Obj(B[-1])}
    say(f'{len(files)} source files, {n} compiled now'); filled, pict = pictures(objs, G, notes)
    put_on_line(objs, G, filled); Program.game = set(objs); Program.pict = {r: {x.num: bytes(b[u(b, "I", 20 + u(b, "H", 16)[0] + 40 * x.num - 20)[0]:][:x.size]) for x in objs[r].sections if x.data is not None} for r, b in filled.items()}
    L = Program(G, objs, {r: bytes(b) for r, b in filled.items()}, extra, OUT / f'free{tag}-link'); S, took = assemble(G, L); b, head = write_file(G, S)
    if spoil: b = spoil(L, S, b)
    part.write_bytes(b)
    # ---- the checks
    for l in dict.fromkeys(L.bad): fail(l)
    x = check_file(G, L, S, part, fail); m = pages([(q['va'], q['size'], q['flags']) for q in S], G.X.base, x.hdr); m0 = pages([(q[1], q[2], q[5]) for q in G.X.sec], G.X.base, G.X.hdr)
    size = {q['name']: q['size'] for q in S}; say(f'linked: {size["GAME"]:,} bytes of code, {size["GAME_RD"]:,} of numbers, texts and tables, {size["GAME_RW"]:,} of variables, from {L.low:#x} on; {L.links:,} links looked at')
    n16 = lines_of_16(L, fail); nl = leans(G, L, fail); nf = known_by_address(L, fail); numbers_as_addresses(G, tree, fail)
    if m > CONSOLE: fail(f'the program takes {m:,} bytes of memory when it starts, and the console has {CONSOLE:,} for everything')
    text.append(''); print()
    say('FROM YOUR default.xbe, because the source does not have it:')
    say(f'  Microsoft\'s library: {took["library"]:,} bytes of code, tables and variables, and {took["numbers"]} bytes of numbers that it reads among the game\'s')
    say(f'  pictures: {pict:,} bytes in the game\'s variables; the title picture, {took["title picture"]:,}')
    say(f'  the headers\' signature, certificate, logo and settings, {head.get("carried", 0):,} bytes; a list of Microsoft\'s functions behind the program (.XTLID), {took["list of functions"]:,}')
    for l in notes: say('  ' + l)
    say('WHAT STANDS AT A FIXED ADDRESS: Microsoft\'s library, where the original has it. Of the game nothing: ' + (f'the library\'s {len(G.rows["call"])} calls into the game and its list of what to call at the start lead to the new places. At the game\'s old places the program has no memory, or CC where a page is Microsoft\'s too' if not faults else 'but see CHECK FAILED'))
    say(f'MEMORY: {m:,} bytes when it starts, {abs(m - m0):,} {"more" if m >= m0 else "fewer"} than the original' + (f'. MORE THAN WAS TRIED: with {TRIED:,} the game ran in the emulator, with 1 MB more, and a smaller STACK_SIZE, it stopped in the first seconds' if m - m0 > TRIED else ''))
    say(f'looked at: {n16} instructions for 16-byte lines; {nl} of {len(LEANS) + len(BEHIND) + len(LINE16)} places that lean on where a variable stands find it so (LEANS in this tool); {nf} functions are known by their address')
    # ---- what differs
    C = Compare(G, L); lines = ['']; p_ = lines.append; short = lambda a: '' if a is None else f'{a:#x}'
    def table(title, T):
        p_(f'{title}: {len(T)}')
        for rel, n, a, g, w in sorted(T, key=lambda q: (q[0], q[3] or 0, q[1])): p_(f'    {n}  ({rel})  {w}' + (f'; {short(g)} in the original' if g else '') + (f', {short(a)} now' if a and g else f'; at {short(a)}' if a else ''))
    mine = len(C.changed) + len(C.new) + len(C.vars) + len(C.gone) + len(C.gone_v); p_('WHAT DIFFERS from the original:' + (' NOTHING. Every function and variable is the original\'s; only the addresses are others' if not mine else ''))
    for T, t in ((C.changed, '  FUNCTIONS CHANGED'), (C.new, '  NEW FUNCTIONS'), (C.gone, '  functions of the original that are NOT in the program any more'), (C.vars, '  VARIABLES AND TABLES that are new or have other contents'),
                 (C.gone_v, '  variables and tables of the original that are NOT in the program any more, or are shorter')):
        if T: table(t, T)
    p_(f'  The same but for addresses: {C.same:,} functions, {C.same_v:,} variables and tables')
    if len(C.changed) > 1:
        p_('  (A function that you did not touch may be among those changed: the compiler puts small functions into others, and chooses anew in which registers the functions of a file')
        p_('   hand over their values. Its callers are compiled with it, so all fits)')
    changed = [tree / r for r in sorted({q[0] for q in C.changed + C.new})]; W = warnings_of(changed, tree, where) if 0 < len(changed) <= WARN else []
    if len(changed) > WARN: p_(f'THE COMPILER WAS NOT ASKED FOR WARNINGS: {len(changed)} files have changed functions, and it is asked for {WARN} at the most')
    where_ = collections.defaultdict(set); bare = set()      # a variable without a value and without `static`, written in more than one file: C allows it, and the linker makes them one without a word
    for rel, o in objs.items():
        for y in o.symbols:
            if y and y.cls == 2 and (y.sec > 0 or not y.sec and y.value) and y.type != 0x20: where_[y.name].add(rel); bare |= {y.name} if not y.sec else set()
    for n in sorted(n for n in bare if len(where_[n]) > 1): p_(f'ONE VARIABLE FOR THE LINKER, written in {len(where_[n])} files: {plain(n)} ({", ".join(sorted(where_[n])[:4])}). If they are meant to be several, give one another name or `static`')
    if W: p_('THE COMPILER SAYS about the files with changed functions (some of it is true of the original\'s lines too):'); lines += ['    ' + l for l in W]
    if L.said: p_('THE LINKER SAYS:'); lines += ['    ' + l[:300] for l in L.said[:200]]
    failed = [f'CHECK FAILED: {len(faults)}'] + ['    ' + l for l in faults[:200]] if faults else []
    beside('.txt').write_text('\n'.join([f'{out.name}, {time.strftime("%Y-%m-%d %H:%M")}, from {tree.relative_to(R)}/', *text, *lines, *failed]) + '\n')
    beside('.tsv').write_text('address\tbytes\tin_the_original\tstate\tname\tfile\n' + ''.join(f'{short(a) if a else ""}\t{z}\t{short(g)}\t{w}\t{n}\t{r}\n' for a, z, g, w, n, r in sorted(C.rows, key=lambda q: (q[0], q[4]))))
    print('\n'.join(l[:230] for l in lines[:90]) + (f'\n... {len(lines) - 90} more lines in {beside(".txt").name}' if len(lines) > 90 else ''))
    if failed: print('\n'.join(l[:330] for l in failed[:41]) + (f'\n... {len(failed) - 41} more in {beside(".txt").name}' if len(failed) > 41 else ''))      # never cut away by a long list above it
    shutil.rmtree(L.D, ignore_errors=True)      # the linker's files, some 60 MB: only a run that made no program leaves them, to look at
    os.replace(part, out)
    print(('MADE' if not faults else 'MADE, BUT A CHECK FAILED (above)') + f': {out.relative_to(R) if R in out.parents else out}, {len(b):,} bytes, SHA-1 {hashlib.sha1(b).hexdigest()}. The report and every address: {beside(".txt").name}, {beside(".tsv").name} beside it')
    return 1 if faults else 0

# ---------------------------------------------------------------- 7. the check of the checks: --test
# These changes are made in a copy of the tree, all at once; each must be reported. (file, the text there or None for a new file, ours, words of the report, what it is)
WALK = 'src/sh4/game/player/player_normal.c'; NOISE = 'src/sh4/game/effect/filter/game_filter_noise.c'; NEWFILE = 'src/sh4/game/player/planted_file.c'
PLANTED = [
    (WALK, '    move = 13.0f * ui_work->move * (1.0f + ui_work->run);\n', '    move = planted_speed(ui_work->run) * ui_work->move * (1.0f + ui_work->run);\n    if (planted_count % 100 > 50) move *= 1.0f + planted_speed(0.0f) * 0.001f;\n',
        r'^    move_normal  .*182 bytes before, \d+ now', 'a function made longer than its room'),
    ('include/planted.h', None, 'extern int planted_count;\nfloat planted_speed(float run);\nconst char *planted_name(void);\n', '', ''),
    (WALK, '#include "player.h"\n', '#include "player.h"\n#include "planted.h"\n', '', ''),
    (NEWFILE, None, '#include "planted.h"\nint planted_count;\nstatic float speeds[3] = { 19.53125f, 7.25f, 13.0f };\nfloat planted_speed(float run) { return speeds[++planted_count / 60 % 3] + run * 0.8125f; }\n', r'^    planted_speed  .*new|^    planted_speed  \(', 'a new file with a new function'),
    (NEWFILE, '', '', r'^    planted_count  .*new', 'a new variable'), (NEWFILE, '', '', r'^    speeds  .*new', 'a new table'),
    (NOISE, '{ 28, 0, 0, 0, 0 }', '{ 16, 0, 0, 0, 0 }', r'^    def_tbl  .*other contents', 'a number changed in a table'),
    (NOISE, 'static FilterNoise def_tbl_latter[13]', 'static FilterNoise def_tbl_latter[11]', '', ''),
    (NOISE, '    { 48, 0, 0, 0, 0 }                          /* GAME_STAGE_SPIRAL */\n};\nstatic FilterNoise target;', '};\nstatic FilterNoise target;', r'^    def_tbl_latter  .*it is shorter now', 'a table made shorter'),
    ('src/sh4/game/misc/misc_title.c', 'static float scale_ratio', 'float scale_ratio', r'^    scale_ratio in exec_mist  .*no variable of the source', 'a variable taken out'),
    (NOISE, '(100, 100, 32, 1, 128)', '(100, 100, 32, 1, 77)', r'^    GameFilterNoiseDraw  .*other instructions', 'a number changed in a function'),
    ('src/sh4/game/player/player_another_ui.c', None, None, r'^    PlayerAnotherGetUI  .*uses something else: .*the number 19\.5312', 'a number that the program lacks'),
    ('src/sh4/game/misc/misc_result.c', 'int id_result[8] = { 0x128,', 'int id_result[12] = { 0x128, 0x128, 0x128, 0x128, 0x128,', r'^    id_result  .*now', 'a table made longer'),
    ('src/pc/save_file.cpp', 'save_name[] = L"GAME DATA";', 'save_name[] = L"GAME DATA OF MINE";', r'^    save_name  .*now', 'a text made longer'),
    ('src/pc/movie.cpp', None, None, r'^    \S*planted_object\S*  .*new', 'a new global object, whose function must be called before main'),
    ('src/sh4/sys/sound/sf_sound.c', 'SD_SEQ_MANAGER seqMan[8] = {', 'int planted_table[3] = { 1, 2, 3 };\nSD_SEQ_MANAGER seqMan[8] = {', r'labelTable: .*Now other bytes', 'something put behind a table that is read beyond its end'),
    ('src/sh4/game/misc/misc_title.c', '    return p->is_handle_end;', '    return 1;', r'a pointer is compared .*seq_draw_title_handling', 'a function that is known by its address, with the same code as another'),
    (NEWFILE, '', 'static float four[5] = { 1.0f, 2.0f, 3.0f, 4.0f, 5.0f };\nvoid planted_line(void) { int b; if (planted_count) b = 3; four[b] = 0.0f; __asm { movaps xmm0, four } __asm { movaps xmm1, four + 4 } }\n', r'planted_line .*on no 16-byte line', 'an instruction for 16-byte lines on a variable that stands elsewhere'),
    (NEWFILE, '', '', r"local variable 'b'", 'a variable that has no value'),
    (NEWFILE, '', 'void *planted_place(void) { return *(void **)0x2a2ef4; }\n', r'the number 0x2a2ef4 is used as an address', 'a number used as an address of the original'),
    (NEWFILE, '', 'const char *planted_name(void) { return "a text of mine"; }\n', r'^    planted_name  \(', 'a new text, in a new function'),
    ('include/sys_apps.h', 'extern __declspec(align(16)) sfObj sf_obj_work', 'extern sfObj sf_obj_work', '', ''),
    ('src/sh4/sys/apps/sf_obj.c', '__declspec(align(16)) sfObj sf_obj_work', 'sfObj sf_obj_work', r'sf_obj_work: .*it needs __declspec', 'the request for a 16-byte line taken from the variable that must stand on one, and a variable put in front of it'),
    ('src/sh4/game/gamemain/save_data.c', None, None, r'save_data: .*Now something else can stand there', 'a variable behind the one that is written beyond its end'),
    ('src/sh4/sys/apps/sf_obj.c', None, None, r'^    aa_planted  .*new', 'the variable put in front of sf_obj_work, in a block without values'),
    (WALK, '    pos[1] = p->pos[1];\n}\n', "    pos[1] = p->pos[1];\n    if (planted_count < 0) { planted_line(); planted_place(); planted_name(); }\n}\n", '', ''),
    (None, None, None, r'planted_speed .*has other bytes than its compiled file', 'a byte of the linked program changed'),
    (None, None, None, r'move_normal .*link at .* leads to', 'a call in the linked program that leads elsewhere'),
    (None, None, None, r"section DSOUND is not in the file as it was made", "a byte of Microsoft's part changed in the file"),
    (None, None, None, r"the call at 0x[0-9a-f]+ in Microsoft's part leads to 0x[0-9a-f]+ and not to main", "Microsoft's call of main led elsewhere")]
CHANGED = 5                        # of these functions: move_normal, GameFilterNoiseDraw, PlayerAnotherGetUI, seq_draw_title_handling, and PlayerAnotherWorldNormalObj, into which the compiler puts move_normal
REFUSED = [('    planted_count++;\n    planted_missing(3);', r'NOT MADE: names that are used and that nothing defines:\n   planted_missing, used in src/sh4/game/player/planted_file\.c', 'a function that nothing defines'),
           ('    return atan2(1.0, 2.0) > strtod("1", 0);', r'NOT MADE: names .*\n(.*\n)?   strtod, used in', 'a function of the C library that the original does not have'),
           ('    planted_count = ;', r'NOT MADE: the compiler refused 1 files:\n   .*planted_file\.c.*error', 'a file with a mistake in it')]
def test():
    T = R / 'work/xbox/planted-free'; shutil.rmtree(T, ignore_errors=True); shutil.copytree(R / 'xbox', T); import io, contextlib; bad = 0
    def put(f, a, b):
        t = (T / f).read_text(encoding='latin1') if (T / f).exists() else ''
        if a and a not in t: stop(f'--test: {f} has no longer the text {a!r}; correct PLANTED')
        (T / f).write_text(t.replace(a, b, 1) if a else t + b, encoding='latin1')
    for f, a, b, words, what in PLANTED:
        if f and b is not None: put(f, a, b)
    f = 'src/sh4/game/player/player_another_ui.c'; put(f, '13.0f', '19.53125f'); put('src/sh4/sys/apps/sf_obj.c', '', '\nstatic int aa_planted;\nint planted_aa(void) { return aa_planted++; }\n'); put('src/sh4/game/gamemain/save_data.c', '', '\nstatic int planted_c;\nint planted_cc(void) { return planted_c++; }\n')
    put('src/pc/movie.cpp', '', '\nstruct Planted { int n; Planted(); };\nPlanted::Planted() { n = 5; }\nPlanted planted_object;\n')
    def run(*a, spoil=None):
        log = io.StringIO()
        with contextlib.redirect_stdout(log):
            try: code = main(['--tree', 'work/xbox/planted-free', *a], spoil)
            except Stop as x: code = 2; print('NOT MADE:', x)
        return code, log.getvalue()
    def clean(): shutil.rmtree(T); shutil.rmtree(OUT / 'free-planted-free-link', ignore_errors=True); [q.unlink() for q in OUT.glob('free-planted-free.*')]; shutil.rmtree(R / 'build/xbox/free-planted-free', ignore_errors=True)
    def verdict(ok, what): nonlocal bad; bad |= not ok; print(('reported: ' if ok else 'NOT REPORTED: ') + what, flush=True)
    code, log = run(spoil=spoil_link)
    if code == 2: clean(); print(log + 'NOTHING WAS CHECKED: the first run made no program, as the lines above say'); return 2
    t = (OUT / 'free-planted-free.txt').read_text(); bad |= code != 1
    for f, a, b, words, what in PLANTED:
        if what: verdict(re.search(words, t, re.M) is not None, what)
    n = re.search(r'FUNCTIONS CHANGED: (\d+)', t); ok = n is not None and int(n[1]) == CHANGED; bad |= not ok; print(('' if ok else 'NOT RIGHT: ') + f'{n and n[1]} functions reported as changed; {CHANGED} were')
    keep = (T / NEWFILE).read_text()
    for line, words, what in REFUSED:
        (T / NEWFILE).write_text(keep + '#include <math.h>\n#include <stdlib.h>\nint planted_missing(int a);\nint planted_last(void)\n{\n' + line + '\n}\n'); code, log = run(); verdict(code == 2 and re.search(words, log) is not None and not (OUT / 'free-planted-free.xbe').exists(), what + ': no program was made')
    if bad: (OUT / 'free-test.txt').write_text(t)
    clean(); print('every one was reported' if not bad else 'NOT ALL WAS REPORTED: work/xbox/link/free-test.txt is the report of the first run'); return int(bad)
def spoil_link(L, S, b):
    """faults in what the linker and the writer made: a byte of planted_speed is another one and a call in move_normal goes 16 bytes further, in the linked program as it is looked at; a byte of
    Microsoft's part and its call of main, in the finished file"""
    d = bytearray(L.b); off = lambda a: next(ro + a - va for nm, va, vs, ro, rs in L.sec if va <= a < va + rs); d[off(L.pub['_planted_speed'])] ^= 1
    (rel, num), at = next((k, a) for k, a in L.at.items() if k[0] == WALK and any(plain(y.name) == 'move_normal' for y in L.objs[WALK].syms_in(k[1]))); x = L.objs[rel].sections[num - 1]; o = off(at + next(o for o, k, t in x.relocs if t == REL32))
    struct.pack_into('<i', d, o, u(d, 'i', o)[0] + 16); L.b = bytes(d); L.place(); b = bytearray(b)
    for i, q in enumerate(S):
        at = u(b, 'I', u(b, 'I', 0x120)[0] - 0x10000 + 0x38 * i + 12)[0]
        if q['name'] == 'DSOUND': b[at + 99] ^= 1
        call = next(a for a, k, n in L.G.rows['call'] if n == '_main')
        if q['va'] <= call < q['va'] + q['size']: b[at + call - q['va']] ^= 0x40
    return bytes(b)

if __name__ == '__main__':
    if any(a in ('-h', '--help') for a in sys.argv[1:]): print(__doc__); sys.exit(0)
    try: sys.exit(test() if sys.argv[1:] == ['--test'] else main(sys.argv[1:]))
    except Stop as x: print('NOT MADE:', x, file=sys.stderr); sys.exit(2)
    except Exception: import traceback; traceback.print_exc(); print('NOT MADE: the tool itself failed, as the lines above say', file=sys.stderr); sys.exit(2)      # not 1: that says a program was made
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
