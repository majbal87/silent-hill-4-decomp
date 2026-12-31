"""The prototype's instructions for a function, with the words of the vector unit (COP2) decoded.
Usage: python3 -I tools/ps2_cop2.py <function>"""
import sys
if __name__=='__main__' and len(sys.argv)<2: sys.exit(__doc__)
import sys,re,subprocess,pathlib; R=pathlib.Path(__file__).resolve().parent.parent; sys.path.insert(0,str(R/'tools'))
import ps2_vu as vu
out=subprocess.run([sys.executable,'-I','tools/ps2_asm.py',sys.argv[1]],cwd=R,stdout=subprocess.PIPE,text=True).stdout
for l in out.split('\n'):
    m=re.search(r'\.word ([0-9a-f]{8})',l)
    if m:
        w=int(m[1],16)
        if w>>26==0x12 and w>>25&1: print(l.rstrip(),'   ',vu.upper(w)[0] if (w&63)<0x30 or (w&63)>=0x3c and (w>>6&31)<12 else vu.lower((w&0x1ffffff)|0x80000000,0))
        else: print(l.rstrip())
    elif l.strip(): print(l.rstrip())
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
