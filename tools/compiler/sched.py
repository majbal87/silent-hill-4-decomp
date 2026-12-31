"""sched.py: compile snippets of a test function and print the instruction order between two calls, compactly.
usage (from python): run(name, source) -> prints the mnemonics of function f"""
import subprocess,pathlib,re,os,sys
R=pathlib.Path(__file__).resolve().parent.parent.parent; D=R/'work/try'; D.mkdir(parents=True,exist_ok=True)
CL=next(p for p in (R/'toolchain/msvc7.0/Bin').iterdir() if p.name.lower()=='cl.exe')
def build(src,name='s',flags=()):
    c=D/f'{name}.c'; o=D/f'{name}.obj'; c.write_text(src); o.unlink(missing_ok=True)
    p=subprocess.run([R/'toolchain/wibo/wibo',CL,'/nologo','/c','/O2','/GS',*flags,'/Iinclude','/Itoolchain/msvc7.0/Include',f'/Fo{o.relative_to(R)}',str(c.relative_to(R))],cwd=R,capture_output=True,text=True,errors='replace')
    if not o.exists(): print(p.stdout+p.stderr); return None
    return o
def dis(o,fn='f'):
    t=subprocess.run(['xcrun','llvm-objdump','-d','-r','--x86-asm-syntax=intel',str(o)],capture_output=True,text=True).stdout
    out=[];on=False
    for l in t.split('\n'):
        m=re.match(r'[0-9a-f]+ <(.*)>:',l)
        if m: on=(m[1]=='_'+fn); continue
        m=re.match(r'\s+([0-9a-f]+): ((?:[0-9a-f]{2} )+)\s*(.*)',l)
        if m and on: out.append(re.sub(r'\s+',' ',m[3].replace('dword ptr ','').replace('byte ptr ','b ')))
        m=re.match(r'\s+[0-9a-f]+:\s+IMAGE_REL\S*\s+(\S+)',l)
        if m and on and out: out[-1]+=' <'+m[1]+'>'
    return out
def run(name,src,fn='f',a=None,b=None,flags=()):
    o=build(src,flags=flags)
    if not o: return
    L=dis(o,fn)
    if a is not None:
        i=next((k for k,x in enumerate(L) if a in x),0); j=next((k for k,x in enumerate(L) if k>i and b in x),len(L)-1); L=L[i:j+1]
    print(f'{name}: '+'; '.join(L))
    return L
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
