"""mv(file, func, {name: [change, ...]}): writes each version of the file to work/try/mv-<process>.c and prints what match.py says about func.
A change is (old, new), replaced inside that function only, or a word pair ('=old', 'new'): the local variable old gets the name new."""
import subprocess,re
R=str(__import__('pathlib').Path(__file__).resolve().parent.parent)+'/'; MV=f'work/try/mv-{__import__("os").getpid()}.c'; __import__('pathlib').Path(R+'work/try').mkdir(parents=True,exist_ok=True)
def mv(p,func,V,quiet=False):
    s=open(R+p).read()
    m=[x for x in re.finditer(r'// PC [^\n]*\n[^\n(]*?\b(\w+)\s*\(',s) if x[1]==func][0]
    b=m.start(); e=s.index('\n}\n',b)+3; res=[]
    for n,v in V.items():
        g,pre=s[b:e],s[:b]
        for x in v:
            o,w=x
            if o[0]=='=' and o[1:].isidentifier(): g=re.sub(r'(?<!\.)(?<!->)\b%s\b'%o[1:],w,g)
            elif o in g: g=g.replace(o,w,1)
            else: assert o in pre,(n,o); pre=pre.replace(o,w,1)
        open(R+MV,'w').write(pre+g+s[e:])
        r=subprocess.run(['python3','-I','tools/match.py',MV],cwd=R,capture_output=True,text=True).stdout
        l=[x for x in r.split('\n') if ' '+func+' ' in x]
        if not l: l=[r[-300:]]
        l=re.sub(r' 0x\w+ \w+','',l[0]); res.append((n,l))
        if not quiet or l.startswith('MATCH'): print(n,'|',l[:110])
    return res
def show(p,func,v,a=14,b=45):
    """the differing instructions of one version"""
    mv(p,func,{'shown':v},True)
    print('\n'.join(x[:100] for x in subprocess.run(['python3','-I','tools/sbs.py','-a',MV,func],cwd=R,capture_output=True,text=True).stdout.split('\n')[a:b]))
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
