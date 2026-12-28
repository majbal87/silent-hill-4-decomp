"""Makes two Xbox programs that begin a new game somewhere else: starts/<name>.c says where, with what in Henry's hands, and which events are over.
  build/play/original-<name>   the owner's program with that start
  build/play/ours-<name>       the same with that start in the program that own.py made of our source (work/xbox/link/own.xbe: make it first, see docs/xbox/first-run.md)
How: a copy of xbox/ gets the text of starts/<name>.c as the body of GameSpecialModeItemInit (game_misc.c), the last function that GameInit calls for a
new game; tools/xbox/link/own.py puts it into both programs. BITS(1.5) in a start becomes the number's 32 bits as a whole number: own.py cannot give a
function a new float, for that needs a place among the program's numbers.
Usage, in the project's folder: python3 -I tools/xbox/play/pairs/start.py <name> ...      without a name: which there are"""
import sys, os, re, shutil, struct, subprocess, pathlib
H = pathlib.Path(__file__).resolve().parent; R = H.parents[3]; names = sys.argv[1:]
if not names or names[0].startswith('-'): sys.exit(__doc__ + '\nThere are: ' + ' '.join(sorted(p.stem for p in (H / 'starts').glob('*.c'))))
FN = 'void GameSpecialModeItemInit(void)'; bad = 0
for n in names:
    body = re.sub(r'BITS\(([-\d.]+)\)', lambda m: '0x%08x' % struct.unpack('<I', struct.pack('<f', float(m[1])))[0], (H / f'starts/{n}.c').read_text())
    copy = R / f'work/xbox/start-{n}'; shutil.rmtree(copy, ignore_errors=True); shutil.copytree(R / 'xbox', copy)
    f = copy / 'src/sh4/game/gamemain/game_misc.c'; s = f.read_text(); i = s.index(FN); j = s.index('\n}\n', i) + 3
    s = s[:i] + FN + '\n{\n' + body + '\n}\n' + s[j:]
    f.write_text(s.replace('#include "gamemain.h"\n', '#include "gamemain.h"\n#include "player.h"\n#include "event_flag.h"\n#include "game_room.h"\n#include "eileen.h"\n', 1))
    for who, base in (('original', R / 'original/xbox-us/default.xbe'), ('ours', R / 'work/xbox/link/own.xbe')):
        d = R / f'build/play/{who}-{n}'
        if not d.exists():
            d.parent.mkdir(parents=True, exist_ok=True)
            subprocess.run(['cp', '-Rc', str((R / 'original/xbox-us').resolve()), str(d)], check=True); subprocess.run(['chmod', '-R', 'u+w', str(d)], check=True)
        p = subprocess.run([sys.executable, '-I', 'tools/xbox/link/own.py', str(f), '-b', str(base), '-o', str(d / 'default.xbe')], cwd=R, env={**os.environ, 'SH4_XBOX_TREE': f'work/xbox/start-{n}'}, capture_output=True, text=True)
        bad |= p.returncode; print(f'{who}-{n}: own.py ended with {p.returncode}'); print(p.stdout + p.stderr)
sys.exit(bad)
