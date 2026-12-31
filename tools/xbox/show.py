"""Everything known about one function of the Xbox program: the map's line, Ghidra's C text, the program's instructions.
Usage: python3 -I tools/xbox/show.py <function or address>      a name of work/xbox/map.tsv or symbols.tsv, a name Ghidra's list has, or an Xbox address
                                                                (hexadecimal, with or without 0x; an address inside a function shows that function)
What it prints, and where each part is from:
  the map         the lines of work/xbox/map.tsv for the place (tools/xbox/map.py made them from the PC source), and what symbols.tsv,
                  xbox-only.tsv and map-clashes.tsv say about it
  Ghidra          name, size, who calls it and what it calls (work/xbox/ghidra/functions.tsv), then its C text (work/xbox/ghidra/c/<address>.c).
                  Both are made by tools/xbox/ghidra.py. A name that ends in _guess stands at a place nothing confirms; a name ms_... is
                  Microsoft's library code. The C text is Ghidra's reading, not the source: types and arguments are its guesses.
                  Only functions of the game's range (0x11050 to 0x172250) have a C text
  instructions    the Xbox program's own, as tools/xbox/dis.py shows them, up to the next beginning; names of called functions and variables
                  are written behind the line
Nothing is built or changed."""
import sys, csv, re, bisect, pathlib
if len(sys.argv) != 2: sys.exit(__doc__)
R = pathlib.Path(__file__).resolve().parent.parent.parent; sys.path.insert(0, str(R / 'tools/xbox'))
X = R / 'work/xbox'; G = X / 'ghidra'
rows = lambda p: list(csv.DictReader(open(p), delimiter='\t', quoting=3)) if p.exists() else []
for f in ('map.tsv', 'ghidra/functions.tsv'):
    if not (X / f).exists(): sys.exit(f'work/xbox/{f} is not there: python3 -I tools/xbox/{"map" if f == "map.tsv" else "ghidra"}.py makes it')
M, S, XO, CL, F = rows(X / 'map.tsv'), rows(X / 'symbols.tsv'), rows(X / 'xbox-only.tsv'), rows(X / 'map-clashes.tsv'), rows(G / 'functions.tsv')
fa = {int(r['address'], 16): r for r in F}; FA = sorted(fa); w = sys.argv[1]
hx = lambda v: int(v, 16) if v else None
last = lambda n: n.rpartition(' ')[2]

# which place is meant
found = {}   # address -> why
for r in M:
    if r['function'] == w: found.setdefault(hx(r['xbox_address']), []).append(f"map.tsv: {r['file']}")
for r in S:
    if r['kind'] == 'function' and last(r['name']) == w: found.setdefault(hx(r['xbox_address']), []).append('symbols.tsv')
for r in F:
    if r['name'] == w: found.setdefault(int(r['address'], 16), []).append("Ghidra's list")
if not found and re.fullmatch(r'(0x)?[0-9a-fA-F]{4,8}', w): found[int(w, 16)] = ['the address given']
if not found: sys.exit(f'{w}: no function of that name in map.tsv, symbols.tsv or Ghidra\'s list, and not an address')
if None in found and len(found) == 1:
    for r in M:
        if r['function'] == w: print(f"{r['file']}: {w}, PC {r['pc_address']}: the map has NO PLACE for it in the Xbox program (that is not yet \"the Xbox lacks it\")")
    sys.exit()
found.pop(None, None)
if len(found) > 1:
    print(f'{w} stands at {len(found)} places; give the address:')
    for a, y in sorted(found.items()): print(f'  {a:#010x}  {"; ".join(y)}')
    sys.exit()
a = next(iter(found))
if a not in fa:   # an address inside a function, or a place Ghidra has no function at
    i = bisect.bisect_right(FA, a) - 1; b = FA[i] if i >= 0 else None
    if b is not None and a < b + int(fa[b]['size']): print(f'{a:#x} is inside the function at {b:#x}; that one is shown'); a = b
    else: print(f'Ghidra has no function at {a:#x}' + (f'; the one before it is at {b:#x}, {fa[b]["size"]} bytes' if b is not None else ''))

# the map
print(f'=== Xbox {a:#010x}')
print('--- the map (work/xbox/map.tsv: place by place of the PC source; verdicts compare OUR build of the PC source with the Xbox bytes)')
mine = [r for r in M if hx(r['xbox_address']) == a]
mine.sort(key=lambda r: (r['function'] != w, 'shared place' in r['found_by']))   # the one asked for first, then the one that stands there by its own bytes
for r in mine[:6]:
    print(f"{r['file']}: {r['function']}   PC {r['pc_address']}   {r['verdict']}" + (f", likeness {r['likeness']}" if r['likeness'] else '') + f"   our build {r['our_bytes']} bytes, Xbox {r['xbox_bytes']} bytes")
    print(f"    place found by: {r['found_by']}; confirmed by: {r['confirmed_by'] or 'nothing, the place is a GUESS'}" + (f"\n    notes: {r['notes']}" if r['notes'] else ''))
if len(mine) > 6: print(f'and {len(mine) - 6} more lines of the map for this place (the linker made identical functions one): ' + ', '.join(r['function'] for r in mine[6:]))
if not mine: print('no line of the map has this place')
sy = [r for r in S if hx(r['xbox_address']) == a]
for r in sy[:6]: print(f"symbols.tsv: {r['name']} ({r['kind']}), {r['uses']} uses" + (f", other links lead to {r['other_addresses']}" if r['other_addresses'] else ''))
if len(sy) > 6: print(f'and {len(sy) - 6} more names of symbols.tsv for this place: ' + ', '.join(last(r['name']) for r in sy[6:]))
for r in rows(G / 'starts-report.tsv'):
    if hx(r['address']) == a and (r['seen_by'] == 'no list' or r['result'] in ('made', 'NOT MADE', 'LOST')): print(f"starts-report.tsv (tools/xbox/ghidra.py): seen by {r['seen_by']}; {r['result']}: {r['detail']}")
for r in XO:
    if hx(r['xbox_address']) == a: print(f"xbox-only.tsv: no PC function claims this place; {r['bytes']} bytes, {r['instructions']} instructions; behind {r['pc_function_before']}, before {r['pc_function_after']}")
for r in CL:
    if a in (hx(r['map_address']), hx(r['calls_lead_to'])): print('map-clashes.tsv: ' + ', '.join(f'{k}={v}' for k, v in r.items() if v))

# Ghidra
nm = lambda q: f"XBOXKRNL:{q[9:]}" if q.startswith('XBOXKRNL:') else f"{fa[int(q, 16)]['name']} ({int(q, 16):#x})" if int(q, 16) in fa else q
g = fa.get(a)
if g:
    print(f"\n--- Ghidra (work/xbox/ghidra/functions.tsv): {g['name']}, {g['size']} bytes, {g['kind']}" + (', a thunk (only jumps on)' if g['thunk'] == 'true' else ''))
    print(f"called by {g['callers']}: " + ', '.join(map(nm, g['caller_list'].split())) if g['caller_list'] else 'called by: no function Ghidra knows (a table may hold its address)')
    print(f"calls {g['callees']}: " + ', '.join(map(nm, g['callee_list'].split())) if g['callee_list'] else 'calls: nothing')
c = G / 'c' / f'{a:08x}.c'
print(f"\n--- Ghidra's C text ({c.relative_to(R)})")
print(re.sub(r'\n\s*\n', '\n', c.read_text()).strip() if c.exists() else "(none: Ghidra's C text is written for the game's range only, 0x11050 to 0x172250)" if g and g['kind'] != 'game' else '(none)')

# the instructions
from xbe import Xbe
from dis import dis
x = Xbe(); tva, t = x.text
names = {b: r['name'] for b, r in fa.items()}
for r in rows(G / 'in/names.tsv'):
    if r['kind'] == 'data': names.setdefault(int(r['address'], 16), r['name'])
for r in rows(G / 'in/kernel.tsv'): names[int(r['slot'], 16)] = 'kernel: ' + r['name']
i = bisect.bisect_right(FA, a); e = FA[i] if i < len(FA) else a + 0x100
for nme, va, vs, ra, rs, fl in x.sec:
    if va <= a < va + vs: e = min(e, va + rs)
b = x.rd(a, max(e - a, 0))
while b and b[-1] == 0xcc: b = b[:-1]
print(f"\n--- the Xbox program's instructions, {a:#x} to {a + len(b):#x} ({len(b)} bytes, up to the next beginning Ghidra has)")
for at, s in dis(b, a):
    n = [names[v] for v in (int(q, 16) for q in re.findall(r'0x([0-9a-f]{5,8})\b', s)) if v in names and v != a]
    print(f'{at:08x}  {s}' + (f'   ; {", ".join(n)}' if n else ''))
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
