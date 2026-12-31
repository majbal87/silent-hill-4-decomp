"""mutate_all.py [-m minutes for each] [-j at once] [-s seed] [-o folder] --all | name ...: runs tools/xbox/mutate.py unattended over every function that differs.
The list comes from a log of the judge: python3 -I tools/xbox/match.py > build/search/judge.log. --all: every one of them (hours); names: only those. Results: <folder>/<function>/best.txt and
<folder>/summary.txt (default folder build/search). Low priority; -j 4 keeps four processors busy (default 3)."""
import sys, re, os, argparse, subprocess, pathlib, time, concurrent.futures as cf
R = pathlib.Path(__file__).resolve().parent.parent.parent
def todo():
    """[(file, function, address)] of the DIFFERENT lines"""
    log = R / 'build/search/judge.log'
    if not log.exists(): sys.exit('first: python3 -I tools/xbox/match.py > build/search/judge.log')
    F = [(p.relative_to(R), p.read_text(errors='replace')) for p in (R / 'xbox/src').rglob('*') if p.suffix in ('.c', '.cpp')]; out = []
    for l in log.read_text().splitlines():
        if l.startswith('DIFFERENT'):
            a, n = l.split()[1:3]
            for p, t in F:
                if re.search(r'// XBOX ' + a + r'[^\n]*\n[^\n(]*' + re.escape(n) + r'\s*\(', t): out.append((str(p), n, a)); break
    return out
if __name__ == '__main__':
    ap = argparse.ArgumentParser(description=__doc__); ap.add_argument('names', nargs='*'); ap.add_argument('--all', action='store_true'); ap.add_argument('-m', default='5'); ap.add_argument('-j', type=int, default=3); ap.add_argument('-s', default='1'); ap.add_argument('-o', default='build/search'); A = ap.parse_args()
    if not A.names and not A.all: sys.exit(__doc__)
    L = [x for x in todo() if not A.names or x[1] in A.names]; (R / A.o).mkdir(parents=True, exist_ok=True); sm = R / A.o / 'summary.txt'; t0 = time.time()
    def one(x):
        d = f'{A.o}/{x[1].replace("::", ".")}'
        p = subprocess.run(['nice', '-n', '10', sys.executable, '-I', 'tools/xbox/mutate.py', x[0], x[1], '-m', A.m, '-s', A.s, '-o', d], cwd=R, env={**os.environ, 'SH4_JOBS': '1'}, capture_output=True, text=True)
        (R / d).mkdir(parents=True, exist_ok=True); (R / d / 'log.txt').write_text(p.stdout + p.stderr); b = R / d / 'best.txt'
        T = b.read_text().splitlines() if b.exists() and p.returncode == 0 else [x[1] + ': FAILED ' + p.stderr[-300:]]
        with open(sm, 'a') as f: f.write('\n'.join(l[:400] for l in T[:4]) + '\n\n')
        return x[1]
    with cf.ThreadPoolExecutor(A.j) as ex:
        for n in ex.map(one, L): print(f'{time.time() - t0:.0f} s: {n}', flush=True)
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
