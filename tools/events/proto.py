"""The debug data of one of the prototype's files, squeezed: its own globals, then each function with its locals and its list of line:offset. For
files whose code the prototype lacks (the levels, some enemies) the lines and the sizes between them are a map of the code.
Usage: python3 -I tools/events/proto.py <the end of the file's path, e.g. subway0/cynthia.c or en_killer_last.c>"""
import sys,pathlib; sys.path.insert(0,str(pathlib.Path(__file__).resolve().parent.parent)); from setup import need; need('original/ps2-e3-prototype/dwarf2cpp')
import sys,re,pathlib
D=pathlib.Path(__file__).resolve().parents[2]/'original/ps2-e3-prototype/dwarf2cpp'; w='/'.join(sys.argv[1:])
if not w: sys.exit(__doc__)
t=next((f for f in sorted(D.rglob('*.c')) if str(f).endswith('/'+w)),None)
if not t: sys.exit(f'the prototype has no file {w}')
t=t.read_text()
i=t.index('\n// \n// Start address')
head=t[:i]
# globals: after last struct/enum closing
k=max(head.rfind('\n};\n'),head.rfind('\n}\n')); print(head[k+3:].strip()[:6000]); print('=====')
for m in re.finditer(r'// Start address: (0x[0-9a-f]+)\n(.*?)\n\{\n(.*?)\n\}',t[i:],re.S):
    a,sig,b=m.groups(); loc=[l.strip() for l in b.split('\n') if l.strip() and not l.strip().startswith('//')]
    ln=re.findall(r'Line (\d+), Address: 0x[0-9a-f]+(?:, Func Offset: (0x[0-9a-f]+|0))?',b); end=re.search(r'Func End, Address: \S+ Func Offset: (\S+)',b)
    print(sig,'|',' '.join(loc)); print('    ',' '.join(f'{x}:{y.replace("0x","")}' for x,y in ln),'end',end and end[1])
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
