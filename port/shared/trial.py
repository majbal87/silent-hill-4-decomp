"""Builds the changed copy of one version into a program for a Mac with Apple's chip, and runs it in one scene or in all of them. build.py of pc-on-mac and of xbox-on-mac call main()."""
import re, sys, argparse, pathlib, shutil, subprocess, collections, concurrent.futures as cf
HERE = pathlib.Path(__file__).resolve().parent; R = HERE.parents[1]; FRAMES = 1500
FLAGS = ['-target', 'arm64-apple-macos13', '-fms-extensions', '-fshort-wchar', '-O1', '-g', '-ffp-contract=off', '-fno-strict-aliasing', '-fwrapv', '-fcommon', '-Wno-everything']

def build(trial, out, left_out, own, flags, jobs):
    """trial: the folder of the trial; left_out: files of the game that are not compiled; own: the trial's own files -> the program"""
    T = out / 'tree'; F = sorted(str(f.relative_to(T)) for f in (T / 'src').rglob('*') if f.suffix in ('.c', '.cpp')); gone = [f for f in left_out if f not in F]
    if gone: sys.exit(f'STOPPED: the source has changed: {", ".join(gone)} is not there any more. Correct LEFT_OUT in port/{trial.name}/build.py')
    F = [f for f in F if f not in left_out]; own = [str(HERE / 'start.c'), str(HERE / 'system.c'), *(str(trial / f) for f in own)]; shutil.rmtree(out / 'obj', ignore_errors=True); (out / 'obj').mkdir()
    every = [*FLAGS, '-isystem', str(trial / 'include'), '-isystem', str(HERE / 'include'), '-include', str(HERE / 'port64.h'), '-Iinclude', f'-I{HERE}', *flags]
    def one(f):
        o = out / 'obj' / (f.replace(str(R / 'port') + '/', 'port/').replace('/', '__') + '.o')
        p = subprocess.run(['clang', *every, '-std=' + ('gnu++17' if f.endswith('.cpp') else 'gnu89'), '-c', '-o', str(o), f], cwd=T, capture_output=True, text=True, errors='replace'); return f, str(o), p.returncode, p.stderr
    with cf.ThreadPoolExecutor(jobs) as x: D = list(x.map(one, F + own))
    bad = [(f, e) for f, o, c, e in D if c]; n = sum(f in F for f, e in bad)
    print(f'{len(F) - n} of {len(F)} files of the game compiled' + (f'; {len(left_out)} are left out (build.py says which)' if left_out else ''), flush=True)
    if bad: sys.exit('\n'.join(f'FAILED: {f}\n{e[:1200]}' for f, e in bad[:8]))
    program = out / f'sh4-{trial.name}'; p = subprocess.run(['clang++', '-target', 'arm64-apple-macos13', '-o', str(program), *(o for f, o, c, e in D)], capture_output=True, text=True, errors='replace')
    if p.returncode: sys.exit('FAILED: the link\n' + p.stderr[:6000])
    print(f'BUILT: {program.relative_to(R)}', flush=True); return program

def scenes(tree):
    """[(stage, scene, 1 if it is from a list for the second half of the game)], from the lists in scene_obj_data*.c and the table in game_objset.c that says which list belongs to which stage.
    A stage whose two lists are one is run in the first half only"""
    D = tree / 'src/sh4/game/objs'; lists = {}; out = []
    for f in sorted(D.glob('scene_obj_data*.c')):
        for part in re.split(r'^LIST(?:_FIRST)?\(', f.read_text(encoding='latin-1'), flags=re.M)[1:]:
            m = re.match(r'(\w+), *(\d+)\)', part); lists[m[1]] = [int(m[2]), *map(int, re.findall(r'^SCENE\((\d+)\)', part, re.M))]
    first, second = (re.findall(r'\w+', re.search(name + r'\[GAME_STAGE_MAX\] = \{(.*?)\}', (D / 'game_objset.c').read_text(encoding='latin-1'), re.S)[1]) for name in ('obj_datas', 'obj_datas_l'))
    for stage in range(1, 12):          # 0 and 12 are no places of the game
        for half, L in enumerate((first, second)):
            if half == 0 or second[stage] != first[stage]: out += [(stage, n, half) for n in lists[L[stage]] if n]
    return out

def run(program, folder, out, everything, jobs):
    """-> True if every start ran all of its frames"""
    S = scenes(out / 'tree') if everything else [(2, 3, 0)]
    def one(s):
        try: p = subprocess.run([str(program), folder, str(FRAMES), *map(str, s)], capture_output=True, text=True, errors='replace', timeout=300); return s, p.returncode, p.stdout + p.stderr
        except subprocess.TimeoutExpired: return s, None, 'STOPPED: it did not come to its end in five minutes'
    with cf.ThreadPoolExecutor(jobs) as x: D = list(x.map(one, S))
    if not everything: print(D[0][2]); return D[0][1] == 0
    (out / 'scenes.txt').write_text('\n'.join(f'== stage {a}, scene {b}, half {c + 1}: exit {code}\n{t}' for (a, b, c), code, t in D)); good = [d for d in D if d[1] == 0]
    walked = [d for d in good if len(set(re.findall(r'Henry stands at (\S+ \S+ \S+),', d[2]))) > 1]
    print(f'{len(D)} starts in single scenes: {len(good)} ran {FRAMES} frames, {len(D) - len(good)} stopped. Henry changed his place in {len(walked)}. What each said: {(out / "scenes.txt").relative_to(R)}'); why = collections.defaultdict(list)
    for s, code, t in D:
        if code != 0: m = re.search(r'STOPPED.*', t); why[re.sub(r'in frame \d+: signal \d+ at address \w+, ', '', m[0]) if m else f'exit {code}'].append(s)
    for w, L in sorted(why.items(), key=lambda k: -len(k[1])): print(f'  {len(L)}: {w}; stage, scene, second half: {L}')
    return len(good) == len(D)

def main(doc, trial, tree, make, left_out, own, flags=()):
    p = argparse.ArgumentParser(description=doc, formatter_class=argparse.RawDescriptionHelpFormatter); p.add_argument('--run', metavar='FOLDER'); p.add_argument('--all', action='store_true'); p.add_argument('--jobs', type=int, default=4)
    a = p.parse_args(); out = R / 'work/port' / trial.name
    if a.jobs < 1: p.error('--jobs: one at least')
    if a.all and not a.run: p.error('--all needs --run "<the game\'s folder>"')
    if sys.platform != 'darwin' or subprocess.run(['uname', '-m'], capture_output=True, text=True).stdout.strip() != 'arm64': sys.exit('This trial is for a Mac with Apple\'s chip: it leans on where such a program lies in memory (port/shared/port64.h)')
    if not shutil.which('clang'): sys.exit('MISSING: clang. xcode-select --install brings it')
    if a.run and not (pathlib.Path(a.run).expanduser() / 'data').is_dir(): sys.exit(f'There is no folder data in {a.run}: this must be the game\'s folder')
    make(tree, out / 'tree').report(); program = build(trial, out, left_out, own, list(flags), a.jobs)
    if a.run and not run(program, str(pathlib.Path(a.run).expanduser().resolve()), out, a.all, a.jobs): sys.exit(1)
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
