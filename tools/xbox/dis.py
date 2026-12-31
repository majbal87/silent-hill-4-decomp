"""Show the Xbox program's instructions.
Usage: python3 -I tools/xbox/dis.py <address> [bytes, default 0x80]
Addresses are the Xbox program's own (hexadecimal, the program is loaded at 0x10000). Needs Xcode's llvm-objdump.
Exit status: 0 shown. 2 wrong use, or the program has nothing at that address."""
import sys, struct, subprocess, tempfile, pathlib, re
if len(sys.argv) < 2: sys.exit(__doc__)
R = pathlib.Path(__file__).resolve().parent.parent.parent; sys.path.insert(0, str(R / 'tools/xbox'))
def dis(b, base=0):
    hdr = struct.pack('<HHIIIHH', 0x14c, 1, 0, 20 + 40 + len(b), 0, 0, 0); sec = struct.pack('<8sIIIIIIHHI', b'.text', 0, 0, len(b), 60, 0, 0, 0, 0, 0x60500020)
    with tempfile.NamedTemporaryFile(suffix='.obj', delete=False) as f: f.write(hdr + sec + bytes(b) + struct.pack('<I', 4)); nm = f.name
    t = subprocess.run(['xcrun', 'llvm-objdump', '-d', '--no-show-raw-insn', '--x86-asm-syntax=intel', nm], capture_output=True, text=True).stdout
    pathlib.Path(nm).unlink(); L = []
    for l in t.split('\n'):
        m = re.match(r'\s*([0-9a-f]+):\s+(.*)', l)
        if m:
            a = int(m[1], 16); s = re.sub(r'(?<=[\s,\[+-])0x([0-9a-f]+) <\.text\+0x[0-9a-f]+>', lambda q: f'{(int(q[1], 16) + base) & 0xffffffff:#x}', m[2]) if base else m[2]
            L.append((a + base, re.sub(r'\s+', ' ', s)))
    return L
if __name__ == '__main__':
    from xbe import Xbe
    def stop(why): print(why, file=sys.stderr); sys.exit(2)
    try: a = int(sys.argv[1], 16); n = int(sys.argv[2], 0) if len(sys.argv) > 2 else 0x80
    except ValueError: stop(__doc__)
    x = Xbe()
    if n <= 0 or x.where(a) is None: stop(f'{sys.argv[1]}: the program has nothing there (it is loaded at {x.base:#x})')
    for at, s in dis(x.rd(a, n), a): print(f'{at:08x}  {s}')
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
