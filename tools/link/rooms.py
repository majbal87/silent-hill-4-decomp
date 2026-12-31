"""Rooms: places among the game's variables without a value that no object of ours fills, and what points into them.
  SH4_LINK=<you> python3 -I tools/link/rooms.py          reads work/link-<you> (run tools/link/ready.py first)
  SH4_LINK=<you> python3 -I tools/link/rooms.py 0x1090be4 0x1090c00      every reference of the program into this stretch, and nothing else
The linker lays the files' blocks (.bss) one behind the other, each on the line its strictest variable asks for. Where the game's next block begins
elsewhere than that rule says, there is a room. For each: from, to, bytes, where the linker would put the next block, the file before and the
file behind, the files between them that have no block of ours, and each reference into it with the functions it stands in. References are found
by their value: any four bytes of the program that are an address in the room; a few are chance.
What to do with a room: docs/how-to-make-a-file-ready.md, "A room". There is none left; one that comes back is a mistake."""
import sys, struct, bisect, collections, pathlib
sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
from model import *

def main():
    M = Model(); exe = M.exe
    code = sorted(((p.addr, p.addr + p.size, p) for un in M.units for p in un.pieces if p.kind == '.text' and p.addr), key=lambda x: x[:2]); st = [c[0] for c in code]
    def where(a):
        i = bisect.bisect_right(st, a) - 1
        return code[i][2].unit.rel[4:] + ': ' + code[i][2].nice() if i >= 0 and a < code[i][1] else f'{a:#x} (no function of ours)'
    refs = collections.defaultdict(list)
    for nm, va, rs, ro, fl, vs in exe.sec[:3]:
        d = exe.rd(va, rs)
        for i in range(len(d) - 3):
            v = struct.unpack_from('<I', d, i)[0]
            if BSS0 <= v < BSS1: refs[v].append(va + i)
    keys = sorted(refs)
    def show(a, b):
        for k in keys[bisect.bisect_left(keys, a):bisect.bisect_left(keys, b)]:
            print(f'      {k:#x} (+{k - a}): {len(refs[k])} times, ' + '; '.join(sorted({where(r) for r in refs[k]}))[:240])
    if len(sys.argv) == 3: show(int(sys.argv[1], 16), int(sys.argv[2], 16)); return
    B = sorted((p for un in M.units for p in un.pieces if p.group == '.bss' and p.addr and p.addr < COMMON0), key=lambda p: p.addr)
    end = BSS0; prev = None; n = 0
    for p in B:
        want = end + (-end % p.align)
        if p.addr != want:
            n += 1; i = prev.unit.index if prev else -1
            print(f'{end:#x} to {p.addr:#x}: {p.addr - end:,} bytes (the linker would go on at {want:#x}); between {prev.unit.rel[4:] if prev else "the start"} and {p.unit.rel[4:]}')
            mid = [un.rel[4:] for un in M.order[i + 1:p.unit.index]]
            if mid: print('      files between them: ' + ' '.join(mid)[:300])
            show(end, p.addr)
        end = max(end, p.addr + p.size); prev = p
    lost = [p for un in M.units for p in un.pieces if p.group == '.bss' and p.addr is None]
    for p in lost: print(f'no place known: {p.unit.rel[4:]}: {p.nice()[:60]}, {p.size:,} bytes')
    print(f'{len(B)} blocks with a place, {n} rooms, {len(lost)} blocks without a place')

if __name__ == '__main__': main()
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
