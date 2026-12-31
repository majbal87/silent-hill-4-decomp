"""ps2_asm.py name|hexaddr [size]: disassemble a prototype function with llvm"""
import sys
if __name__=='__main__' and len(sys.argv)<2: sys.exit(__doc__)
import sys,pathlib; sys.path.insert(0,str(pathlib.Path(__file__).resolve().parent)); from setup import need,llvm_mc; need('original/ps2-e3-prototype/SLUS_208.73','work/ps2/elf-symbols.txt')
import os; ROOT=os.path.dirname(os.path.dirname(os.path.abspath(__file__)))+'/'
import sys,csv,subprocess,re
R=ROOT; b=open(R+'original/ps2-e3-prototype/SLUS_208.73','rb').read()
sym={}
for l in open(ROOT+'work/ps2/elf-symbols.txt'):
  a,k,z,m=l.rstrip('\n').split(' ',3)
  if not m.startswith('.') and 'gcc2' not in m and '__gnu' not in m: sym.setdefault(int(a,16),(m,int(z)))
q=sys.argv[1]
a,z=next(((a,z) for a,(m,z) in sym.items() if m==q),(None,0))
if a is None: a=int(q,16); z=int(sys.argv[2],0)
c=b[a-0x100000+0x200:a-0x100000+0x200+z]
s=' '.join('0x%02x'%x for x in c)
o=subprocess.run([llvm_mc(),'--disassemble','--triple=mipsel-unknown-elf','-mcpu=mips3','-mattr=+fp64'],input='\n'.join(' '.join('0x%02x'%x for x in c[i:i+4]) for i in range(0,len(c),4)),capture_output=True,text=True)
import struct
# decode one by one for robustness
L=o.stdout.split('\n'); 
bad={int(m) for m in re.findall(r'<stdin>:(\d+):',o.stderr)}
it=iter([l.strip() for l in L if l.strip() and not l.strip().startswith('.')])
for i in range(0,len(c),4):
  n=i//4+1; w=struct.unpack_from('<I',c,i)[0]
  t='.word %08x'%w if n in bad else next(it,'?')
  if w>>26 in(2,3): t=('j ' if w>>26==2 else 'jal ')+sym.get((w&0x3ffffff)<<2,(hex((w&0x3ffffff)<<2),0))[0]
  elif w>>26 in(4,5,6,7,20,21,22,23,1,17) and re.match(r'b',t): 
    d=(w&0xffff)-(0x10000 if w&0x8000 else 0); t=re.sub(r'-?\d+$','+%x'%(i+4+d*4),t)
  print('%4x %s'%(i,t.replace('\t',' ')))
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
