"""ps2_file.py <file.c> [level, default 3ldk] (run ps2_links.py <level> first): the prototype's listing of a level's file, squeezed: signature, locals, and per line what it refers to"""
import re,sys,pathlib
R=pathlib.Path(__file__).resolve().parents[2]; lev=sys.argv[2] if len(sys.argv)>2 else '3ldk'
rel={}
if not (R/f'work/ps2/rel-{lev}.txt').exists(): sys.exit(f'python3 -I tools/events/ps2_links.py {lev}   makes the list this needs')
for b in (R/f'work/ps2/rel-{lev}.txt').read_text().split('\n== '):
  L=b.split('\n'); h=L[0].split()
  if len(h)>4: rel[(h[0],int(h[1],16))]=L
f=[x for x in (R/'original/ps2-e3-prototype/dwarf2cpp/E3/sh4').rglob(sys.argv[1])][0]
t=f.read_text(errors='replace')
for m in re.finditer(r'// Start address: 0x(\w+)\n([^\n]*)\n\{\n(.*?)// Func End, Address: \w+, Func Offset: 0x(\w+)',t,re.S):
  a=int(m[1],16); n=re.search(r'(\w+)\(',m[2])[1]; L=rel.get((n,a),[''])
  refs={}
  for l in L[1:]:
    p=l.split()
    if len(p)==4: refs.setdefault(p[0],[]).append(('' if p[2]=='call' else '&')+p[3])
  lines=[]
  for x in re.findall(r'Line (\d+),',m[3]):
    if x not in lines: lines.append(x)
  loc=[x.strip() for x in m[3].split('\n') if x.strip() and not x.strip().startswith('//')]
  print(f"\n{m[2]}  size {int(m[4],16)}   {' '.join(loc)}")
  print('   '+'; '.join(x+(' '+', '.join(refs[x]) if x in refs else '') for x in lines))
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
