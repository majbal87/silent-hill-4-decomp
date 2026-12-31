"""float_order.py file.c func n marker... : puts 0..n dead floats before each marker text (one marker at a time) and prints the differing bytes; a 0 shows how far the count of temporaries is off"""
import sys
if __name__=='__main__' and len(sys.argv)<5: sys.exit(__doc__)
import sys,re,subprocess,pathlib
R=pathlib.Path(__file__).resolve().parent.parent; f=R/sys.argv[1]; fn=sys.argv[2]; N=int(sys.argv[3]); marks=sys.argv[4:]; src=f.read_text()
import os; W=R/f'work/try/ph-{os.getpid()}'; W.mkdir(parents=True,exist_ok=True)
for b in W.glob('*'): b.unlink()
sys.argv=['v',str(f),fn]; t=(R/'tools/variants.py').read_text(); t=t[:t.index("src=pathlib.Path(sys.argv[1])")].replace('work/try/vt-','work/try/ph-').replace('__file__',repr(str(R/'tools/variants.py'))); exec(t)
i=[m.start() for m in re.finditer(r'\n[\w ]*[\w\*] \**'+fn+r'\([^;{]*\)\s*\{',src)][-1]
A=int(re.search(r'//\s*PC(?:-EDITED)? (0x[0-9a-fA-F]+)[^\n]*\n[^\n(]*?\b'+fn+r'\s*\(',src)[1],16); CL='toolchain/msvc7.0/Bin/'+next(p.name for p in (R/'toolchain/msvc7.0/Bin').iterdir() if p.name.lower()=='cl.exe')
for k,m in enumerate(marks):
  p=src.index(m,i); fl=[]
  for n in range(N+1):
    g=W/f'p{k}_{n}.c'; g.write_text(src[:p]+''.join('{ float d_ = 1.0f; } ' for _ in range(n))+src[p:]); fl.append(g)
  for q in range(0,len(fl),30): subprocess.run(['nice','-n','10','toolchain/wibo/wibo',CL,'/nologo','/c','/O2','/GS','/Iinclude','/I'+str(f.parent.relative_to(R)),'/Itoolchain/msvc7.0/Include',f'/Fo{W.relative_to(R)}/',*[str(g.relative_to(R)) for g in fl[q:q+30]]],cwd=R,capture_output=True)
  o=[]
  for g in fl:
    c,rel=func(g.with_suffix('.obj'),fn); mk={z for r in rel for z in range(r,r+4)}; q=rd(A,len(c)); o.append(sum(1 for z in range(len(c)) if z not in mk and c[z]!=q[z]))
  print(repr(m[:50]),*[f'{n}:{d}' if d<=min(o)+1 else d for n,d in enumerate(o)])
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
