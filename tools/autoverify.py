"""Build the C that automatch.py found once more and check it again, from nothing but the text files in work/auto/c.
Every byte must be the game's, the game's function must end where ours ends, and every call, data address, switch table and
constant must be the game's own (the rules are in tools/auto/game.py).
Usage: python3 -I tools/autoverify.py [--alone] [--flags "/O2 /GS"]      Writes work/auto/proven.tsv.
  --alone     start the compiler once per function, instead of giving it 40 files at a time (slower; must give the same answer)
  --selftest  also change one link at a time in a copy of the game's bytes: the check must notice every one"""
import sys,pathlib
R=pathlib.Path(__file__).resolve().parent.parent; sys.path.insert(0,str(R/'tools/auto'))
import argparse
from build import *
ap=argparse.ArgumentParser(); ap.add_argument('--alone',action='store_true'); ap.add_argument('--selftest',action='store_true'); ap.add_argument('--flags',default='/O2 /GS'); A=ap.parse_args()
names={r['address']:r['name'] for r in tsv(R/'work/named/functions.tsv')} if (R/'work/named/functions.tsv').exists() else {}
fs=sorted((R/'work/auto/c').iterdir()); it=[(p.stem,p.read_text(encoding='latin1'),p.suffix[1:]) for p in fs]
r=build(it,flags=tuple(A.flags.split()),size=1 if A.alone else 40); C=collections.Counter(); out=[]; caught=missed=0; ln=[]
for ad,_,_ in it:
  v,d,m,note=judge(r[ad],ad); q=same(r[ad],r[ad].funcs()['FUN_'+ad],int(ad,16)) if not isinstance(r[ad],str) else (0,0); n=len(q[4]) if len(q)>4 else 0
  out.append((ad,names.get(ad,'FUN_'+ad),m,n,v,note)); C[v]+=1
  if A.selftest and v=='proven':
    y=r[ad].funcs()['FUN_'+ad]
    for off,t,k in q[4]:
      for delta in(4,-4,0x100):
        g=bytearray(q[3]); struct.pack_into('<I',g,off,(u(g,'I',off)[0]+delta)&0xffffffff)
        if links(r[ad],y,int(ad,16),q[2],bytes(g),q[4]): caught+=1
        else: missed+=1; ln.append(f'{ad} {t[0]} {delta:+}')
with open(R/'work/auto/proven.tsv','w') as f: f.write('address\tname\tsize\tlinks\tresult\tnote\n'); [f.write('\t'.join(map(str,x))+'\n') for x in out]
P=[x for x in out if x[4]=='proven']; print(dict(C),'; proven bytes',sum(x[2] for x in P),'; with at least one link',sum(x[3]>0 for x in P)); sz=sorted(x[2] for x in P); print('sizes: middle',sz[len(sz)//2],', largest',sz[-5:])
if A.selftest: print('self-test:',caught,'wrong links noticed,',missed,'not noticed',ln[:20])
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
