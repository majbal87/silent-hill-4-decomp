"""Describe a Windows program file: sections, compiler record (Rich header), imports, debug path, packing signs.
Usage: python3 -I pe_info.py <file.exe>"""
import sys
if __name__=='__main__' and len(sys.argv)<2: sys.exit(__doc__)
import struct,sys,math,collections,datetime,hashlib,re
b=open(sys.argv[1],'rb').read(); u=lambda f,o:struct.unpack_from('<'+f,b,o)
print('size',len(b),'sha1',hashlib.sha1(b).hexdigest(),'\nsha256',hashlib.sha256(b).hexdigest())
pe=u('I',60)[0]; mach,n,ts,_,_,opt,ch=u('HHIIIHH',pe+4); o=pe+24
print('machine',hex(mach),'built',datetime.datetime.fromtimestamp(ts,datetime.timezone.utc),'linker',b[o+2],b[o+3])
ep,base=u('I',o+16)[0],u('I',o+28)[0]; print('entry',hex(base+ep),'base',hex(base))
sec=[]
for i in range(n):
  q=o+opt+40*i; nm=b[q:q+8].rstrip(b'\0').decode('latin1'); vs,va,rs,ro=u('4I',q+8); d=b[ro:ro+rs]
  c=collections.Counter(d); e=-sum(v/len(d)*math.log2(v/len(d)) for v in c.values()) if d else 0
  sec.append((va,max(vs,rs),ro,rs)); print(f'section {nm:8} addr {base+va:#x} vsize {vs:#x} raw {rs:#x} entropy {e:.2f} flags {u("I",q+36)[0]:#x}')
def off(r):
  for va,s,ro,rs in sec:
    if va<=r<va+s: return ro+r-va
cs=lambda x:b[x:b.index(b'\0',x)].decode('latin1')
r=b.find(b'Rich',0,pe)
if r>0:
  k=u('I',r+4)[0]; x=r-4; it=[]
  while u('I',x)[0]^k!=0x536e6144: it.append(u('I',x)[0]^k); x-=4
  it=it[::-1][3:]
  for a,c in zip(it[::2],it[1::2]): print('rich product',a>>16,'build',a&65535,'count',c)
else: print('no Rich header')
dd=[u('II',o+96+8*i) for i in range(16)]; print('dirs',{i:(hex(a),s) for i,(a,s) in enumerate(dd) if a})
p=off(dd[1][0])
while u('I',p+12)[0]:
  t=off(u('I',p)[0] or u('I',p+16)[0]); f=[]
  while u('I',t)[0]:
    v=u('I',t)[0]; f.append('#%d'%(v&65535) if v>>31 else cs(off(v)+2)); t+=4
  print('import',cs(off(u('I',p+12)[0])),len(f),f[:6]); p+=20
if dd[6][0]:
  q=off(dd[6][0]); print('debug',[u('IIHHIIII',q+28*i) for i in range(dd[6][1]//28)])
print('strings',[m.group().decode()[:150] for m in re.finditer(rb'[ -~]*(?:\.pdb|\.cpp|\.c\b|Visual C|SecuROM|SafeDisc|StarForce|BoG_)[ -~]*',b)][:60])
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
