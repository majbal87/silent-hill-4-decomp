"""Where do functions begin in the Xbox program's code (section .text)?
A place counts as a beginning when a call instruction somewhere in the code leads to it, when a table in the data holds its address and it
stands on a 16-byte line, or when it stands on a 16-byte line right after the filler between functions (bytes CC), unless a proven function
of ours goes on there (work/xbox/link/pieces.tsv, made by link/final.py; without it a few functions look cut short).
  starts() -> sorted list of addresses        size(address) -> bytes up to the filler before the next beginning
Usage as a program:  python3 -I tools/xbox/starts.py     prints the counts and writes work/xbox/starts.tsv (address, bytes, how it was seen)."""
import sys, struct, pathlib, bisect
R = pathlib.Path(__file__).resolve().parent.parent.parent; sys.path.insert(0, str(R / 'tools/xbox'))
from xbe import Xbe
_c = {}
def table():
    if _c: return _c
    x = Xbe(); va, t = x.text; end = va + len(t); how = {}
    p = t.find(b'\xe8')
    while p >= 0 and p + 5 <= len(t):   # call rel32
        to = (va + p + 5 + struct.unpack_from('<i', t, p + 1)[0]) & 0xffffffff
        if va <= to < end: how.setdefault(to, set()).add('call')
        p = t.find(b'\xe8', p + 1)
    # a wrong reading of bytes that are no call gives a place nobody else names: keep a call's place only on a 16-byte line or when three calls agree
    calls = {}
    p = t.find(b'\xe8')
    while p >= 0 and p + 5 <= len(t):
        to = (va + p + 5 + struct.unpack_from('<i', t, p + 1)[0]) & 0xffffffff
        if va <= to < end: calls[to] = calls.get(to, 0) + 1
        p = t.find(b'\xe8', p + 1)
    how = {a: {'call'} for a, n in calls.items() if a % 16 == 0 or n >= 3}
    for nm, sva, vs, ra, rs, fl in x.sec:
        if nm in ('.rdata', '.data'):
            d = x.b[ra:ra + rs]
            for o in range(0, len(d) - 3, 4):
                v = struct.unpack_from('<I', d, o)[0]
                if va <= v < end and v % 16 == 0 and t[v - va - 1] in (0xcc, 0xc3, 0x90) : how.setdefault(v, set()).add('table')
    for a in range((va + 15) & ~15, end, 16):
        o = a - va
        if t[o - 1] == 0xcc and t[o] != 0xcc: how.setdefault(a, set()).add('filler')
    # a byte CC can also be the last of an instruction in front of a 16-byte line. Where a function of ours that is proven equal goes on over such a place, nothing begins there
    pc = R / 'work/xbox/link/pieces.tsv'; cut = 0
    if pc.exists():
        q = [l.split('\t') for l in pc.read_text().splitlines()[1:]]; q = sorted((int(l[1], 16), int(l[1], 16) + int(l[2])) for l in q if l[0] == '.text'); b = [i for i, _ in q]
        for a in list(how):
            i = bisect.bisect_left(b, a) - 1
            if i >= 0 and q[i][0] < a < q[i][1]: del how[a]; cut += 1      # also where a table of a switch or a number that looks like a call names the place
    _c.update(x=x, how=how, list=sorted(how), cut=cut); return _c
def starts(): return table()['list']
def size(a):
    c = table(); L = c['list']; i = bisect.bisect_right(L, a); va, t = c['x'].text; e = (L[i] if i < len(L) else va + len(t)) - va; s = a - va
    while e > s and t[e - 1] == 0xcc: e -= 1
    return e - s
if __name__ == '__main__':
    c = table(); L = c['list']; out = R / 'work/xbox'; out.mkdir(parents=True, exist_ok=True)
    (out / 'starts.tsv').write_text('address\tbytes\tseen_by\n' + ''.join(f'{a:#x}\t{size(a)}\t{" ".join(sorted(c["how"][a]))}\n' for a in L))
    import collections; k = collections.Counter(' '.join(sorted(v)) for v in c['how'].values())
    print(f'{len(L)} beginnings in .text ({c["x"].text[0]:#x} to {c["x"].text[0] + len(c["x"].text[1]):#x}); not on a 16-byte line: {sum(a % 16 != 0 for a in L)}'); [print(f'  {n:6} {w}') for w, n in k.most_common()]; print(f'  {c["cut"]:6} places taken out: they lie inside a proven function')
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
