"""dis.py from to ...: the game's instructions of ranges, names filled in (also functions the lists miss)"""
import sys,pathlib; sys.path.insert(0,str(pathlib.Path(__file__).resolve().parent.parent)); from setup import need; need('work/sh4.exe')
import sys,re,subprocess; R_=pathlib.Path(__file__).resolve().parents[2]; sys.path[:0]=[str(R_/'tools/read'),str(R_/'tools/events')]; import pc,struct
from rd import rd
def nm(v): k='%08x'%v; return pc.names.get(k) or pc.syms.get(k)
A=sys.argv[1:]
for x,y in zip(A[::2],A[1::2]):
  o=subprocess.run(['xcrun','llvm-objdump','-d','--no-show-raw-insn','--x86-asm-syntax=intel',f'--start-address=0x{x}',f'--stop-address=0x{y}',str(R_/'work/sh4.exe')],capture_output=True,text=True).stdout.split('\n')[6:]
  print('======',x)
  for l in o:
    m=re.match(r'\s*([0-9a-f]+):\s+(.*)',l)
    if not m: continue
    t=m[2].replace('\t',' ').replace('dword ptr ','').strip(); 
    if t in('nop',): 
        if last!='': print(); last=''
        continue
    n=''
    for h in re.findall(r'0x[0-9a-f]+',t):
        v=int(h,16)
        if v<0x400000: continue
        s=nm(v) if v<0x1400000 else None
        if s: n+=' '+s
        elif 0x5b7000<=v<0x5d4000: n+=' %.9g'%struct.unpack('<f',rd(v,4))[0]
        elif 0x30000000<v<0xd0000000 : n+=' %.9gf'%struct.unpack('<f',struct.pack('<I',v))[0]
        elif 0x13d80a0<=v<0x13d81e0: n+=' event_flag %d + bit'%((v-0x13d80a0)*8)
        elif 0xfd5a60<=v<0xfd5c00: n+=' gamew+%x'%(v-0xfd5a60)
    n=n; t=re.sub(r" <\.text\+0x[0-9a-f]*>","",t); print(m[1][-6:]+'  '+t+('   ;'+n if n else '')); last=t
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
