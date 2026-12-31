"""Makes two Xbox programs that begin a new game somewhere else: starts/<name>.c says where, with what in Henry's hands, and which events are over.
  build/play/original-<name>   the owner's program with that start
  build/play/ours-<name>       the same with that start in the program that own.py made of our source (work/xbox/link/own.xbe: make it first, see docs/xbox/first-run.md)
  build/play/free-<name>       with --free, in the place of "ours": the whole game made of our source with that start by tools/xbox/link/free.py, so that all of the game stands at other addresses
How: a copy of xbox/ gets the text of starts/<name>.c as the body of GameSpecialModeItemInit (game_misc.c), the last function that GameInit calls for a
new game; tools/xbox/link/own.py puts it into both programs. BITS(1.5) in a start becomes the number's 32 bits as a whole number: own.py cannot give a
function a new float, for that needs a place among the program's numbers.
A line `// ALSO <file> | <text> | <new text>` in a start changes another file of that copy too: in bosswin the damage of Henry's shots.
Usage, in the project's folder: python3 -I tools/xbox/play/pairs/start.py [--free] <name> ...      without a name: which there are
The name `disc` with --free: both programs without another start, build/play/original and build/play/free"""
import sys, os, re, shutil, struct, subprocess, pathlib
H = pathlib.Path(__file__).resolve().parent; R = H.parents[3]; FREE = '--free' in sys.argv; names = [n for n in sys.argv[1:] if n != '--free']
if not names or names[0].startswith('-'): sys.exit(__doc__ + '\nThere are: ' + ' '.join(sorted(p.stem for p in (H / 'starts').glob('*.c'))))
FN = 'void GameSpecialModeItemInit(void)'; bad = 0
def folder(who):                   # the disc's files, as a copy that takes no room
    d = R / 'build/play' / who
    if not d.exists():
        d.parent.mkdir(parents=True, exist_ok=True)
        subprocess.run(['cp', '-Rc', str((R / 'original/xbox-us').resolve()), str(d)], check=True); subprocess.run(['chmod', '-R', 'u+w', str(d)], check=True)
    return d
def run(who, tool, *a, **env):
    global bad
    p = subprocess.run([sys.executable, '-I', f'tools/xbox/link/{tool}', *a], cwd=R, env={**os.environ, **env}, capture_output=True, text=True); bad |= p.returncode; print(f'{who}: {tool} ended with {p.returncode}'); print(p.stdout + p.stderr); return p.returncode
def free(end, tree):               # the program and, beside its folder, the list of its addresses, which pair.sh needs
    who = f'free{end}'; d = folder(who); made = R / f'build/play/{who}.xbe'; (d / 'default.xbe').unlink(missing_ok=True)      # the disc's own program, or an older one, must not pass for the new one
    if run(who, 'free.py', '--tree', tree, '-o', f'build/play/{who}.xbe') < 2 and made.exists(): shutil.move(made, d / 'default.xbe')
for n in names:
    if n == 'disc' and FREE: shutil.copyfile(R / 'original/xbox-us/default.xbe', folder('original') / 'default.xbe'); free('', 'xbox'); continue
    text = (H / f'starts/{n}.c').read_text(); also = re.findall(r'^// ALSO (\S+) \| (.*?) \| (.*)\n', text, re.M); body = re.sub(r'^// ALSO .*\n', '', text, flags=re.M)
    body = re.sub(r'BITS\(([-\d.]+)\)', lambda m: '0x%08x' % struct.unpack('<I', struct.pack('<f', float(m[1])))[0], body)
    copy = R / f'work/xbox/start-{n}'; shutil.rmtree(copy, ignore_errors=True); shutil.copytree(R / 'xbox', copy)
    f = copy / 'src/sh4/game/gamemain/game_misc.c'; s = f.read_text(); i = s.index(FN); j = s.index('\n}\n', i) + 3; changed = [str(f)]
    s = s[:i] + FN + '\n{\n' + body + '\n}\n' + s[j:]
    f.write_text(s.replace('#include "gamemain.h"\n', '#include "gamemain.h"\n#include "player.h"\n#include "event_flag.h"\n#include "game_room.h"\n#include "eileen.h"\n', 1))
    for g, a, b in also:
        t = (copy / g).read_text(encoding='latin1')
        if t.count(a) != 1: sys.exit(f'starts/{n}.c: {g} does not have the text {a!r} once')
        (copy / g).write_text(t.replace(a, b), encoding='latin1'); changed.append(str(copy / g))
    for who, base in [('original', R / 'original/xbox-us/default.xbe')] + [('ours', R / 'work/xbox/link/own.xbe')] * (not FREE):
        d = folder(f'{who}-{n}'); (d / 'default.xbe').unlink(missing_ok=True)      # as in free(): if no program is made, the folder has none
        run(f'{who}-{n}', 'own.py', *changed, '-b', str(base), '-o', str(d / 'default.xbe'), SH4_XBOX_TREE=f'work/xbox/start-{n}')
    if FREE: free(f'-{n}', f'work/xbox/start-{n}')
sys.exit(bad)
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
