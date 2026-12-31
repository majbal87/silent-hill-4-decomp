"""Like vary, but prints each version's frame size and where it first stores to the stack: for functions that differ only in their stack slots."""
import re,sys
from vary import *
def frames(file,pc,V,pre=''):
  R=cmp.R; s=(R/file).read_text(); s=s.replace('// PC 0x00562550',pre+'// PC 0x00562550',1); i=s.index('// PC '+pc); j=s.find('\n// PC ',i+5)+1; f=s[i:j]; n=re.search(r'\n[^\n(]*?(\w+)\s*\(',f)[1]; d=R/f'work/try/vary-{__import__("os").getpid()}.c'
  _,G,_=cmp.game(int(pc,16)); show=lambda I:' '.join([x[2] for x in I if 'sub esp' in x[2]][:1]+[re.search(r'esp \+ (\w+)',x[2])[1] for x in I if re.match(r'mov dword ptr \[esp',x[2])][:6])
  print('game',show(G))
  for k,v in V.items():
    g=f
    for a,b in v:
      assert a in g,(k,a); g=g.replace(a,b)
    d.write_text(s[:i]+g+s[j:])
    try: F=cmp.ours(cmp.build(d))
    except SystemExit: print(k,'does not build'); continue
    A,B,G2,size,gs,sm=cmp.compare(F[n],int(pc,16)); print(k,show(F[n]),f'{size} {1.0 if A==B else sm.ratio():.3f}')
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
