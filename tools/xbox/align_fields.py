"""The alignment study: where does the Xbox program have the fields of a global structure? For every reference to the variable in the files'
functions it prints our offset into it and the offset the Xbox program has at the same instruction (only functions whose other bytes are equal).
Usage, from the project's folder: python3 -I tools/xbox/align_fields.py <trial of align_trial.py> <variable> <its Xbox address> <its size> <file in the tree> ...
  for example: python3 -I tools/xbox/align_fields.py s_bone playerw 0xcb4fe0 0x440 src/sh4/game/player/player.c
docs/xbox/alignment.md shows what it gave for the player's work structure."""
import sys,os,re,struct,subprocess,pathlib,collections
R=pathlib.Path('.').resolve(); sys.path.insert(0,'tools/xbox'); sys.path.insert(0,'tools/link')
from xbe import Xbe
from coff import Obj
X=Xbe(); name,var,base,size=sys.argv[1],sys.argv[2],int(sys.argv[3],16),int(sys.argv[4],16); T=R/f'work/xbox/align-trial-{name}'
W=R/'toolchain/wibo/wibo'; CL=next(p for p in (R/'toolchain/msvc7.1/Bin').iterdir() if p.name.lower()=='cl.exe')
pairs=collections.Counter(); who=collections.defaultdict(set)
for f in sys.argv[5:]:
    c=T/f; o=R/'build/xbox/fields'/(c.stem+'.obj'); o.parent.mkdir(parents=True,exist_ok=True)
    p=subprocess.run([W,CL,'/nologo','/c','/O2','/arch:SSE','/I'+str((T/'include').relative_to(R)),'/Itoolchain/msvc7.1/Include','/Itoolchain/msvc7.0/Include',f'/Fo{o.relative_to(R)}',str(c.relative_to(R))],cwd=R,capture_output=True,text=True,errors='replace')
    if not o.exists(): print('BUILD FAILED',f,p.stdout[-300:]); continue
    ob=Obj(o); t=c.read_text(errors='replace')
    place={m[2]:int(m[1],16) for m in re.finditer(r'//\s*XBOX (0x[0-9a-fA-F]+)[^\n]*\n[^\n(]*?([\w:~]+)\s*\(',t)}
    for s in ob.sections:
        if not s.data or not s.name.startswith('.text'): continue
        fs=sorted((y.value,y.name) for y in ob.symbols if y and y.sec==s.num and y.type==0x20)
        for i,(v,n) in enumerate(fs):
            fn=n.lstrip('_').split('@')[0]; a=place.get(fn)
            if a is None: continue
            end=fs[i+1][0] if i+1<len(fs) else s.size; code=s.data[v:end]; g=X.rd(a,len(code)); rel=[r for r in s.relocs if v<=r[0]<end]
            mask=set()
            for r in rel: mask|=set(range(r[0]-v,r[0]-v+4))
            if any(code[k]!=g[k] for k in range(len(code)) if k not in mask and not (k==len(code)-1)): continue
            for r in rel:
                sym=ob.symbols[r[1]]
                if sym.name.lstrip('_')==var and r[2]==6:
                    off=struct.unpack_from('<i',code,r[0]-v)[0]; xo=struct.unpack_from('<I',g,r[0]-v)[0]-base
                    if 0<=xo<size+0x100: pairs[(off,xo)]+=1; who[(off,xo)].add(fn)
for (off,xo),n in sorted(pairs.items()): print(f'ours +{off:#05x}  xbox +{xo:#05x}  diff {xo-off:+d}  x{n}  {" ".join(sorted(who[(off,xo)]))[:90]}')
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
