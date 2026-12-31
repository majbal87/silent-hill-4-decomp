"""dump.py from to: the game's data; event lines on one line, message programs on one line, the rest word by word"""
import sys,pathlib; sys.path.insert(0,str(pathlib.Path(__file__).resolve().parent.parent)); from setup import need; need('work/sh4.exe')
import sys,struct; sys.path.insert(0,str(pathlib.Path(__file__).resolve().parent)); from gen import *
def isdrv(a):
    f=[u(a+4*i) for i in range(1,7)]
    return u(a)<5000 and any(f[:5]) and all(x==0 or 0x401000<=x<0x5b7000 for x in f[:5]) and (f[5]==0 or 0x5d5000<=f[5]<0x6a8000)
if __name__=='__main__':
    a=int(sys.argv[1],16); end=int(sys.argv[2],16)
    n1=lambda v:(name(v) or '%x'%v) if v else '.'
    while a<end:
        if u(a)==0xffff0401:
            t,e=msg('m_%x'%a,a); print('%x MSG[%d] %s'%(a,(e-a)//4,t.split('= ',1)[1].replace('\n',' '))); a=e
        elif isdrv(a) and not (u(a)==0 and isdrv(a+4) and u(a+4)): print('%x DRV %d | %s | %s'%(a,u(a),' '.join(n1(u(a+4*i)) for i in range(1,7)),' '.join(n1(u(a+4*i)) for i in range(7,11)))); a+=44
        else:
            v=u(a); f=struct.unpack('<f',rd(a,4))[0]; print('%x   %08x %s %s'%(a,v,'%.9g'%f if 1e-4<abs(f)<1e7 else '',name(v) or '' if v else '')); a+=4
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
