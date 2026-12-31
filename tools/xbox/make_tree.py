"""Made the Xbox tree, once: xbox/src and xbox/include as a copy of the PC source (src, include), with each function's place in the Xbox
program written above it. The tree is the truth now and has been changed since; running this again would write over that work, so it refuses when
xbox/src exists (--force overrules).
What it changes in the copy:
- `// PC 0x004ef4c0` becomes `// XBOX 0x000f2310 PC 0x004ef4c0`, the place from work/xbox/map.tsv (tools/xbox/map.py).
  `// XBOX 0x... guess PC 0x...`: nothing confirms the place yet.  `// XBOX none PC 0x...`: the map found no place.
- `__declspec(align(16))` is taken out everywhere: most of the Xbox program's functions come out only without it. Where the Xbox program
  does align, it is put back (tools/xbox/apply_alignment.py).
- the checks of the PC's structure sizes (`typedef char x[sizeof(T) == n ? 1 : -1];`) are taken out: without alignment the sizes are others.
Usage: python3 -I tools/xbox/make_tree.py [--force]"""
import sys, re, csv, pathlib, shutil
R = pathlib.Path(__file__).resolve().parent.parent.parent; X = R / 'xbox'
if (X / 'src').exists() and '--force' not in sys.argv: sys.exit(__doc__)
M = {(r['file'], r['function']): r for r in csv.DictReader(open(R / 'work/xbox/map.tsv'), delimiter='\t', quoting=3)}
n = {'place': 0, 'guess': 0, 'none': 0, 'unknown': 0}
for top in ('src', 'include'):
    if (X / top).exists(): shutil.rmtree(X / top)
    for f in sorted((R / top).rglob('*')):
        if f.is_dir() or f.name == '.DS_Store': continue
        o = X / f.relative_to(R); o.parent.mkdir(parents=True, exist_ok=True)
        if f.suffix.lower() not in ('.c', '.cpp', '.h', '.inc'): shutil.copy2(f, o); continue
        t = f.read_text(errors='surrogateescape'); rel = str(f.relative_to(R))
        def line(m):
            r = M.get((rel, m[3]))
            if r is None: n['unknown'] += 1; w = 'none'
            elif not r['xbox_address']: n['none'] += 1; w = 'none'
            elif not r['confirmed_by']: n['guess'] += 1; w = f"0x{int(r['xbox_address'], 16):08x} guess"
            else: n['place'] += 1; w = f"0x{int(r['xbox_address'], 16):08x}"
            return f'// XBOX {w} {m[1]}\n{m[2]}{m[3]}'
        t = re.sub(r'//\s*(PC(?:-EDITED)? 0x[0-9a-fA-F]+[^\n]*)\n([^\n(]*?)([\w:~]+)(?=\s*\()', line, t)
        t = re.sub(r'__declspec\(align\(16\)\)[ \t]*', '', t)
        t = re.sub(r'^[ \t]*typedef char \w+\[[^\n\]]*\? 1 : -1\];[^\n]*\n', '', t, flags=re.M)
        o.write_text(t, errors='surrogateescape')
print(f"xbox/src and xbox/include written: {n['place']} functions with a confirmed place, {n['guess']} with a guessed one, {n['none']} without, {n['unknown']} the map does not know")
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
