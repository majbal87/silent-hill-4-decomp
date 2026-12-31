"""Same as ExportRefs, for the PS2 prototype: each function's calls and data addresses in code order (R5900 code read directly).
Usage: python3 -I ps2_refs.py <SLUS_208.73> <functions.tsv> <out.tsv>   (levels' functions are skipped: their code is not in the file)"""
import sys
if __name__=='__main__' and len(sys.argv)<4: sys.exit(__doc__)
import struct,sys,csv
b=open(sys.argv[1],'rb').read(); u=lambda f,o:struct.unpack_from('<'+f,b,o)
ph,pn=u('I',28)[0],u('H',44)[0]; seg=[u('8I',ph+32*i) for i in range(pn)]
def off(v):
  for t,o,va,_,fs,ms,_,_ in seg:
    if t==1 and va<=v<va+fs: return o+v-va
F=[r for r in csv.DictReader(open(sys.argv[2]),delimiter='\t',quoting=3)]
n=0; bad=0
with open(sys.argv[3],'w') as w:
  for r in F:
    a,s=int(r['address'],16),int(r['size']); o=off(a)
    if a>=0x1ed3f00 or o is None or s<=0: bad+=1; continue
    hi={}; out=[]
    for k in range(0,s,4):
      i=u('I',o+k)[0]; op=i>>26; rs,rt=i>>21&31,i>>16&31; im=i&0xffff; sg=im-65536 if im>32767 else im
      if op in(3,2):
        t=((a+k)&0xf0000000)|(i&0x3ffffff)<<2
        if op==3 or not a<=t<a+s: out.append(f'c:{t:08x}')
      elif op==15: hi[rt]=im<<16; out.append(f'h:{im<<16:08x}')
      elif op in(9,25) and rs in hi: out.append(f'd:{(hi[rs]+sg)&0xffffffff:08x}'); 
      elif op==13 and rs in hi: out.append(f'n:{hi[rs]|im:x}')
      elif op in(32,33,35,36,37,40,41,43,49,55,57,63) and rs in hi: out.append(f'd:{(hi[rs]+sg)&0xffffffff:08x}')
      elif op in(32,33,35,36,37,40,41,43,49,55,57,63) and rs not in(28,29): out.append(f'o:{im:x}')   # offset inside a data structure
      elif op in(9,13) and rs==0: out.append(f'n:{sg&0xffffffff:x}')
    w.write(f'{a:08x}\t'+'\t'.join(out)+f'\tI:{s//4}\n'); n+=1
print('functions read',n,'skipped (level code or empty)',bad)
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
