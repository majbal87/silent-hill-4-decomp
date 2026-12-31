"""objtab.py addr...: where the object tables name these functions, with the entry's other functions and the scene. entries: word id|n<<16, data"""
import sys,pathlib; sys.path.insert(0,str(pathlib.Path(__file__).resolve().parent.parent)); from setup import need; need('work/sh4.exe')
import sys,struct; sys.path.insert(0,str(pathlib.Path(__file__).resolve().parents[1]/'read')); import pc
from rd import rd
exe=(pathlib.Path(__file__).resolve().parents[2]/'work/sh4.exe').read_bytes(); u=lambda a:struct.unpack('<I',rd(a,4))[0]
nm=lambda v: pc.names.get('%08x'%v) or '%x'%v
for w in sys.argv[1:]:
    b=struct.pack('<I',int(w,16)); i=exe.find(b,0x1d2a00); k=0
    while i>=0 and k<6:
        a=0x5d5000+i-0x1d2a00; out=[]
        for j in range(-10,14):
            v=u(a+4*j); 
            if 0x401000<=v<0x5b7000: out.append('%d:%s'%(u(a+4*j-4)&0xffff,nm(v)))
        print(w,nm(int(w,16)),'%x'%a,out); k+=1; i=exe.find(b,i+1)
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
