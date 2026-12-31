"""Look in the Xbox program's data for I3DL2 listener settings (the room echo of DirectSound).
A setting is twelve 4-byte values (DSI3DL2LISTENER, layout from memory of Microsoft's public dsound.h): room, room HF (whole numbers, 1/100 dB),
room rolloff, decay time (s), decay HF ratio (floats), reflections (1/100 dB), reflections delay (s), reverb (1/100 dB), reverb delay (s),
diffusion (%), density (%), HF reference (Hz). A place counts when all twelve lie in the ranges Microsoft allows; all-zero places are left out.
Usage: python3 -I tools/xbox/i3dl2.py [--pc]      --pc looks in work/sh4.exe instead (the PC's DirectSound has the same structure)"""
import sys, struct, pathlib
R = pathlib.Path(__file__).resolve().parent.parent.parent; sys.path.insert(0, str(R / 'tools/xbox'))
def ok(v):
    room, hf, roll, decay, dhf, refl, rdel, rev, vdel, diff, dens, hfref = v
    return (-10000 <= room <= 0 and -10000 <= hf <= 0 and 0 <= roll <= 10 and 0.1 <= decay <= 20 and 0.1 <= dhf <= 2 and -10000 <= refl <= 1000
            and 0 <= rdel <= 0.3 and -10000 <= rev <= 2000 and 0 <= vdel <= 0.1 and 0 <= diff <= 100 and 0 <= dens <= 100 and 20 <= hfref <= 20000)
if '--pc' in sys.argv:
    b = (R / 'work/sh4.exe').read_bytes(); pe = struct.unpack_from('<I', b, 0x3c)[0]; base = struct.unpack_from('<I', b, pe + 52)[0]; o = pe + 24 + struct.unpack_from('<H', b, pe + 20)[0]
    secs = [(nm.rstrip(b'\0').decode(), base + va, b[ra:ra + rs]) for nm, vs, va, rs, ra in (struct.unpack_from('<8sIIII', b, o + 40 * i) for i in range(struct.unpack_from('<H', b, pe + 6)[0]))]
else:
    from xbe import Xbe
    x = Xbe(); secs = [(nm, va, x.b[ra:ra + rs]) for nm, va, vs, ra, rs, fl in x.sec]
n = 0
for nm, va, d in secs:
    for o in range(0, len(d) - 47, 4):
        v = struct.unpack_from('<iifffififfff', d, o)
        if ok(v): n += 1; print(f'{nm} {va + o:#x}: ' + ', '.join(f'{q:g}' if isinstance(q, float) else str(q) for q in v))
print(f'{n} places')
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
