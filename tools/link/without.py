"""What tools/link/complete.py --without does otherwise: the PC program built from sources and lists alone. No library file of Microsoft's is opened, and no member of one. Nothing to run here.
In place of the library files stand FRAMES (libs/tools/frames.py): each member as our lists have it, frames.tsv for the names, links and order, pieces.tsv for the places, and with the bytes that stand in the owner's
program. They are written as library files into the tool's folder, and the other tools read them as they would read Microsoft's: the judge compares our objects with them, that is with the program, and what no source
of ours gives is taken from them. That is a HOLE:
  1. before the link the owner's bytes are taken out of each hole again and the byte 0xE5 put in. The links stay; the linker fills them in by the names of frames.tsv
  2. right behind the link everything of ours is compared with the owner's program, and counted; the holes must be 0xE5 still, their links must be right
  3. only then are the holes filled, and nothing else. final.py compares the whole file once more
strmbase.lib is compiled from the DirectX kit's source as always (libs.py); the identifiers that go into it are of our own strmiids.lib.
Watch: which files were opened. It sees every file that the tools open, and every file that is named to the compiler, the assembler and the linker; of the headers that the compiler takes in by itself
only the folders. prove_complete.py asks the system instead: it runs the build in a sandbox in which no program can read a file .lib of toolchain/."""
import sys, os, struct, pathlib, hashlib, shutil, collections
HOLE = 0xE5
class Failed(Exception): pass

class Watch:
    """From here to its end this process notes what it opens for reading, and the commands it starts"""
    def __init__(s, root): s.root = root; s.start = os.getcwd(); s.opened = set(); s.commands = set(); sys.addaudithook(s.hook)
    def hook(s, event, a):
        if event == 'open' and isinstance(a[0], (str, bytes)) and not (a[2] or 0) & (os.O_WRONLY | os.O_RDWR): s.opened.add(os.fsdecode(a[0]))
        elif event == 'subprocess.Popen' and isinstance(a[1], (list, tuple)): s.commands.add((os.fspath(a[2]) if a[2] else s.start, tuple(os.fsdecode(x) for x in a[1])))
    def files(s, ours):                                  # (a folder is no file: Python opens folders too when it empties one)
        """-> {file of the project outside the folder `ours`: who opened it}, {the same inside it}, {folders out of which a tool may have taken more: who}"""
        L = [(q, 'the tool') for q in s.opened]; out = {}, {}; folders = {}; inside = lambda q: q.startswith(str(s.root) + '/') and not q.startswith(str(ours) + '/')
        for cwd, command in s.commands:
            tool = next((os.path.basename(x).upper() for x in command[:3] if x.upper().endswith('.EXE')), os.path.basename(command[0])); words = list(command)
            for x in command:
                if x[:1] == '@' and os.path.isfile(os.path.join(cwd, x[1:])): words += open(os.path.join(cwd, x[1:]), errors='replace').read().split('\n')          # the linker's commands stand in a file
            for x in words:
                x = x[4:].replace('\\', '/') if x.startswith('/TcZ:') else x
                if x and os.path.isfile(os.path.join(cwd, x)): L.append((os.path.join(cwd, x), tool))
                d = os.path.realpath(os.path.join(cwd, x[2:] if x[:2] == '/I' else x if tool == 'rsync' and x[:1] != '-' else '/'))          # headers, and the copy of the game's sources
                if inside(d) and os.path.isdir(d): folders.setdefault(d[len(str(s.root)) + 1:], set()).add(tool)
        for q, who in L:
            q = os.path.realpath(os.path.join(s.start, q))
            if q.startswith(str(s.root) + '/') and os.path.isfile(q): out[q.startswith(str(ours) + '/')].setdefault(q[len(str(s.root)) + 1:], set()).add(who)
        return *out, folders

GROUPS = [('the owner\'s program', r'work/sh4\.exe$'), ('the game\'s sources', r'(src|include|names)/|work/link/(frozen/(src|include|names|WHEN)|objs\.tsv)'), ('objects that the PC proof compiled from them', r'work/link/frozen/(obj|tie)/'), ('library sources and lists', r'libs/(pc|xbox)/'),
          ('the runtime\'s source in the kit', r'toolchain/.*/Vc7/crt/src/'), ('the DirectX kit\'s source and headers', r'toolchain/.*/DXSDK/(samples|include)/'), ('headers of the kits', r'toolchain/.*/[Ii]nclude/'),
          ('the compiler and the linker', r'toolchain/(wibo|msvc7\.0/Bin)/'), ('the tools', r'(tools|libs/tools)/')]

class Without:
    def __init__(s, root, work, tree, watch): s.root, s.work, s.tree, s.watch = root, work, tree, watch; s.holes = {}; s.told = ''
    # ---- in place of the library files
    def begin(s, LB, J):
        """the frames as library files, and libs.py told so -> {library file: its path}, as libs.find() gives it; strmbase.lib is still missing"""
        import frames as FR, coff, ourlibs; from judge import table
        s.LB = LB; s.theirs = {q[3]: f for f, q in LB.FILES.items()}; s.roots = s.kits()
        lack = [w for k, w in ((LB.VS, 'the runtime\'s source and the headers of Visual Studio .NET 2002 (Vc7/crt/src, Vc7/include, Vc7/PlatformSDK/Include)'), (LB.DX, 'the DirectX 8.1 kit\'s source and headers (samples/Multimedia, include)')) if k not in s.roots]
        if lack: raise Failed('not there: ' + ' and '.join(lack))
        for f in ('frames.tsv', 'pieces.tsv', 'taken.tsv', 'imports.tsv'):
            if not (s.tree / f).exists(): raise Failed(f'{f} is not in {s.tree.relative_to(s.root)}')
        F, bad = FR.read(s.tree / 'frames.tsv'); places = collections.defaultdict(dict)
        if bad: raise Failed(f'frames.tsv {bad[0]}' + f', and {len(bad) - 1} more' * (len(bad) > 1))
        for i, q in table(s.tree / 'pieces.tsv'):
            try: places[q[0], q[1]][int(q[2])] = q[3], int(q[4]), int(q[5], 16)
            except (ValueError, IndexError): raise Failed(f'pieces.tsv line {i}: must be library, member, number, group, bytes, address, own or shared, name')
        lost = [k for k in places if k not in F]
        if lost: raise Failed(f'frames.tsv has no member {lost[0][1]} of {lost[0][0]}')
        exe = coff.Exe(); D = s.folder = s.work / 'frames'; shutil.rmtree(D, ignore_errors=True); D.mkdir(parents=True); kit = {}
        try: listed = ourlibs.imports(list(table(s.tree / 'imports.tsv'))); L = {J.LIBRARIES[l]: [(f.name, FR.build(f, places.get((l, m), {}), exe)) for (k, m), f in F.items() if k == l] for l in J.LIBRARIES}
        except ourlibs.Wrong as e: raise Failed(f'imports.tsv {e}')
        except FR.Wrong as e: raise Failed(f'frames.tsv: {e}')
        for f in {*L, *listed, 'oldnames.lib'}: kit[f] = D / f; kit[f].write_bytes(ourlibs.archive(listed.get(f, []) + L.get(f, [])))
        LB.FILES = {f: (LB.VS, '', q.stat().st_size, LB.sha(q), 'our frame of it') for f, q in kit.items()}; LB.roots = lambda: s.roots; LB.member = lambda folder, name: kit.get(name)
        def nobody(*a): raise Failed('one of the tools asked for Microsoft\'s library files')
        LB.state = LB.find = LB.why = LB.unpack = nobody
        for f in LB.SAMPLES:
            kit[f + '.obj'], words = LB.build_sample(s.roots[LB.DX], s.roots[LB.VS], f)
            if kit[f + '.obj'] is None: raise Failed(words)
        return kit
    def kits(s):
        """as libs.roots(), but by the kits' sources and headers, not by the folders of their libraries"""
        D = s.LB.DOWN; out = {}
        for d in [D / 'msvc700', *sorted((D / 'msvc700').glob('*/'))] if (D / 'msvc700').is_dir() else []:
            if all((d / 'Vc7' / x).is_dir() for x in ('crt/src', 'include', 'PlatformSDK/Include')): out[s.LB.VS] = d; break
        for d in (D / 'dx81sdk/sdk/DXF/DXSDK', D / 'dx81sdk/DXF/DXSDK', D / 'dx81sdk/DXSDK', D / 'dx81sdk'):
            if (d / s.LB.BASECLASSES).is_dir() and (d / 'include').is_dir(): out[s.LB.DX] = d; break
        return out
    def strmbase(s, b):
        """b: our object with DirectShow's identifiers, or None if it does not compile (then the frame does) -> strmbase.lib, compiled"""
        import ourlibs
        f = s.work / 'libs/strmiids.lib'; f.parent.mkdir(parents=True, exist_ok=True); new = ourlibs.archive([('strmiids.obj', b[:4] + bytes(4) + b[8:])]) if b else (s.folder / 'strmiids.lib').read_bytes()          # without the time of the compilation: else it would be made anew each time
        if not f.exists() or f.read_bytes() != new: f.write_bytes(new)
        p, words = s.LB.build_strmbase(s.roots[s.LB.DX], s.roots[s.LB.VS], f)
        if p is None: raise Failed(words)
        return p
    # ---- the holes
    def empty(s, M, members, LIBRARIES):
        """before the link: the owner's bytes out of every piece that is not ours"""
        mine = {(q.name, LIBRARIES[q.library]): q for q in members}
        for un in M.units:
            q = mine.get((un.member, un.lib)) if un.lib and not un.stub else None
            if q is None or q.whose in ('ours', 'names'): continue
            b = bytearray(un.obj.b); head = 20 + struct.unpack_from('<H', b, 16)[0]
            for p in un.pieces:
                n = p.sec.num
                if n in q.ours or n not in q.at or p.data is None: continue
                raw = struct.unpack_from('<I', b, head + 40 * (n - 1) + 20)[0]; links = {i for off, _, _ in p.relocs for i in range(off, off + 4)}; s.holes[id(p)] = links
                for i in range(p.size):
                    if i not in links: b[raw + i] = HOLE
            un.obj.b = bytes(b)
    def fill(s, M, res, D):
        """right behind the link: compare, then fill the holes in the linker's file -> [what is not as it must be]"""
        import coff; exe = M.exe; out = res.out; path = D / 'out.exe'; b = bytearray(path.read_bytes()); bad = []; own = wrong = filled = pieces = linked = astray = 0; first = ''
        moved = len(res.live) != len(M.order) or any(got != p.addr for p, got in res.pieces)          # a member was left out of the link, or something stands elsewhere (final.py names it): then links lead elsewhere because of that
        for p, got in res.pieces:
            if got is None or p.data is None: continue
            want = exe.rdz(p.addr, p.size); have = out.rd(got, p.size); have += bytes(len(want) - len(have)); given = {i for off, _, _ in p.relocs if (id(p), off) in res.given for i in range(off, off + 4)}
            if id(p) not in s.holes:
                n = sum(i not in given and x != y for i, (x, y) in enumerate(zip(have, want))); own += p.size - len(given); wrong += n
                if n and not first: first = f'{p.nice()[:60]} of {p.unit.rel}'
                continue
            links = s.holes[id(p)]; pieces += 1; filled += p.size - len(links); linked += len(links); at = out.off(got)
            if any(have[i] != HOLE for i in range(p.size) if i not in links): bad.append(f'{p.nice()[:60]} of {p.unit.rel} ought to be a hole behind the link and is none')
            if any(have[i] != want[i] for i in links):
                astray += 1
                if not moved: bad.append(f'a link in the hole {p.nice()[:60]} of {p.unit.rel} leads elsewhere than in the owner\'s program: frames.tsv is wrong there')
            for i in range(p.size):
                if i not in links and at is not None and at + i < len(b): b[at + i] = want[i] if i < len(want) else 0
        path.write_bytes(b); res.out = coff.Exe(path)
        s.told = f'right behind the link, with the holes still empty: {own:,} bytes of the pieces from source compared with the owner\'s program, {wrong:,} different{f" (first in {first})" if wrong else ""}. Then {pieces} holes were filled with {filled:,} bytes of it; {linked:,} bytes more in them are links, which the linker filled in by frames.tsv' + f' ({astray} holes have links that lead elsewhere, because pieces stand elsewhere)' * bool(astray and moved)
        return bad
    # ---- what was opened
    def opened(s):
        """-> ([what to print], [what is not as it must be]), and writes complete-opened.tsv"""
        import re
        away, here, folders = s.watch.files(s.work); bad = []; groups = collections.Counter(); rows = []; tree = str(s.tree.relative_to(s.root)) + '/'; kind = lambda q: next((w for w, r in GROUPS if re.match(r, q if not q.startswith(tree) else 'libs/pc/')), 'others')
        for q, who in sorted(away.items()):
            g = kind(q); groups[g] += 1; rows.append((g, q, ', '.join(sorted(who)))); low = q.lower()
            if low.endswith(('.lib', '.exp')) or low.endswith('.obj') and g != 'objects that the PC proof compiled from them': bad.append(f'{q} was opened, which --without must not need')
        libs = sorted(str(q.relative_to(s.root)) for q in s.work.rglob('*') if q.suffix.lower() == '.lib')          # all in the tool's folder, opened or not
        for q in libs:
            f = s.root / q
            if f.exists() and hashlib.sha256(f.read_bytes()).hexdigest() in s.theirs: bad.append(f'{q} is Microsoft\'s {s.theirs[hashlib.sha256(f.read_bytes()).hexdigest()]}')
        (s.work / 'complete-opened.tsv').write_text('what it is\tfile\topened by, or named to\n' + ''.join('\t'.join(r) + '\n' for r in rows) + ''.join(f'a folder, for headers or to be copied\t{q}\t{", ".join(sorted(who))}\n' for q, who in sorted(folders.items())) + ''.join(f'written by this tool\t{q}\t{", ".join(sorted(here[q]))}\n' for q in sorted(here)))
        return [f'opened outside the tool\'s own folder: {len(rows):,} files (complete-opened.tsv). ' + ', '.join(f'{w} {groups[w]:,}' for w, _ in GROUPS if groups[w]) + (f', others {groups["others"]}: ' + ', '.join(q for g, q, _ in rows if g == 'others')[:300] if groups['others'] else '') + f'. Besides, headers out of {sum(who != {"rsync"} for who in folders.values())} folders of the project and the kits',
                f'   Microsoft\'s library files: ' + (f'{len(bad)}, see below' if bad else f'none. The {len(libs)} files .lib in the tool\'s own folder are written by it, and none has the checksum of one of Microsoft\'s {len(s.theirs)}')], bad
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
