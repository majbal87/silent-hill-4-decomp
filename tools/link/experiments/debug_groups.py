"""Linker experiment: what /DEBUG adds to the program, and in what order LINK.EXE 7.0 lays out the groups inside .rdata and .data.
Answers (each seen in the game too):
  .rdata: .idata$5 (import address table), then the plain part, starting on a line as strict as its strictest piece and beginning with
          the debug directory (28 bytes, itself on a 16-byte line), .rdata$debug (the 'RSDS' record with the .pdb's full path),
          .rdata$r, .xdata$x (merged in without being asked), .idata$2 $3 $4 $6.
  .data:  .CRT is a section of its own unless /MERGE:.CRT=.data is given (the C runtime's objects ask for it); then it stands first,
          and the plain part starts on a line as strict as its strictest piece.
  Linking again into the same .pdb raises the record's "age" by one: the game's record has age 2.
  Import tables and resources can be given as plain bytes under their real names (.idata$5 ..., .rsrc$01 and .rsrc$02): the linker then
  writes their place into the header. Under the plain name .rsrc it crashes.
/DEBUG needs one function of Windows' RPCRT4.dll that wibo lacks; a stand-in is built here from tools/link/rpcrt4.c.
Run from anywhere: python3 -I tools/link/experiments/debug_groups.py    It works in work/link/exp/run and prints the result.
One of the experiments behind the lines marked E in docs/final-link.md."""
import os, pathlib as _pl
_HERE = _pl.Path(__file__).resolve().parent; _RUN = _HERE.parent.parent.parent / 'work/link/exp/run'; _RUN.mkdir(parents=True, exist_ok=True); os.chdir(_RUN)
import sys; sys.path.append(str(_HERE.parent.parent)); from setup import need; need('toolchain')
import sys, re, struct, subprocess, pathlib
R = str(_HERE.parent.parent.parent); W = R + '/toolchain/wibo/wibo'; B = R + '/toolchain/msvc7.0/Bin'
sys.path.insert(0, R + '/tools/link')
from mkobj import *
open('rpcrt4.c', 'w').write(open(R + '/tools/link/rpcrt4.c').read().replace('GAME_ID', ', '.join(['0x11'] * 16)))
CL = next(str(p) for p in pathlib.Path(B).iterdir() if p.name.lower() == 'cl.exe')
subprocess.run([W, CL, '/nologo', '/c', '/O1', 'rpcrt4.c'], capture_output=True)
subprocess.run([W, B + '/LINK.EXE', '/NOLOGO', '/DLL', '/NOENTRY', '/NODEFAULTLIB', '/EXPORT:UuidCreate=_UuidCreate@4', '/OUT:RPCRT4.dll', 'rpcrt4.obj'], capture_output=True)
IDATA = 0xC0000040
def test(tag, what, secs, extra=(), times=1):
    write_obj('y.obj', [dict(name='.text', flags=TEXT, align=16, data=b'\xc3')] + secs, [('_y', 1, 0, 2)] + [(f'_s{i}', i + 2, 0, 2) for i in range(len(secs))])
    for f in (tag + '.exe', tag + '.pdb', tag + '.map'): pathlib.Path(f).unlink(missing_ok=True)
    for t in range(times):
        p = subprocess.run([W, B + '/LINK.EXE', '/NOLOGO', '/NODEFAULTLIB', '/ENTRY:y', '/SUBSYSTEM:WINDOWS', '/BASE:0x400000', '/FIXED', '/OPT:REF', '/INCREMENTAL:NO', f'/MAP:{tag}.map', f'/OUT:{tag}.exe', 'y.obj', *[f'/INCLUDE:_s{i}' for i in range(len(secs))], *extra], capture_output=True, text=True, errors='replace')
    print(f'{tag}: {what}: exit {p.returncode}', (p.stdout + p.stderr).strip()[:160])
    if p.returncode or not pathlib.Path(tag + '.map').exists(): return
    print('    ' + '  '.join(f'{m[1]}:{m[2]} {m[4]}({m[3].lstrip("0") or "0"})' for m in re.finditer(r' 000([1-9]):([0-9a-f]{8}) ([0-9a-f]{8})H (\S+)', open(tag + '.map').read())))
    b = open(tag + '.exe', 'rb').read(); pe = struct.unpack_from('<I', b, 60)[0]; names = 'export import resource exception security reloc debug arch gp tls loadconfig bound iat'.split()
    print('    header directories:', ', '.join(f'{names[i]} {a:#x}+{s:#x}' for i in range(13) for a, s in [struct.unpack_from('<II', b, pe + 24 + 96 + 8 * i)] if a))
    i = b.find(b'RSDS')
    if i >= 0: print('    debug record: age', struct.unpack_from('<I', b, i + 20)[0], 'path', b[i + 24:].split(b'\0', 1)[0].decode('latin1')[-40:])
plain = dict(name='.rdata', flags=RDATA, align=32, data=b'RDATA-PLAIN-32--'); rtti = dict(name='.rdata$r', flags=RDATA, align=4, data=b'RTTI....'); xd = dict(name='.xdata$x', flags=RDATA, align=4, data=b'XDATA...')
crt = dict(name='.CRT$XCU', flags=0x40300040, align=4, data=b'XCU.'); dat = dict(name='.data', flags=DATA, align=64, data=b'DATA....')
iat = dict(name='.idata$5', flags=IDATA, align=4, data=b'IAT-IAT-' * 3)
test('a', '/DEBUG, no /MERGE', [iat, plain, rtti, xd, crt, dat], ['/DEBUG', '/PDB:a.pdb'])
test('b', '/DEBUG with /MERGE:.CRT=.data, linked twice into one .pdb', [iat, plain, rtti, xd, crt, dat, dict(name='.idata$2', flags=IDATA, align=4, data=bytes(40)), dict(name='.idata$6', flags=IDATA, align=2, data=b'NAMES...')], ['/DEBUG', '/PDB:b.pdb', '/MERGE:.CRT=.data'], times=2)
test('c', 'the same without /DEBUG', [iat, plain, rtti, xd, crt, dat], ['/MERGE:.CRT=.data'])
test('d', 'resources as .rsrc$01 and .rsrc$02, and a section .data1', [plain, dict(name='.rsrc$01', flags=RDATA, align=4, data=bytes(16)), dict(name='.rsrc$02', flags=RDATA, align=4, data=b'RSRC' * 8), dict(name='.data1', flags=DATA, align=16, data=b'DATA1...')])
test('e', 'resources under the plain name .rsrc', [plain, dict(name='.rsrc', flags=RDATA, align=4, data=b'RSRC' * 8)])
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
