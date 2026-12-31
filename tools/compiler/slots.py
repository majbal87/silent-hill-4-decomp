"""slots.py <start> <size>: the game's instructions with every [esp+x] turned into its place in the frame (pushes followed)."""
import sys
if __name__=='__main__' and len(sys.argv)<3: sys.exit(__doc__)
import sys,re,subprocess,pathlib
R=str(pathlib.Path(__file__).resolve().parent.parent.parent)
s=int(sys.argv[1],16); n=int(sys.argv[2])
t=subprocess.run(['xcrun','llvm-objdump','-d','--x86-asm-syntax=intel',f'--start-address={s}',f'--stop-address={s+n}',R+'/work/sh4.exe'],capture_output=True,text=True).stdout
sp=0; after_ret={}
out=[]
for l in t.split('\n'):
    m=re.match(r'\s+([0-9a-f]+): ((?:[0-9a-f]{2} )+)\s*(.*)',l)
    if not m: continue
    a=int(m[1],16); x=re.sub(r'\s+',' ',m[3].replace('dword ptr ','').replace('byte ptr ','b ').replace('word ptr ','w '))
    def fix(mm):
        off=int(mm[1],0) if mm[1] else 0
        return f'[S{off-sp:+#x}]' if True else mm[0]
    y=re.sub(r'\[esp(?: \+ (0x[0-9a-f]+|\d+))?\]',fix,x)
    out.append((a,sp,y))
    if x.startswith('push'): sp+=4
    elif x.startswith('pop'): sp-=4
    else:
        mm=re.match(r'add esp, (0x[0-9a-f]+|\d+)',x)
        if mm: sp-=int(mm[1],0)
        mm=re.match(r'sub esp, (0x[0-9a-f]+|\d+)',x)
        if mm: sp+=int(mm[1],0)
for a,sp,y in out: print(f'{a-s:5x} {sp:4x}  {y}')
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
