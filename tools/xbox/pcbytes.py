"""pcbytes.py <xbox/src/file.c> <function ...> [--text form.c]: builds functions of the Xbox tree with the PC's compiler (toolchain/msvc7.0, /O2 /GS) and compares them with the
PC's program, at the address of their `PC 0x...` line. A second witness for the text of a function that is the same in both programs: a wording that gives the Xbox's bytes
with 7.1 and the PC's bytes with 7.0 is worth more than one that gives only the first. It proves nothing where the two programs differ in the function itself."""
import sys
if __name__ == '__main__' and len(sys.argv) < 3: sys.exit(__doc__)
import sys, re, struct, subprocess, pathlib
sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
import trial
R = trial.R; EXE = next((R / 'original/gog-v7').rglob('SILENT HILL 4.exe'), None)
if EXE is None: sys.exit("the PC's program is not in original/gog-v7")
b = EXE.read_bytes(); pe = struct.unpack_from('<I', b, 60)[0]; base = struct.unpack_from('<I', b, pe + 52)[0]
S = [struct.unpack_from('<IIII', b, pe + 24 + struct.unpack_from('<H', b, pe + 20)[0] + 40 * i + 8) for i in range(struct.unpack_from('<H', b, pe + 6)[0])]
def read(va, n): return next(b[ro + va - base - rva:ro + va - base - rva + n] for vs, rva, rs, ro in S if rva <= va - base < rva + max(vs, rs))
def compare(case, func):
    """(bytes that differ, our length) with compiler 7.0, links left out; None if it does not build"""
    d = trial.tmp(); s = d / f'pc{case.sfx}'; o = d / 'pc.obj'; o.unlink(missing_ok=True); s.write_text(case.make(func), errors='surrogateescape')
    at = re.search(r'//\s*XBOX [^\n]*?PC (0x[0-9a-fA-F]+)[^\n]*\n[^\n(]*?(?<![\w:~])' + re.escape(case.fn) + r'\s*\(', case.text)
    if not at: sys.exit(f'{case.fn}: no PC address in the line above it')
    subprocess.run([str(trial.W), 'toolchain/msvc7.0/Bin/CL.EXE', '/nologo', '/c', '/O2', '/GS', '/Ixbox/include', f'/I{case.path.parent.relative_to(R)}', '/Itoolchain/msvc7.0/Include', f'/Fo{o.relative_to(R)}', str(s.relative_to(R))], cwd=R, capture_output=True)
    f = trial.funcs(o, case.fn).get(case.fn) if o.exists() else None
    if not f: return None
    c, rel = f; g = read(int(at[1], 16), len(c)); link = {i for r in rel for i in range(r[0], r[0] + 4)}
    return sum(c[i] != g[i] for i in range(len(c)) if i not in link), len(c)
if __name__ == '__main__':
    a = sys.argv[1:]; form = None
    if '--text' in a: i = a.index('--text'); form = pathlib.Path(a[i + 1]).read_text().rstrip('\n'); del a[i:i + 2]
    for fn in a[1:]:
        c = trial.Case(a[0], fn); r = compare(c, form or c.func)
        print(f'{fn}: ' + ('does not build with 7.0' if r is None else f'{r[1]} bytes with 7.0, {r[0]} differ from the PC program' + (': EQUAL' if r[0] == 0 else '')))
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
