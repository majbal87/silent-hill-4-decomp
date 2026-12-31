"""ps2_links.py <3ldk|subway|forest|...>: what every function and table of a level (its code is not in the prototype) refers to, from the
relocation list that is there: work/ps2/rel-<level>.txt. Lines: developers' line number, offset in the function, kind, name."""
import sys
if __name__=='__main__' and len(sys.argv)<2: sys.exit(__doc__)
import sys,pathlib; sys.path.insert(0,str(pathlib.Path(__file__).resolve().parent.parent)); from setup import need; need('original/ps2-e3-prototype/SLUS_208.73','original/ps2-e3-prototype/dwarf2cpp')
import struct,csv,pathlib,re,sys,bisect
R=pathlib.Path(__file__).resolve().parents[2]
lev=sys.argv[1]
el=(R/'original/ps2-e3-prototype/SLUS_208.73').read_bytes(); u=lambda f,o:struct.unpack_from('<'+f,el,o)
sho=u('I',32)[0]; S=[u('10I',sho+40*i) for i in range(u('H',48)[0])]; sn=lambda o:el[o:el.index(b'\0',o)].decode('latin1'); N=[sn(S[u('H',50)[0]][4]+x[0]) for x in S]
sec=[i for i,n in enumerate(N) if n.startswith('o_'+lev)][0]; rs=S[sec+1]
sym=S[3]; st=S[2][4]; Y=[u('IIIBBH',sym[4]+16*i) for i in range(sym[5]//16)]
mine=[(y[1],y[2],sn(st+y[0]),y[3]&15) for y in Y if y[5]==sec and y[3]&15 in(1,2)]
mine.sort()
lines={}
D=R/'original/ps2-e3-prototype/dwarf2cpp/E3/sh4'
for f in D.rglob('*.c'):
  t=f.read_text(errors='replace')
  if 'Address: 0x1e' not in t and 'Address: 0x1f' not in t: continue
  for m in re.finditer(r'// Start address: 0x(\w+)\n([^\n]*)\n(.*?)Func End',t,re.S):
    lines[(int(m[1],16),re.search(r'(\w+)\(',m[2])[1])]=(f,m[2],[(int(o,16),int(l)) for l,o in re.findall(r'Line (\d+), Address: \w+, Func Offset: (\w+)',m[3])])
base=S[sec][3]
rel=[]
for i in range(rs[5]//8):
  o,inf=u('II',rs[4]+8*i); y=Y[inf>>8]; rel.append((o if o>=base else o+base,inf&255,sn(st+y[0]) or 'section%d'%y[5],y[1]))
rel.sort()
K={2:'word',4:'call',5:'hi',6:'lo',7:'gprel'}
out=[]; ks=[r[0] for r in rel]
for a,sz,n,ty in mine:
  rr=rel[bisect.bisect_left(ks,a):bisect.bisect_left(ks,a+max(sz,1))]
  inf=lines.get((a,n)); 
  out.append(f"\n== {n} {a:x} size {sz} {'func' if ty==2 else 'data'} "+(f"{inf[0].name}: {inf[1]}" if inf else ''))
  for o,k,s,v in rr:
    if k==5: continue
    l=''
    if inf:
      L=[x[1] for x in inf[2] if x[0]<=o-a]; l=str(L[-1]) if L else '?'
    out.append(f"  {l:>5} +{o-a:x} {K.get(k,k)} {s}")
p=R/f'work/ps2/rel-{lev}.txt'; p.parent.mkdir(parents=True,exist_ok=True); p.write_text('\n'.join(out)); print(len(mine),len(rel),p)
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
