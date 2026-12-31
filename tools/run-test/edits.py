"""The changes made after Konami (docs/hand-edits.md), tried side by side: the functions that were changed by hand in the finished program, and the same functions
of tools/link/own.py's program, where the changes are C (GOG_EDITS). They must do the same.
  python3 -I tools/run-test/edits.py            -> one line for each test; exit status 0: all the same
  python3 -I tools/run-test/edits.py -v         and what each program answered
Three programs are asked: today's (work/sh4.exe), ours with GOG_EDITS, and ours without. The third is Konami's: there every test must come out
otherwise, or the test would tell nothing.
How: each program is loaded by wibo and ends at its first instruction, which only loads a small DLL of ours (edits.c). That calls the functions one by one,
with false neighbours for what is not asked: no window, no picture, no sound. The game is not started, and what a function's callers make of its answer is
not tested. Tested so: 27 of the 28 places (the last is a name in the table of imports; own.py checks it).
It needs what own.py needs (docs/libraries.md)."""
import sys, re, struct, subprocess, pathlib, shutil
HERE = pathlib.Path(__file__).resolve().parent; sys.path.insert(0, str(HERE.parent / 'link'))
import own; from own import *

FUNCTIONS = '''sceVu0InitPointers miscOptionGetPtr sfCameraInit optionNScreenSizes d3dReset screenSizeApply d3dListModes SoundPack::setVolume SoundStreams::applyVolume rand GameItemBoxNumberSum
PhenomSofaStart PhenomAddTimer PhenomUpdate mouseMovedX mouseMovedY mouseDY mouseRight mouseMoved mouseInAreaF mouseLeftPressed mouseRightPressed sfPadGet sfPadGetTrigger GamePadChk GamePadChkTrg GamePadGetRepForMenu
GamePadGetAnalogLX GamePadGetAnalogLY GamePadGetAnalogRX GamePadGetAnalogRY Camera3ldkEventIsActive pcPlayer3ldkIsFocus pcPlayer3ldkIsEvent Player3ldkGetUIWork GamePauseSet GamePauseMain GamePadForceValueUpdate
Player3ldkRecoverLife sfStepSet GameCommonMapDrawStatus GamePlay pcOptScreenIsBrightness OptBrightnessToSystem OptContrastToSystem sfSeSysCallEx OptBrightnessHandle checkSpec soundStopForDevice effectFreeTextures
cacheReleaseAll gammaSet gammaGet effectMakeTextures d3dInitStates sfShadowInit screenCreateTargets settingsReadMoviePath errorTextInit settingsReadLanguage settingsReadSafeMode settingsWriteSafeMode WinMain _splitpath'''.split()
VARIABLES = '''camera_work mode_width screen_size screen_size_wanted d3d_width d3d_height n_modes highest_rate gamew event_flag pw pw_frame p3ldk_ui_work game_flow pcFrameSkipEnable pcFrameSkip scr_info cpu_class video_memory
d3d_device safe_graphics'''.split()
CONSTANTS = {'O_pw_stat': 0x28, 'O_scr_info_sel': 0x30, 'O_camera_work_current': 0x330}          # places inside PhenomWork (game_room.h), ScrInfo (misc_opt_screen.c), camera_work (sf_camera.c)
# the first words of each line of edits.c, and the places (counted as in docs/hand-edits.md, "As C") it stands for
TESTS = [('modes:', '1 to 3', 'd3dListModes: the widest mode of a card with fourteen'), ('device reset:', '4', 'd3dReset: the order of what follows a reset'), ('effects,', '5', 'SoundPack::setVolume: 17 volumes, three outputs'),
         ('music,', '6', 'SoundStreams::applyVolume: the same'), ('check of the PC:', '7', 'checkSpec: with a CheckSpec.dll that reports a fast processor'), ('size ', '8 to 19', 'screenSizeApply: all sizes, and one too many'),
         ('start after', '20', 'WinMain: after a crash'), ('camera,', '21, 27', 'sfCameraInit with sgScreenWindowAspect: all sizes, the whole camera'), ('frames', '22', 'GamePlay: four frames in eleven stages'),
         ('default by', '23', 'OptBrightnessHandle: "Default", both ways'), ('number of sizes', '24', 'optionNScreenSizes: seven screens'), ('mouse,', '25', 'Player3ldkGetUIWork: nine movements, "reverse" off and on'), ('hauntings', '26', 'PhenomUpdate: 60,000 times')]
T = own.OUT / 'edits-test'

def cl(*a, cwd=T):
    p = subprocess.run([str(x) for x in (own.W, B.CL, '/nologo', '/c', '/W3', *a)], cwd=cwd, capture_output=True, text=True, errors='replace')
    if p.returncode: stop('the compiler refused edits.c: ' + (p.stdout + p.stderr)[-1500:])
def dll(out, obj, base, *more):
    p = subprocess.run([str(x) for x in (own.W, own.LINK, '/NOLOGO', '/DLL', '/NODEFAULTLIB', '/INCREMENTAL:NO', f'/BASE:{base:#x}', *more, '/OUT:' + out, obj)], cwd=T, capture_output=True, text=True, errors='replace')
    if p.returncode: stop(f'the linker refused {out}: ' + (p.stdout + p.stderr)[-1500:])

def ask(name, exe, where, L, iat):
    """load the program with our DLL -> its lines"""
    D = [f'#define F_{n.replace("::", "_")} {where["F", n]:#x}' for n in FUNCTIONS] + [f'#define V_{n} {where["V", n][0]:#x}\n#define Z_{n} {where["V", n][1]}' for n in VARIABLES]
    D += [f'#define {n} {v}' for n, v in CONSTANTS.items()] + [f'#define I_{n} {iat[n]:#x}' for n in ('MessageBoxA', 'LoadIconA', 'GetDesktopWindow')] + [f'#define I_first {min(iat.values()):#x}\n#define I_last {max(iat.values()):#x}']
    (T / 'P.h').write_text('\n'.join(D) + '\n'); cl('/O2', '/Ob0', '/I.', f'/I{R}/toolchain/msvc7.0/Include', '/Foedits.obj', 'edits.c'); dll('edits.dll', 'edits.obj', 0x20000000, '/ENTRY:entry', 'kernel32.lib')
    e = coff.Exe(exe); b = bytearray(exe.read_bytes()); pe = struct.unpack_from('<I', b, 60)[0]; at = coff.BASE + struct.unpack_from('<I', b, pe + 40)[0]; o = e.off(at)
    code = b'\x68' + struct.pack('<I', at + 16) + b'\xff\x15' + struct.pack('<I', iat['LoadLibraryA']) + b'\x33\xc0\xc3'          # push "edits.dll"; call [LoadLibraryA]; xor eax, eax; ret
    n, so = struct.unpack_from('<H', b, pe + 6)[0], pe + 24 + struct.unpack_from('<H', b, pe + 20)[0]
    for i in range(n): size = struct.unpack_from('<I', b, so + 40 * i + 16)[0]; struct.pack_into('<I', b, so + 40 * i + 16, size + -size % 0x200)          # Windows loads whole blocks of 512 bytes; today's program has code behind the size its header names (docs/hand-edits.md)
    b[o:o + 26] = code.ljust(16, b'\x90') + b'edits.dll\0'; (T / 'program.exe').write_bytes(b)
    p = subprocess.run([own.W, 'program.exe'], cwd=T, capture_output=True, text=True, errors='replace', timeout=600); out = p.stdout.splitlines()
    if not out or out[-1] != 'end': stop(f'{name}: the test did not come to its end. The last lines: ' + ' | '.join((p.stdout + p.stderr).splitlines()[-4:])[:800])
    return out[:-1]

def places(M, K, Rd):
    """({('F' | 'V', name): place}) in the new program, and in the game"""
    new = {}; old = {}
    for un in K.units:
        for y in un.obj.symbols:
            if not y or y.sec <= 0 or y.cls not in (2, 3): continue
            n = plain(y.name); p = un.bysec.get(y.sec)
            if p is None: continue
            if p.kind == '.text' and n in FUNCTIONS and (y.is_func() or un.lib):
                a, g = Rd.new(un, y), Rd.old(un, y)
                if a: new.setdefault(('F', n), a)
                if g: old.setdefault(('F', n), g)
            elif p.kind in ('.data', '.bss') and n in VARIABLES:
                z = next(b - a for m, a, b, y2 in variables(p) if m == y.name); a, g = Rd.new(un, y), Rd.old(un, y)
                if a: new.setdefault(('V', n), (a, z))
                if g: old.setdefault(('V', n), (g, z))
    for n, z in M.common.items():
        if plain(n) in VARIABLES: new.setdefault(('V', plain(n)), (K.cname[n][0], z)); old.setdefault(('V', plain(n)), (M.ext[n], z))
    for w, t in ((new, 'the new program'), (old, 'the game')):
        miss = [n for k, L in (('F', FUNCTIONS), ('V', VARIABLES)) for n in L if (k, n) not in w]
        if miss: stop(f'not found in {t}: {", ".join(miss)} (has it another name now? The lists stand in tools/run-test/edits.py and edits.c)')
    return new, old

def main():
    L = LB.find()
    if L is None: stop('the original libraries are needed: ' + '; '.join(LB.why()))
    shutil.rmtree(T, ignore_errors=True); T.mkdir(parents=True); shutil.copyfile(HERE / 'edits.c', T / 'edits.c'); shutil.copyfile(L['kernel32.lib'], T / 'kernel32.lib'); quiet = lambda s_: None; model.removed = lambda: {}
    (T / 'spec.c').write_text('__declspec(dllexport) void CheckCPU(int *what) { int i; for (i = 1; i < what[0] / 4; i++) what[i] = 3000; }\nint __stdcall entry(void *a, int b, void *c) { return 1; }\n')
    cl('/O2', '/Fospec.obj', 'spec.c'); dll('CheckSpec.dll', 'spec.obj', 0x21000000, '/ENTRY:entry')
    own.compile_all(R, quiet); M = Sources(L); answers = {}; iats = lambda e, a: {n: ea for d, fs in coff.imports(e, a) for n, h, ea, na in fs if n}
    for switch, name in ((True, 'ours'), (False, 'without')):
        K = own.link(M, L, own.compile_with_switch(M) if switch else {}, switch, 'edits-test', quiet); Rd = Reader(M, K); new, old = places(M, K, Rd); exe = T / (name + '.exe'); shutil.copyfile(K.D / 'out.exe', exe)
        if switch: answers['today'] = ask('today\'s program', R / 'work/sh4.exe', old, L, iats(M.exe, coff.IMPDIR))
        answers[name] = ask(name, exe, new, L, iats(K.out, coff.BASE + own.directory(K.out, 1)[0]))
    bad = 0; print('what was changed by hand, asked in today\'s program and in ours:')
    for words, no, what in TESTS:
        a, b, c = ([l for l in answers[k] if l.startswith(words)] for k in ('today', 'ours', 'without')); ok = bool(a) and a == b; tells = a != c; bad += not (ok and tells)
        print(f'  {"the same" if ok else "ANOTHER"}{"" if tells else ", BUT SO IS THE PROGRAM WITHOUT THE CHANGE"}: place {no}: {what}')
        if '-v' in sys.argv or not ok or not tells:
            for k, v in (('today', a), ('ours', b), ('without', c)): print('\n'.join(f'      {k:8} {l[:220]}' for l in v))
    shutil.rmtree(T); shutil.rmtree(coff.WORK / 'link', ignore_errors=True)
    print('all the same' if not bad else f'{bad} tests need a look'); return bad != 0

if __name__ == '__main__':
    try: sys.exit(main())
    except own.Stop as x: print('NO RESULT:', x); sys.exit(2)
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
