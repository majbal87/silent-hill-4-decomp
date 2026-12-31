"""Find functions that are missing from Ghidra's list: code between known functions that is neither padding nor a switch table.
Usage: python3 -I tools/missed.py     Writes work/pc/missed.tsv (address, size, how it is reached)."""
import sys,pathlib; sys.path.insert(0,str(pathlib.Path(__file__).resolve().parent)); from setup import need; need('work/sh4.exe','work/pc/functions.tsv')
import struct,csv,pathlib,re,bisect,collections,subprocess
R=pathlib.Path(__file__).resolve().parent.parent; b=(R/'work/sh4.exe').read_bytes(); T0,T1=0x401000,0x575000; code=b[512:512+T1-T0]
cov=bytearray(T1-T0); F=[(int(r['address'],16),int(r['size'])) for r in csv.DictReader(open(R/'work/pc/functions.tsv'),delimiter='\t',quoting=3) if int(r['address'],16)<T1]
for a,s in F: cov[a-T0:a-T0+s]=b'\1'*min(s,T1-a)
# 4-byte pointers into the code found anywhere in the file, and direct jumps and calls
ptr=collections.defaultdict(set)
for o in range(0,len(b)-3):
  v=struct.unpack_from('<I',b,o)[0]
  if T0<=v<T1: ptr[v].add('table' if o>=512+0x1b5294 else 'code')
for m in re.finditer(rb'[\xe8\xe9]',code):
  p=m.start()
  if p+5<=len(code):
    v=(T0+p+5+struct.unpack_from('<i',code,p+1)[0])&0xffffffff
    if T0<=v<T1: ptr[v].add('call' if code[p]==0xe8 else 'jump')
out=[]; i=0; n=len(cov)
while i<n:
  if cov[i]: i+=1; continue
  j=i
  while j<n and not cov[j]: j+=1
  k=i
  while k<j:
    while k<j and code[k] in(0x90,0xcc): k+=1
    # filler instructions the compiler pads with, before the next 16-byte line
    if k<j and (T0+k)%16 and (T0+k) not in ptr:
      nx=min(j,k+16-(T0+k)%16); seg=code[k:nx]
      if nx-k<16: k=nx; continue
    if k>=j: break
    e=k   # walk to the next padding run that ends on a 16-byte line
    while e<j and not (code[e] in(0x90,0xcc) and (code[e:e+16-(T0+e)%16].strip(b'\x90')==b'' or code[e:e+16-(T0+e)%16].strip(b'\xcc')==b'')): e+=1
    seg=code[k:e]; words=[struct.unpack_from('<I',seg,x)[0] for x in range(0,len(seg)-3,4)]
    table=len(words)>0 and sum(T0<=w<T1 for w in words)>=max(1,len(words)*.8)
    if not table and len(seg)>=2: out.append((T0+k,len(seg),'+'.join(sorted(ptr.get(T0+k,{'not seen'})))))
    k=e
  i=j
with open(R/'work/pc/missed.tsv','w') as f: f.write('address\tsize\treached\n'); [f.write(f'{a:08x}\t{s}\t{h}\n') for a,s,h in out]
sure=[x for x in out if x[2]!='not seen' and x[0]%16==0]; print('stretches of code outside every known function',len(out),sum(x[1] for x in out),'bytes; of these start on a 16-byte line and are pointed to:',len(sure),sum(x[1] for x in sure),'bytes'); print(collections.Counter(x[2] for x in out)); print(sorted(out,key=lambda t:-t[1])[:12]); print([x for x in out if x[0] in(0x426240,0x426280,0x4262c0,0x426a90,0x425700)])
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
