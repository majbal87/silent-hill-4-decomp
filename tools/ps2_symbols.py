"""List the functions, and the source file of each, from the PS2 E3 prototype's debug data (DWARF 1).
Usage: python3 -I ps2_symbols.py <SLUS_208.73> <out.tsv>"""
import sys
if __name__=='__main__' and len(sys.argv)<3: sys.exit(__doc__)
import struct,sys,collections
b=open(sys.argv[1],'rb').read(); u=lambda f,o:struct.unpack_from('<'+f,b,o)
sho=u('I',32)[0]; n,sx=u('HH',48); S=[u('10I',sho+40*i) for i in range(n)]
cs=lambda o:b[o:b.index(b'\0',o)].decode('latin1')
sec={cs(S[sx][4]+x[0]):x for x in S}
o,end=sec['.debug'][4],0; end=o+sec['.debug'][5]
cu='?'; R=[]; prod=collections.Counter(); units=collections.Counter(); lang=collections.Counter()
while o<end:
  L=u('I',o)[0]
  if L<8: o+=max(L,4); continue
  tag=u('H',o+4)[0]; p=o+6; A={}
  while p<o+L:
    a=u('H',p)[0]; p+=2; f=a&15
    if f in(1,2,6): v=u('I',p)[0]; p+=4
    elif f==5: v=u('H',p)[0]; p+=2
    elif f==7: v=None; p+=8
    elif f==3: v=None; p+=2+u('H',p)[0]
    elif f==4: v=None; p+=4+u('I',p)[0]
    elif f==8: v=cs(p); p=b.index(b'\0',p)+1
    else: break
    A[a>>4]=v
  if tag==0x11: cu=A.get(3,'?'); prod[A.get(0x25)]+=1; units[cu]+=1; lang[A.get(0x13)]+=1
  if tag in(6,0x14) and A.get(0x11) is not None: R.append((A['\x11'] if 0 else A[0x11],A.get(0x12,0),A.get(3,'?'),cu,'global' if tag==6 else 'static'))
  o+=L
R=sorted(set(R))
with open(sys.argv[2],'w') as w:
  w.write('address\tsize\tname\tfile\tscope\n')
  for a,e,nm,f,s in R: w.write(f'{a:#x}\t{e-a}\t{nm}\t{f}\t{s}\n')
print('functions with a source file',len(R),'bytes',sum(r[1]-r[0] for r in R)); print('units',len(units),'compiler',prod.most_common(4),'language',lang)
d=collections.Counter()
for r in R: d['/'.join(r[3].replace('\\','/').split('/')[:-1])]+=1
print(d.most_common(40))
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
