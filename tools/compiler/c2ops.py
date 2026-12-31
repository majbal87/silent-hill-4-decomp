"""c2ops.py: the names of the compiler's own instructions with their time and unit, read from C2.DLL. As a module: names."""
import re,struct,sys,pathlib
sys.path.insert(0,str(pathlib.Path(__file__).resolve().parent))
from c2tab import *
def s_at(v):
    if not (0x1084c000<=v<0x10897000): return None
    o=off(v); e=b.index(b'\0',o); t=b[o:e]
    if 0<len(t)<24 and all(32<=c<127 for c in t): return t.decode()
    return None
# find the table start by walking back from the movzx entry
ref=0x1085e068
a=ref
while s_at(rd(a-4,'I')[0]) is not None: a-=4
start=a
names=[]
while True:
    s=s_at(rd(a,'I')[0])
    if s is None: break
    names.append(s); a+=4
if __name__=='__main__':
    print('table',hex(start),'entries',len(names))
    T=0x108537a0
    for i,n in enumerate(names):
        lat,dur,unit=rd(T+i*12,'iii')
        print(f'{i:#5x} {n:12} lat={lat} dur={dur} unit={unit&0xff} raw={unit:#x}')
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
