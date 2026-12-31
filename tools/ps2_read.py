import sys,pathlib; sys.path.insert(0,str(pathlib.Path(__file__).resolve().parent)); from setup import need; need('original/ps2-e3-prototype/SLUS_208.73')
import struct,sys,csv,bisect
R=str(__import__('pathlib').Path(__file__).resolve().parent.parent)+'/'
b=open(R+'original/ps2-e3-prototype/SLUS_208.73','rb').read()
ph,sh=struct.unpack_from('<II',b,28); n=struct.unpack_from('<H',b,44)[0]
P=[struct.unpack_from('<8I',b,ph+32*i) for i in range(n)]
sn=struct.unpack_from('<H',b,48)[0]; SH=[struct.unpack_from('<10I',b,sh+40*i) for i in range(sn)]
sym={}
for s in SH:
  if s[1]==2:
    st=SH[s[6]]
    for i in range(s[5]//16):
      nm,v,sz,inf,oth,shn=struct.unpack_from('<IIIBBH',b,s[4]+16*i)
      if inf&15 in(1,2) : sym.setdefault(v,(b[st[4]+nm:b.index(b'\0',st[4]+nm)].decode('latin1'),sz))
byn={v[0]:(k,v[1]) for k,v in sym.items()}; ks=sorted(sym)
def rd(a):
  for p in P:
    if p[2]<=a<p[2]+p[4]: return struct.unpack_from('<I',b,p[1]+a-p[2])[0]
def nm(a):
  i=bisect.bisect_right(ks,a)-1; k=ks[i]; return sym[k][0]+(f'+{a-k:#x}' if a!=k else '') if a-k<=max(sym[k][1],1) else hex(a)
if __name__=='__main__':
 for w in sys.argv[1:]:
  a=int(w,16) if w.startswith("0x") else byn[w][0]; sz=sym[a][1]; print('==',nm(a),hex(a),sz); hi={}
  for x in range(a,a+sz,4):
    i=rd(x); op=i>>26; rs,rt=(i>>21)&31,(i>>16)&31; im=(i&0xffff)-((i&0x8000)<<1)
    if op==3 or op==2: print(f' {x-a:4x}','jal' if op==3 else 'j',nm((i&0x3ffffff)<<2))
    elif op==15: hi[rt]=(i&0xffff)<<16
    elif rs in hi and op in(9,32,33,35,36,37,40,41,43,49,57,30,31,55,63): 
      t=(hi[rs]+im)&0xffffffff; print(f' {x-a:4x}',{9:'addr',43:'sw',35:'lw',49:'lwc1',57:'swc1'}.get(op,f'op{op}'),nm(t),hex(t))
      if op==9 and rt==rs: hi.pop(rs)
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
