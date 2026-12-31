"""Which offsets does each prototype function read or write through its parameters and through the results of its calls?
The PS2 side of tools/ghidra/TracePointers.java, same columns: function, path, offset, bytes, r or w (f = float register).
Paths: 'i0' first whole-number or pointer parameter (the PS2 passes floats apart from them), 'r:address' the result of a call,
'i0.408' the pointer read at 0x408 of what i0 points to. The code is read straight down, without following jumps, so a path can now
and then be wrong; use it for majorities, not for single cases.
Usage: python3 -I tools/ps2_access.py      Writes work/typed/ps2-access.tsv."""
import sys,pathlib; sys.path.insert(0,str(pathlib.Path(__file__).resolve().parent)); from setup import need; need('original/ps2-e3-prototype/SLUS_208.73','work/ps2/functions.tsv')
import struct,csv,pathlib
R=pathlib.Path(__file__).resolve().parent.parent
b=(R/'original/ps2-e3-prototype/SLUS_208.73').read_bytes(); u=lambda f,o:struct.unpack_from('<'+f,b,o)
ph,pn=u('I',28)[0],u('H',44)[0]; seg=[u('8I',ph+32*i) for i in range(pn)]
def off(v):
  for t,o,va,_,fs,ms,_,_ in seg:
    if t==1 and va<=v<va+fs: return o+v-va
SZ={32:1,36:1,33:2,37:2,35:4,39:4,55:8,30:16,40:1,41:2,43:4,63:8,31:16,49:4,57:4,54:16,62:16}; LOAD={32,33,35,36,37,39,55,30,49,54}
n=0
with open(R/'work/typed/ps2-access.tsv','w') as w:
  for r in csv.DictReader(open(R/'work/ps2/functions.tsv'),delimiter='\t',quoting=3):
    a,s=int(r['address'],16),int(r['size']); o=off(a)
    if a>=0x1ed3f00 or o is None or s<=0: continue
    G={4+i:(f'i{i}',0) for i in range(8)}; ST={}; out=[]; call=None; n+=1
    for k in range(0,s,4):
      i=u('I',o+k)[0]; op=i>>26; rs,rt,rd,fn=i>>21&31,i>>16&31,i>>11&31,i&63; im=i&0xffff; sg=im-65536 if im>32767 else im; now=call; call=None
      if op==3: call=((a+k)&0xf0000000)|(i&0x3ffffff)<<2
      elif op==0 and fn==9: call=0
      elif op in SZ:
        if rs==29:
          if op in(35,55,30): G[rt]=ST.get(sg) if ST.get(sg) else None
          elif op in(43,63,31): ST[sg]=G.get(rt)
        else:
          p=G.get(rs)
          if p: out.append(f"{a:08x}\t{p[0]}\t{p[1]+sg:x}\t{SZ[op]}\t{'r' if op in LOAD else 'w'}{'f' if op in(49,57,54,62) else ''}")
          if op in LOAD and op not in(49,54): G[rt]=(f'{p[0]}.{p[1]+sg:x}',0) if p and op==35 and p[0].count('.')<2 else None
      elif op in(9,25): p=G.get(rs); G[rt]=(p[0],p[1]+sg) if p else None
      elif op in(8,10,11,12,13,14,15,24): G[rt]=None
      elif op==0 and fn in(0x21,0x2d,0x25,0x20): G[rd]=G.get(rs) if rt==0 else G.get(rt) if rs==0 else None
      elif op==0 and fn not in(8,10,11,0x18,0x19,0x1a,0x1b,0xc,0xd,0xf,0x11,0x13): G[rd]=None
      elif op==28: G[rd]=(G.get(rs) if rt==0 else G.get(rt) if rs==0 else None) if fn in(9,0x29) else None
      elif op==17 and rs==0 or op==18 and rs in(1,2): G[rt]=None
      if now is not None:   # the instruction after a call has run: forget what the call may change
        for q in [*range(1,16),24,25]: G[q]=None
        if now: G[2]=(f'r:{now:08x}',0)
    for l in dict.fromkeys(out): w.write(l+'\n')
print('functions read',n)
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
