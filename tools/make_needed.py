"""Brings the second repository up to date after a change in libs/, the library source: copies libs/ there and writes its lists anew. (tools/needed.txt says what the second repository is; fetch.py reads the lists.)
  python3 -I tools/make_needed.py <folder of a clone of the second repository>
In the clone it writes
  libs/                  as it is here. If libs/ is a git repository of its own, what git knows there (a new file counts once it is added); else every file in it
  files-xbox.tsv         what the Xbox version needs: the two compilers
  files-libraries.tsv    what a build with the library source needs: libs/, the three public libraries, and what files.tsv does not name of the runtime's source and the headers of Visual Studio .NET 2002
  README.md              only the numbers of files and bytes in its two rows about the library source
and here, in tools/needed.txt, the SHA-256 of these two lists. files.tsv, the list for the PC version, and the files that it names are only checked, and stay as they are.
Nothing is committed. The two repositories must go out together: until both are there, tools/setup.py --fetch refuses the list that does not fit.
If the number of files changes, README.md and START-HERE.md of this project name it too.
Exit status: 0 all is written; 1 something does not fit, and nothing was written."""
import sys, csv, io, hashlib, pathlib, re, shutil, subprocess
if len(sys.argv) != 2 or sys.argv[1][0] == '-': sys.exit(__doc__)
R = pathlib.Path(__file__).resolve().parent.parent; OUT = pathlib.Path(sys.argv[1]).expanduser().resolve(); PLACE = R / 'tools/needed.txt'
sha = lambda b: hashlib.sha256(b).hexdigest()
COLUMNS = ['path', 'bytes', 'sha256', 'owner', 'from', 'needed for', 'goes to']
TEXT = '.c', '.cpp', '.h', '.asm', '.inl', '.inc', '.tsv', '.txt', '.md', '.py'          # what libs/ consists of; the first six are source
SEVEN1 = '49eba7f9f72644f6f872a4176baeac544e8b5dfb2be1f47bb4d439b1136ffeac'          # compiler/msvc7.1.tar.gz
def stop(why): sys.exit(f'{why}. Nothing was written')
def files(d): return sorted(p for p in d.rglob('*') if p.is_file())

if not (OUT / 'files.tsv').is_file(): stop(f'{sys.argv[1]} is no clone of the second repository: it has no files.tsv')
place = PLACE.read_text(); old = (OUT / 'files.tsv').read_bytes()
if not re.search(rf'(?m)^list = {sha(old)}$', place): stop('files.tsv there is not the list that tools/needed.txt names')
rows = list(csv.DictReader(io.StringIO(old.decode()), delimiter='\t', quoting=3)); have = {r['path'].lower() for r in rows}
for r in rows:
    p = OUT / r['path']
    if not p.is_file() or sha(p.read_bytes()) != r['sha256']: stop(f'{r["path"]} is not there, or is another file than files.tsv says')
def row(path, b, *more): return [path, len(b), sha(b), *more]

seven0 = next([r[c] for c in COLUMNS] for r in rows if r['path'] == 'compiler/msvc7.0.tar.gz'); seven0[5] = 'the Xbox version: its sources read a few of the headers in it'
b = (OUT / 'compiler/msvc7.1.tar.gz').read_bytes()
if sha(b) != SEVEN1: stop('compiler/msvc7.1.tar.gz is another file than the one wanted')
X = [seven0, row('compiler/msvc7.1.tar.gz', b, 'Microsoft', 'Visual Studio .NET 2003, 7.10.3077: compiler 13.10.3077, linker 7.10.3077, headers, MFC and ATL', 'the Xbox version: it compiles and links the sources', 'toolchain/downloads/msvc7.1.tar.gz')]

if (R / 'libs/.git').exists(): ours = [R / 'libs' / n for n in subprocess.run(['git', '-C', str(R / 'libs'), 'ls-files', '-z'], capture_output=True, text=True, check=True).stdout.split('\0') if n]
else: ours = [p for p in files(R / 'libs') if not any(x[0] == '.' or x == '__pycache__' for x in p.relative_to(R).parts)]
if not ours: stop('there is no library source here: python3 -I tools/setup.py --fetch --library-source brings it')
L = []; new = {}
for f in sorted(ours):
    n = f.relative_to(R).as_posix(); q = n.split('/')
    if not f.is_file(): stop(f'git knows {n}, and it is not there')
    b = new[n] = f.read_bytes()
    if f.suffix.lower() not in TEXT or b'\0' in b: stop(f'{n} is no source, list, page or tool')
    public = {'jpeg': 'the Independent JPEG Group', 'png': 'the authors of libpng', 'zlib': 'Jean-loup Gailly and Mark Adler'}.get(q[3]) if q[2:3] == ['D3DX8'] and len(q) > 4 else None
    code = f.suffix.lower() in TEXT[:6] and q[1] != 'tools'
    owner, came = (f'{public}, and Microsoft for its changes', 'the public library, brought by this project to what the program has') if public else ('Microsoft, as far as it follows its code', 'written back as source by this project; the file\'s first lines say more') if code else ('this project', 'this project')
    L.append(row(n, b, owner, came, 'the build with the library source', n))
for d, maker in (('jpeg-6a', 'the Independent JPEG Group'), ('libpng-1.0.5', 'the authors of libpng'), ('zlib-1.1.4', 'Jean-loup Gailly and Mark Adler')):
    for f in files(OUT / 'public-libraries' / d):
        n = f.relative_to(OUT / 'public-libraries').as_posix(); L.append(row('public-libraries/' + n, f.read_bytes(), maker, d + ', the public library as its makers gave it out', 'libs/tools/judge.py compares names with it; it is not compiled', 'toolchain/reference/open-libs/' + n))
for d, what in (('crt/src', 'the build with the library source, PC version: source of the C runtime, compiled from here'), ('include', 'the build with the library source, PC version: headers'), ('PlatformSDK/Include', 'the build with the library source, PC version: headers of Windows')):
    for f in files(OUT / 'visual-studio-net-2002/Vc7' / d):
        n = f.relative_to(OUT).as_posix()
        if n.lower() not in have: L.append(row(n, f.read_bytes(), 'Microsoft', 'Visual Studio .NET 2002, 7.0.9466', what, 'toolchain/downloads/msvc700/' + n.split('/', 1)[1]))

known = have | {r[0].lower() for r in X + L} | {'.gitattributes', 'readme.md', 'where-the-files-come-from.md', 'files.tsv', 'files-xbox.tsv', 'files-libraries.tsv'}
odd = [n for n in (p.relative_to(OUT).as_posix() for p in files(OUT)) if n.lower() not in known and not n.startswith(('.git/', 'libs/'))]
if odd: stop(f'files there that no list would name, {len(odd)} in all: {", ".join(odd[:3])}')
page = (OUT / 'README.md').read_text(encoding='utf-8'); own = [r for r in L if r[0].startswith('libs/')]          # the numbers of its two rows about the library source
for head, of in ((r'\| \[files-libraries\.tsv\]', L), (r'\| `libs/` \|', own)):
    page, n = re.subn(rf'(?m)^({head}.*\| )[^|]+ \| [^|]+ \|$', lambda m: f'{m[1]}{len(of):,} | {sum(r[1] for r in of):,} |', page)
    if n != 1: stop('README.md there has no row, or several, about files-libraries.tsv or libs/')

lists = {}
for which, name, Q in (('xbox', 'files-xbox.tsv', X), ('libraries', 'files-libraries.tsv', L)):
    b = lists[name] = ('\t'.join(COLUMNS) + '\n' + ''.join('\t'.join(map(str, r)) + '\n' for r in Q)).encode(); before = re.search(rf'(?m)^{which} = (.*)$', place)
    if not before: stop(f'tools/needed.txt has no line "{which} = ..."')
    place = place[:before.start(1)] + sha(b) + place[before.end(1):]
    print(f'{name}: {len(Q):,} files, {sum(int(r[1]) for r in Q):,} bytes, SHA-256 {sha(b)}' + (', as before' if before[1] == sha(b) else ''))
shutil.rmtree(OUT / 'libs', ignore_errors=True)
for n, b in new.items(): p = OUT / n; p.parent.mkdir(parents=True, exist_ok=True); p.write_bytes(b)
for n, b in lists.items(): (OUT / n).write_bytes(b)
(OUT / 'README.md').write_text(page, encoding='utf-8'); PLACE.write_text(place)
print('written: libs/, the two lists and the numbers in README.md there; the two sums in tools/needed.txt here')
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
