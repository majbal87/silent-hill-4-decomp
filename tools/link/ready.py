"""Is this file, as a whole, what the game's linker got? For work on single files or folders, in a folder of your own.
  SH4_LINK=<your name> python3 -I tools/link/ready.py src/sh4/game/room [more files or folders]
Copies the sources to work/link-<your name>, compiles what changed (the first time everything, about a minute and a half), compares the whole program
(image.py) and links every file that is ready for real (reallink.py --all). Then prints for your files: the reasons why they are not ready, and where
their pieces landed. Everything known about them stands in work/link-<your name>/report.txt: search it for the file's name."""
import sys, subprocess, os
import pathlib; sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent)); from coff import R, WORK
if len(sys.argv) < 2: sys.exit(__doc__)
if not os.environ.get('SH4_LINK'): sys.exit('set SH4_LINK to a name of your own first: SH4_LINK=<your name> python3 -I tools/link/ready.py ...')
sys.path.append(str(R / 'tools')); from setup import need; need('toolchain', 'work/sh4.exe', status=2)
want = [a.rstrip('/') for a in sys.argv[1:]]
def run(*a):
    r = subprocess.run([sys.executable, '-I', str(R / 'tools/link' / a[0]), *a[1:]], cwd=R, capture_output=True, text=True)
    if r.returncode: sys.exit(f'{a[0]} FAILED, nothing below is known:\n' + r.stderr[-1500:])
    return r
b = run('build.py'); print((b.stdout.strip().splitlines() or [b.stderr])[-1][:160])
broken = [l.split('\t')[0] for l in (WORK / 'objs.tsv').read_text().splitlines()[1:] if l.split('\t')[4] != 'ok']      # a file that does not compile is in no result below
if broken: print(f'BUILD: {len(broken)} files do not compile and are left out of everything below:', ' '.join(broken)[:400])
i = run('image.py'); whole = next((l for l in i.stdout.splitlines() if l.startswith('whole file')), None)
if not whole: sys.exit('image.py gave no result: nothing is known\n' + i.stderr[-800:])
print(whole)
r = run('reallink.py', '--all').stdout.splitlines()
bad = {l.split('not ready: ')[1].split(': ', 1)[0]: l.split('not ready: ')[1].split(': ', 1)[1] for l in r if 'not ready: ' in l}
bad.update({f: 'does not compile (tools/match.py on the file shows the error)' for f in broken})
try: linked = {l.split('\t')[0] for l in (WORK / 'real/all/files.tsv').read_text().splitlines()[1:] if l.split('\t')[1] == 'linked'}
except OSError: sys.exit('reallink.py left no list of files: nothing is known')
off = [l.strip() for l in r if 'pieces elsewhere' in l]
mine = lambda f: any(f == w or f.startswith(w + '/') for w in want)
files = [str(p.relative_to(WORK / 'frozen')) for p in sorted((WORK / 'frozen/src').rglob('*.c*')) if mine(str(p.relative_to(WORK / 'frozen')))]
total = next((l for l in r if 'every piece landed' in l), None)
if not total: sys.exit('reallink.py gave no result: nothing is known')
print(total)
for f in files:      # ready means: the real link took the file. Anything else is not ready, whether a reason was printed or not.
    if f not in bad and f not in linked: bad[f] = 'not in the link: the tools did not see this file (no object for it)'
    if f in bad: print('NOT READY', f + ':', bad[f][:220])
for l in off:
    if mine(l.split(':')[0]): print('ELSEWHERE', l[:220])
elsewhere = {l.split(':')[0] for l in off}
print(f"{sum(f not in bad and f not in elsewhere for f in files)} of {len(files)} of these files are ready; first reasons only: a file can have more (see {WORK.relative_to(R)}/report.txt)")
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
