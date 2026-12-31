"""Where does the Xbox program's code or data name an address? Looks for the 4 bytes of each address in every section.
For a hit in code it also says which function it stands in (beginnings from tools/xbox/starts.py) and, when tools/xbox/find.py located that
function, the PC name. A hit is the bytes of the address, not proof of a use: a number that happens to be equal is shown too.
Usage: python3 -I tools/xbox/refs.py <address> [<address> ...]     (hexadecimal)"""
import sys, struct, pathlib, bisect
R = pathlib.Path(__file__).resolve().parent.parent.parent; sys.path.insert(0, str(R / 'tools/xbox'))
from xbe import Xbe
import starts
if len(sys.argv) < 2: sys.exit(__doc__)
x = Xbe(); S = starts.starts(); names = {}
f = R / 'work/xbox/find-7-1-O2-arch-SSE-noalign.tsv'
if f.exists():
    for l in f.read_text().split('\n')[1:]:
        c = l.split('\t')
        if len(c) > 6 and c[5] == 'FOUND': names[int(c[6], 16)] = c[1]
def fn(a):
    i = bisect.bisect_right(S, a) - 1; s = S[i] if i >= 0 else 0; return f'in function {s:#x}' + (f' ({names[s]})' if s in names else '')
for arg in sys.argv[1:]:
    v = int(arg, 16); k = struct.pack('<I', v); print(f'{v:#x}:')
    for nm, va, vs, ra, rs, fl in x.sec:
        d = x.b[ra:ra + rs]; p = d.find(k)
        while p >= 0: print(f'  {nm} {va + p:#x} ' + (fn(va + p) if nm == '.text' else '')); p = d.find(k, p + 1)
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
