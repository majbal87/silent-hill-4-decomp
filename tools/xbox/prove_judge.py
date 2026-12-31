"""Do the checks check? Plants errors and looks whether the tools name each one. Every hole that was once found in the checks stands here as a planted error.
  judge    errors in a copy of the tree (work/xbox/planted, made anew each time): tools/xbox/match.py and tools/xbox/link/final.py must name each one, and nothing else; two that only
           tools/xbox/link/whole.py can see. A function that gave the program's bytes and is changed must be DIFFERENT and LOST: `a wrong instruction` and others plant that, and for every function
           that comes out DIFFERENT it is looked whether it is LOST too. No case plants a change in an open function (a line OPEN): tools/xbox/open.txt is empty
  program  another default.xbe in the place of the owner's, one byte changed: both must say so
  single   untouched files alone: match.py must end with 0; and one file with a wrong variable alone: it must say so (LOOK) and end with 1. `each` in place of `single`: every file of the tree (one with a function of tools/xbox/open.txt may fail)
  own      tools/xbox/prove_own.py: more than sixty changes in a copy, one at a time. tools/xbox/link/own.py must put in what fits, name what does not, and change nothing else in the file
  play     tools/xbox/play/cmp.py: a picture that is missing, another sound, another saved game; run.sh: wrong use must not delete what is there
  disc     tools/xbox/xdvdfs.py on a small image made here: whole, cut off at three places, with a folder that contains itself, and with a file where the folder to write to should be
Usage: python3 -I tools/xbox/prove_judge.py [judge] [program] [single | each] [own] [play] [disc] [--judge-only]      without a name: all but each, about eight minutes. --judge-only: judge without final.py
xbox/ itself is only read.
Prints one line for each error: found by which tool and in which words, or NOT FOUND. An error whose place in the source has changed since cannot be planted: that is said, and counts as a fault of this list.
Exit status: 0 every error was found and nothing else was reported. 1 not so."""
import sys, re, os, shutil, subprocess, pathlib, concurrent.futures as cf
if any(a in ('-h', '--help') for a in sys.argv[1:]): sys.exit(__doc__)
R = pathlib.Path(__file__).resolve().parent.parent.parent; bad = 0; PARTS = ('judge', 'program', 'single', 'each', 'own', 'play', 'disc'); arg = [a for a in sys.argv[1:] if a in PARTS]
if any(a not in PARTS + ('--judge-only',) for a in sys.argv[1:]): sys.exit(__doc__)
want = lambda p: p in arg or not arg and p != 'each' and ('--judge-only' not in sys.argv or p == 'judge')
OPEN = {l.split()[1] for l in (R / 'tools/xbox/open.txt').read_text().splitlines() if l.strip()}      # the functions that are known to differ; today none
def exchange(a, b): return lambda t: re.sub(r'\b(?:%s|%s)\b' % (a, b), lambda m: b if m[0] == a else a, t)
def put(a, b): return lambda t: t.replace(a, b, 1) if a in t else None
def both(*F):
    def f(t):
        for g in F: t = g(t) if t is not None else None
        return t
    return f
def behind(mark, pattern, new):      # the first place behind a mark
    def f(t):
        i = t.find(mark); m = re.compile(pattern).search(t, i) if i >= 0 else None; return t[:m.start()] + new + t[m.end():] if m else None
    return f
def last_two(a, b):                  # exchanges two names at their last place only (in a table)
    def f(t):
        i, j = t.rfind(a), t.rfind(b)
        if i < 0 or j < 0: return None
        i, j, x, y = (i, j, a, b) if i < j else (j, i, b, a); return t[:i] + y + t[i + len(x):j] + x + t[j + len(y):]
    return f
def plant(C, what, f, how):          # -> True if the file of the copy C has the error now
    global bad
    p = C / f
    if how == 'delete': p.unlink(); return True
    t = p.read_text(errors='surrogateescape'); n = how(t)
    if n is None or n == t: print(f'NOT PLANTED {what} in {f}: the source has changed, this list must follow'); bad += 1; return False
    p.write_text(n, errors='surrogateescape'); return True
def copy(name):
    C = R / 'work/xbox' / name
    if C.exists(): shutil.rmtree(C)
    C.mkdir(parents=True); [shutil.copytree(R / 'xbox' / d, C / d) for d in ('src', 'include')]; return C
def run(tool, *a, **env): return subprocess.run([sys.executable, '-I', str(R / tool), *a], cwd=R, env={**os.environ, **env}, capture_output=True, text=True, errors='replace')
def say(ok, what, text): global bad; bad += not ok; print(('found      ' if ok else 'NOT FOUND  ') + f'{what}: {text}', flush=True)
short = lambda x, n=130: ' '.join(x.split())[:n]

LOGO = '#define IS_PLANTED(x) ((x) > 1 ? 1 : 0)\nint planted_behind_a_macro(int a) { return a * 5 + 3; }\n'
P = [      # what, [(file, how), ...] or file, how; what the judge must say, what final.py must say ('' nothing); if need be: what follows from it in other files
    ('a wrong instruction', 'src/sh4/sys/apps/sf_step.c', put('level++', 'level += 2'), r'DIFFERENT \S+ sfStepPush ', r'BUT sfStepPush '),
    ('a function that the program does not have', 'src/sh4/sys/apps/sf_step.c', put('// XBOX 0x', 'int planted_function(int a) { return a * 42 + 7; }\n\n// XBOX 0x'), r'EXTRA +planted_function ', ''),
    ('the same with a declaration at the top of the file', 'src/sh4/sys/env/raster.c', put('/* a color for pcPrimRect', 'int planted_declared(int a);\nint planted_declared(int a) { return a * 9 + 1; }\n/* a color for pcPrimRect'), r'EXTRA +planted_declared ', ''),
    ('the same behind a macro', 'src/sh4/game/misc/misc_logo.c', put('#define IS_SKIP', LOGO + '#define IS_SKIP'), r'EXTRA +planted_behind_a_macro ', ''),
    ('the same, static, so that the compiler drops it', 'src/sh4/game/misc/misc_logo.c', put('#define IS_SKIP', 'static int planted_static(int a) { return a * 7 + 2; }\n#define IS_SKIP'), r'EXTRA +planted_static ', ''),
    ('an inline function of a header that nothing uses', 'include/sh4.h', put('static __inline float floatExp', 'static __inline int planted_inline(int a) { return a * 3; }\nstatic __inline float floatExp'), r'EXTRA +planted_inline ', ''),
    ('a function without a line that is wrong where the program calls it, with a static namesake in another file', 'src/sh4/game/event/water0/ev_water0_okimono.c',
     put('// XBOX 0x000f1bd0\nint ev_mz_ladder_exec() { return 1; }', 'int ev_mz_ladder_exec() { return 0; }'), r'HIDDEN +0x000f1bd0 ev_mz_ladder_exec ', r'BUT ev_mz_ladder_exec ', r'LOST +0x000f1bd0 ev_mz_ladder_exec'),
    ('a line above a function taken away', 'src/sh4/game/player/player.c', lambda t: re.sub(r'// XBOX 0x0012cb90[^\n]*\n', '', t), r'LOST +0x0012cb90 PlayerSetStrengthHenry', ''),
    ('a line with a wrong address', 'src/sh4/game/enemy/en_collision.c', put('// XBOX 0x0005a220', '// XBOX 0x0005a230'), r'DIFFERENT 0x0005a230 check_fix_normal ', r'BUT check_fix_normal .*not the game\'s at 0x5a230', r'EnemyClStickFloor .*check_fix_normal is at'),
    ('a call of the wrong function', 'src/sglib/renderer/SVrender/sg_svrender_vd_vu1.c', put('sgVector3Scale(v, shadow_volume', 'sgVectorScale(v, shadow_volume'), r'DIFFERENT \S+ SendMeshVU1 .*sgVectorScale', r'BUT SendMeshVU1 '),
    ('a call of a function that exists nowhere', 'src/sh4/game/misc/misc_logo.c', behind('case DRAW_STEP_NEXT:   ', r'sfStepUp\(\)', 'sfStepUpwards()'), r'NAMES +sfStepUpwards is defined nowhere', r'BUT misc_Logo\w+ .*sfStepUpwards'),
    ('a declaration with other types', 'src/sh4/sys/env/raster.c', lambda t: t + '\nextern double PlayerSetStrengthHenry(int a, int b);\n', r'NAMES +PlayerSetStrengthHenry is declared with different types', ''),
    ('two calls of Microsoft\'s library exchanged', 'include/xbox_dsound.h', lambda t: t.replace('return IDirectSound_SetDopplerFactor(', 'return @(').replace('return IDirectSound_SetRolloffFactor(', 'return IDirectSound_SetDopplerFactor(').replace('return @(', 'return IDirectSound_SetRolloffFactor('),
     r'NAMES +IDirectSound_SetDopplerFactor is called at 0x1b3963, but tools/xbox/libnames.txt', r'BUT SoundEngine::\w+ .*IDirectSound_SetDopplerFactor', r'(NAMES +|calls |LOOK +)IDirectSound_Set(RolloffFactor|DopplerFactor)'),
    ('a wrong number', 'src/sh4/game/enemy/hyena/en_hyena.c', behind('// XBOX 0x00093760', r'\b110\.0f', '220.0f'), r'DIFFERENT \S+ EnemyHyenaControlWalkAttack ', r'BUT EnemyHyenaControlWalkAttack ', r'BUT _real in '),      # the program has that number at one place, and our link now at two
    ('two tables of messages exchanged', 'src/sh4/game/event/spiral0/ev_spiral0_etc.c', exchange('MsgSpiral0_st07_OpenKey', 'MsgSpiral0_st07_SealDoor'), r'DATA +\S+ MsgSpiral0_st07_OpenKey ', r'BUT .*msg_ev_spiral0\.c'),
    ('a table renamed and one of its values changed', 'src/sh4/game/event/event_eicheck.c', lambda t: t.replace('eitalk_check_sb', 'eitalk_check_planted').replace('EVENT_SB20_DEMO_OVER', '319', 1) if 'EVENT_SB20_DEMO_OVER' in t else None, r'DATA +\? +eitalk_check_planted ', r'BUT .*event_eicheck\.c', r'LOST .* eitalk_check_sb_'),
    ('a value of a block that only the list places', 'src/pc/kt_clamp.c', behind('unknown', r'\bunknown\s*=\s*1\b', 'unknown = 2'), r'DATA +\S+ unknown in ', r'BUT .*kt_clamp\.c'),
    ('a variable that has lost its value', 'src/sh4/game/gamemain/game_building.c', put('static float len = METER(20.0f);', 'static float len;'), r'DATA .*len\S* in \S+game_building\.c: has a value in the game', r'BUT .*game_building\.c: it has no value here'),
    ('a variable with too little room', 'src/sh4/game/misc/misc_itembox.c', put('pos_tbl[9]', 'pos_tbl[7]'), r'DATA .*misc_itembox\.c do not lie', r'BUT .*misc_itembox\.c'),
    ('the same at the end of its block, where nothing moves', 'src/sglib/renderer/TErender/model3_cluster.c', put('cluster_node_buffer[4096]', 'cluster_node_buffer[16]'), r'DATA .*model3_cluster\.c: 256 bytes', r'BUT cluster_node_buffer .*filled by nothing'),
    ('the same, by less than the next block\'s alignment', 'src/sh4/game/gamemain/game_3ldk_lost.c', put('unused_fd5c80[2056]', 'unused_fd5c80[2052]'), r'DATA .*game_3ldk_lost\.c: 2052 bytes', r'BUT .*game_3ldk_lost\.c: 2052 bytes'),
    ('the same with a variable of its own', [('src/pc/place_mark_lost.c', put('pc_scratchpad2[0x4000]', 'pc_scratchpad2[0x100]')), ('include/ps2_sys.h', put('pc_scratchpad2[0x4000]', 'pc_scratchpad2[0x100]'))], None, r'DATA .*pc_scratchpad2 .*256 bytes', r'BUT pc_scratchpad2 .*filled by nothing'),
    ('a new variable that nothing uses yet', 'src/sh4/game/gamemain/game_pause.c', lambda t: t + '\nint planted_variable = 0;\n', r'DATA .*game_pause\.c: \d+ bytes', r'BUT .*game_pe?\w+\.c.*(overlaps|bytes)'),
    ('a file of variables taken away', 'src/pc/mem_copy.c', 'delete', r'DATA .*src/pc/mem_copy\.c: .*not there', r'BUT .*src/pc/mem_copy\.c: .*the source does not'),
    ('two variables without a value exchanged', 'src/sh4/game/gamemain/access_data/scene_access_hs.c', last_two('hs05', 'hs06'), r'DATA .*scene_access_hs\.c do not lie', r'BUT .*scene_access_hs\.c'),
    ('two variables with the same value exchanged', 'src/pc/screen_tex.c', lambda t: t.replace('float screen_scale_x = 1.0f;', '@').replace('float screen_scale_y = 1.0f;', 'float screen_scale_x = 1.0f;').replace('@', 'float screen_scale_y = 1.0f;'), r'DATA .*the variables with values in \S+screen_tex\.c do not lie', r'BUT .*screen_tex\.c: the names in it do not agree'),
    ('the first letters of a picture', 'src/pc/disc_error.c', put("disc_error_bmp_0[0x80b8] = { 'B', 'M' }", "disc_error_bmp_0[0x80b8] = { 'X', 'Y' }"), r'DATA .*disc_error_bmp_0 .*2 bytes differ', r'BUT .*disc_error\.c: its bytes are not'),
    ('a declaration of a name that another file keeps to itself', 'src/sh4/game/gamemain/game_hospital.c', lambda t: t + '\nextern float light_hold;\n', r'NAMES +light_hold is declared .*nothing defines or uses it', ''),
    ('a function whose call the compiler drops', 'src/sh4/game/misc/misc_logo.c', both(put('#define IS_SKIP', 'static int planted_quiet(int a) { return a * 6 + 4; }\n#define IS_SKIP'), behind('case DRAW_STEP_NEXT:   ', r'(?=\n)', ' planted_quiet(3);')), r'EXTRA +planted_quiet .*the compiler drops it', ''),
    ('an empty line under an // XBOX line', 'src/sh4/sys/geometry/sf_shadow.c', lambda t: re.sub(r'(// XBOX 0x0015b780[^\n]*\n)', r'\1\n', t), r'PLACE +0x0015b780 ', ''),
]
def turned(first, second):           # exchanges two functions that follow each other, each from its // XBOX line to the next one
    def f(t):
        L = [m.start() for m in re.finditer(r'(?m)^// XBOX 0x', t)] + [len(t)]; i = next((k for k in range(len(L) - 1) if first in t[L[k]:L[k] + 20]), None)
        return None if i is None or i + 2 >= len(L) or second not in t[L[i + 1]:L[i + 1] + 20] else t[:L[i]] + t[L[i + 1]:L[i + 2]] + t[L[i]:L[i + 1]] + t[L[i + 2]:]
    return f
WHOLE = [  # what only link/whole.py can see (the whole objects in Microsoft's linker), and what it must say
    ('two functions of a file exchanged', 'src/sh4/game/gamemain/game_item.c', turned('0x000f8280', '0x000f82a0'), r'game_item\.c: the functions come out in another order'),
    ('a call of a function that exists nowhere', None, None, r'sfStepUpwards is defined nowhere'),
]
def judge():
    global bad
    C = copy('planted'); planted = []; follows = [rf'^LOST +\S+ {re.escape(n)}\b' for n in OPEN]
    for what, f, how, j, l, *then in P:
        L = f if isinstance(f, list) else [(f, how)]
        if all([plant(C, what, f_, h_) for f_, h_ in L]): planted.append((what, [f_ for f_, _ in L], j, l)); follows.extend(then)
    [plant(C, what, f, how) for what, f, how, _ in WHOLE if f]
    env = dict(SH4_XBOX_TREE='work/xbox/planted'); J = run('tools/xbox/match.py', **env); F = None if '--judge-only' in sys.argv else run('tools/xbox/link/final.py', '-v', **env)
    FAULT = re.compile(r'^(DIFFERENT|DATA|PLACE|EXTRA|HIDDEN|NAMES|LOST|OPEN|LOOK|BUILD FAILED)'); jl = [l for l in J.stdout.split('\n') if FAULT.match(l)]; fl = [l for l in F.stdout.split('\n') if l.startswith(('  BUT ', 'BUILD FAILED'))] if F else []
    for what, fs, j, l in planted:
        a = [x for x in jl if re.search(j, x)]; b = [x for x in fl if l and re.search(l, x)]; ok = a and (b or not l or F is None)
        say(ok, f'{what} ({", ".join(fs)})', (f'match.py: {short(a[0])}' if a else 'match.py says nothing') + ('' if F is None else f' | final.py: {short(b[0])}' if b else ' | final.py says nothing' + (', and need not' if not l else '')))
    name = lambda x: x.split()[2].rstrip(':'); differ = {name(x) for x in jl if x.startswith('DIFFERENT')} - OPEN; kept = sorted(differ - {name(x) for x in jl if x.startswith('LOST')})
    say(differ and not kept, 'a function that matched and is changed', f'match.py: {len(differ)} are DIFFERENT, ' + (f'and not LOST: {", ".join(kept[:6])}' if kept else 'and each of them is LOST too'))
    if F:
        W = run('tools/xbox/link/whole.py', **env); wl = [x for x in W.stdout.split('\n') if x.startswith('WRONG')]
        for what, f, how, w in WHOLE: a = [x for x in wl if re.search(w, x)]; say(a, f'{what}{f" ({f})" if f else ""}', f'link/whole.py: {short(a[0])}' if a else 'link/whole.py says nothing')
        other = [x for x in wl if not any(re.search(w, x) for _, _, _, w in WHOLE)]; bad += len(other); [print('NOT PLANTED BY US: whole.py: ' + x[:200]) for x in other]
    p = C / 'src/sh4/sys/apps/sf_step.c'; p.write_text(p.read_text() + '\n'); W = run('tools/xbox/link/whole.py', **env); say(W.returncode == 2 and 'sf_step.c' in W.stderr, 'a file changed after final.py has built it (src/sh4/sys/apps/sf_step.c)', 'link/whole.py: ' + short(W.stderr or W.stdout[-200:])) if F else None
    files = {pathlib.Path(f).name for _, fs, _, _ in planted for f in fs} | {'game_item.c'}; mine = lambda x: any(n in x for n in files) or 'MsgSpiral0_st07' in x
    rest = [x for x in jl if not any(re.search(j, x) for _, _, j, _ in planted) and not any(f' {n} ' in x for n in OPEN) and not mine(x)] + [x for x in fl if not any(l and re.search(l, x) for _, _, _, l in planted) and not mine(x)]
    wrong = {x.split()[2] for x in jl if x.startswith('DIFFERENT')} | {'sfShadowInit', 'check_fix_normal'}; rest = [x for x in rest if not any(re.search(w, x) for w in follows) and not (x.startswith('LOST') and x.split()[2].rstrip(':') in wrong)]      # one that differs is lost, too
    for x in rest: print('NOT PLANTED BY US: ' + x[:220])
    if J.returncode != 1 or F and F.returncode != 1: print(f'WRONG      the exit status: match.py {J.returncode}, final.py {F.returncode if F else "-"}; both must be 1'); bad += 1
    bad += len(rest); print(f'judge: {len(planted)} errors planted' + (f', {len(rest)} lines that belong to none' if rest else '')); shutil.rmtree(C)

def program():
    p = R / 'work/xbox/planted.xbe'; d = bytearray((R / 'original/xbox-us/default.xbe').read_bytes()); d[0x180000] ^= 1; p.write_bytes(d)
    for tool, a in (('tools/xbox/xbe.py', ()), ('tools/xbox/match.py', ('xbox/src/sh4/sys/env/raster.c',)), ('tools/xbox/link/final.py', ()), ('tools/xbox/link/own.py', ('xbox/src/sh4/sys/env/raster.c', '-o', 'work/xbox/link/planted.xbe'))):
        r = run(tool, *a, SH4_XBOX_XBE='work/xbox/planted.xbe'); m = re.search(r'NOT THE RIGHT PROGRAM[^\n]*', r.stdout + r.stderr); say(m and r.returncode, f'a wrong default.xbe, given to {tool}', short(m[0], 90) + f' (exit status {r.returncode})' if m else f'nothing is said (exit status {r.returncode})')
    p.unlink(); r = run('tools/xbox/xbe.py'); say(r.returncode == 0, 'the right one', short(r.stdout.split('\n')[0].split(': ', 1)[1] if r.stdout else r.stderr))

def single(files):
    global bad
    C = copy('planted-one'); f = 'src/sglib/renderer/TErender/sg_terender_light.c'
    if plant(C, 'a wrong variable', f, put('sg_vector_unit_y', 'sg_vector_unit_z')): r = run('tools/xbox/match.py', f'work/xbox/planted-one/{f}', SH4_XBOX_TREE='work/xbox/planted-one'); m = re.search(r'^LOOK +sg_vector_unit_z .*', r.stdout, re.M); say(m and r.returncode == 1, f'a wrong variable, its file alone ({f})', short(m[0]) if m else f'match.py says nothing (exit status {r.returncode})')
    shutil.rmtree(C)
    with cf.ThreadPoolExecutor(3) as ex: L = list(ex.map(lambda f: run('tools/xbox/match.py', str(f.relative_to(R))), files))
    fail = [(f, r) for f, r in zip(files, L) if r.returncode]; no = [f for f, r in fail if not any(re.search(rf'^DIFFERENT \S+ {re.escape(n)} ', r.stdout, re.M) for n in OPEN)]
    say(not no, f'{len(files)} untouched files, each alone', f'{len(files) - len(fail)} end with 0; ' + (f'{len(no)} fail though nothing is wrong: {", ".join(f.name for f in no[:6])}' if no else f'{len(fail)} with 1, those of the open functions' if fail else 'none fails'))

def own():
    global bad
    r = subprocess.run([sys.executable, '-I', str(R / 'tools/xbox/prove_own.py')], cwd=R); bad += r.returncode != 0      # prints a line for each change, as the other parts do

def play():
    import struct, zlib
    W = R / 'work/xbox/planted-play'; shutil.rmtree(W, ignore_errors=True); src = (R / 'tools/xbox/play/sheet.py').read_text().split('out,cols,step=')[0]; G = {}; exec(src, G)
    def make(n, sound=0, save=b'saved', pictures=3, point=0):
        (W / n).mkdir(parents=True); (W / f'{n}-hdd/U').mkdir(parents=True); (W / f'{n}-hdd/U/save.bin').write_bytes(save); d = struct.pack('<8h', 1, 2, 3, 4, 5, 6, 7, 8 + sound)
        (W / f'{n}.wav').write_bytes(b'RIFF\0\0\0\0WAVEfmt ' + struct.pack('<IHHIIHH', 16, 1, 2, 48000, 192000, 4, 16) + b'data' + struct.pack('<I', len(d)) + d)
        for i in range(pictures): G['wr'](W / n / f'guest_{i}.png', 4, 4, bytes(47) + bytes([point if i == 1 else 0]))
    make('a'); make('same'); make('missing', pictures=2); make('sound', sound=1); make('save', save=b'sAved'); make('point', point=9)
    for n, k in (('a', 0), ('same', 77)): (W / f'{n}-hdd/Partition5.fatx').write_bytes(b'FATX' + struct.pack('<I', k) + bytes(504))      # the number of a new disk: no difference
    for n in ('missing', 'sound', 'save', 'point'): shutil.copyfile(W / 'a-hdd/Partition5.fatx', W / f'{n}-hdd/Partition5.fatx')
    for n, what, w in (('same', 'two runs that are the same', 'THE SAME in everything'), ('missing', 'a picture that is missing', 'guest_2.png MISSING'), ('sound', 'another sound', '1 differ'), ('save', 'another saved game', 'save.bin: 1 of 5 bytes differ'), ('point', 'a picture with one other point', '1 of 16 points differ')):
        for x, y in ((W / 'a', W / n), (W / n, W / 'a')): r = run('tools/xbox/play/cmp.py', str(x), str(y)); ok = w in r.stdout and r.returncode == (n != 'same'); say(ok, f'cmp.py, {what}', short(next((l for l in r.stdout.split('\n') if w in l), 'not named: ' + r.stdout + r.stderr))) if not ok or y.name == n else None
    shutil.rmtree(W); old = R / 'build/play/planted-old'; old.mkdir(parents=True, exist_ok=True); (old / 'guest_1.png').write_bytes(b'mine')
    for what, a in (('no argument', ()), ('an empty name', ('', 'original/xbox-us', '5')), ('a name with a slash', ('../play', 'original/xbox-us', '5')), ('a name with a space', ('my planted-old', 'original/xbox-us', '5')), ('two points for a name', ('..', 'original/xbox-us', '5')),
                    ('no folder with a program', ('planted-old', 'work/nowhere', '5'))):
        for sh in ('zsh', 'bash'): r = subprocess.run([sh, 'tools/xbox/play/run.sh', *a], cwd=R, capture_output=True, text=True); ok = r.returncode == 2 and (old / 'guest_1.png').exists(); say(ok, f'run.sh, {what}', short(r.stderr) or 'nothing is said') if not ok or sh == 'zsh' else None
    shutil.rmtree(old)

def disc():
    import struct
    W = R / 'work/xbox/planted-disc'; shutil.rmtree(W, ignore_errors=True); W.mkdir(parents=True); d = bytearray(2048 * 44); node = lambda right, sec, n, attr, name: struct.pack('<HHIIBB', 0, right, sec, n, attr, len(name)) + name
    def table(at, *L):                # a folder's list: each file to the right of the one before
        b = b''
        for i, x in enumerate(L): m = node(0, *x); m += bytes(-len(m) % 4); b += (struct.pack('<HH', 0, (len(b) + len(m)) // 4 if i + 1 < len(L) else 0) + m[4:])
        d[at * 2048:at * 2048 + 2048] = b + b'\xff' * (2048 - len(b))
    d[0x10000:0x1001c] = b'MICROSOFT*XBOX*MEDIA' + struct.pack('<II', 33, 2048); table(33, (41, 5000, 0, b'default.xbe'), (37, 2048, 0x10, b'data')); table(37, (34, 3000, 0, b'a.bin')); d[34 * 2048:34 * 2048 + 3000] = b'x' * 3000; d[41 * 2048:41 * 2048 + 5000] = b'y' * 5000
    for what, n, words, there in (('whole', len(d), 'extracted 3', {'default.xbe', 'a.bin'}), ('cut inside its last file', 41 * 2048 + 1000, 'short read', {'a.bin'}), ('cut in front of that file', 41 * 2048, 'short read', {'a.bin'}), ('cut in front of a folder\'s list', 37 * 2048, 'short read', set())):
        (W / 'i.iso').write_bytes(d[:n]); out = W / str(n); r = None
        try: r = subprocess.run([sys.executable, '-I', 'tools/xbox/xdvdfs.py', 'extract', str(W / 'i.iso'), str(out)], cwd=R, capture_output=True, text=True, timeout=20)
        except subprocess.TimeoutExpired: pass
        say(r and words in r.stdout + r.stderr and r.returncode == (what != 'whole') and {p.name for p in out.rglob('*') if p.is_file()} == there, f'xdvdfs.py, an image that is {what}', short(r.stdout + r.stderr) if r else 'it does not end')
    r = run('tools/xbox/xdvdfs.py', 'extract', str(W / 'i.iso')); say(r.returncode == 2 and 'Traceback' not in r.stderr, 'xdvdfs.py without a folder to write to', f'exit status {r.returncode}')
    (W / 'i.iso').write_bytes(d); (W / 'file').write_text('x'); r = run('tools/xbox/xdvdfs.py', 'extract', str(W / 'i.iso'), str(W / 'file')); say(r.returncode == 2 and 'is no folder' in r.stderr, 'xdvdfs.py, a file in the place of the folder to write to', short(r.stderr))
    table(37, (37, 2048, 0x10, b'again')); (W / 'i.iso').write_bytes(d); r = run('tools/xbox/xdvdfs.py', 'list', str(W / 'i.iso')); say(r.returncode == 2 and 'contains itself' in r.stderr, 'xdvdfs.py, a folder that contains itself', short(r.stderr)); shutil.rmtree(W)

if want('judge'): judge()
if want('program'): program()
if 'each' in arg: single(sorted([*(R / 'xbox/src').rglob('*.c'), *(R / 'xbox/src').rglob('*.cpp')]))
elif want('single'): single([R / 'xbox/src/sh4' / f for f in ('sys/env/raster.c', 'game/enemy/hyena/en_hyena.c', 'game/misc/misc_option.c')])
if want('own'): own()
if want('play'): play()
if want('disc'): disc()
print('all found' if not bad else f'{bad} FAULTS'); sys.exit(bool(bad))
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
