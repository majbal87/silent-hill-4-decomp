"""Which of the prototype's functions load a given number: for a constant the game has at a place where our file lacks a use of it.
Usage: python3 -I tools/ps2_const.py 43e6[,447a] [part of the file's path]     (the upper half of the float: 43e6 is 460.0)
Reads the prototype's code directly: lui rt, imm (opcode 0x0f) with imm = the float's upper 16 bits."""
import sys, csv, struct, pathlib; sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent)); from setup import need; need('original/ps2-e3-prototype/SLUS_208.73', 'work/ps2/functions.tsv')
R = pathlib.Path(__file__).resolve().parent.parent
if len(sys.argv) < 2: sys.exit(__doc__)
b = (R / 'original/ps2-e3-prototype/SLUS_208.73').read_bytes(); u = lambda f, o: struct.unpack_from('<' + f, b, o)
ph, pn = u('I', 28)[0], u('H', 44)[0]; seg = [u('8I', ph + 32 * i) for i in range(pn)]
def off(v):
    for t, o, va, _, fs, ms, _, _ in seg:
        if t == 1 and va <= v < va + fs: return o + v - va
want = [int(x, 16) for x in sys.argv[1].split(',')]; part = sys.argv[2] if len(sys.argv) > 2 else ''
for r in csv.DictReader(open(R / 'work/ps2/functions.tsv'), delimiter='\t', quoting=3):
    if part not in r['file'].replace('\\', '/'): continue
    o = off(int(r['address'], 16)); hits = []
    if o is None: continue
    for i in range(0, int(r['size']), 4):
        w = u('I', o + i)[0]
        if w >> 26 == 0x0f and (w & 0xffff) in want: hits.append(f'{w & 0xffff:04x}@{i:x}')
    if hits: print(r['file'].split('\\')[-1], r['name'], r['size'], ' '.join(hits))
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
