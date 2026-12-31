"""ps2_lines.py name|0xaddr ...: PS2 disassembly with the developers' line numbers"""
import sys
if __name__=='__main__' and len(sys.argv)<2: sys.exit(__doc__)
import sys,pathlib; sys.path.insert(0,str(pathlib.Path(__file__).resolve().parent)); from setup import need; need('original/ps2-e3-prototype/SLUS_208.73','original/ps2-e3-prototype/dwarf2cpp')
import sys,re,subprocess,pathlib; sys.path.insert(0,str(pathlib.Path(__file__).resolve().parent))
from ps2_read import *
R_=pathlib.Path(R)
for w in sys.argv[1:]:
  a=int(w,16) if w.startswith('0x') else byn[w][0]; sz=sym[a][1]
  L={}
  for f in (R_/'original/ps2-e3-prototype/dwarf2cpp/E3').rglob('*.c'):
    t=f.read_text(errors='replace'); m=re.search(r'// Start address: 0x%x\n(.*?\n}\n)'%a,t,re.S)
    if m:
      for l,x in re.findall(r'// Line (\d+), Address: (0x\w+)',m[1]): L.setdefault(int(x,16),[]).append(l)
      print(f.name, m[1][:m[1].find('// Line')]); break
  from ps2_dis import dis
  hi={}
  for x in range(a,a+sz,4):
    i=rd(x); s=dis(i,x,nm); op=i>>26; rs,rt=(i>>21)&31,(i>>16)&31; im=(i&0xffff)-((i&0x8000)<<1)
    if op==15: hi[rt]=(i&0xffff)<<16
    elif rs in hi and op in(9,32,33,35,36,37,40,41,43,49,57,30,31,55,63):
      T=(hi[rs]+im)&0xffffffff; k=nm(T)
      if not k.startswith('0x'): s+='   ; '+k
      if op==9: 
        if rt==rs: hi.pop(rs)
    s=re.sub(r'0x([0-9a-f]{6,})$',lambda m:'+%x'%(int(m[1],16)-a) if 0<=int(m[1],16)-a<=sz else m[0],s)
    print(f"{','.join(L.get(x,[])):>8} {x-a:4x} {s}")
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
