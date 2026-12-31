"""frame_places.py file.c func [-s]: differences with stack places neutral; -s: also a table of which of our places stands for which of the game's"""
import sys
if __name__=='__main__' and len(sys.argv)<3: sys.exit(__doc__)
import sys,re,pathlib,io,contextlib,difflib,collections
sys.path[:0]=['tools']
import cmpfn as cmp
f=pathlib.Path(sys.argv[1]).resolve(); s=f.read_text(); fn=sys.argv[2]; pc=int(re.search(r'// PC(?:-EDITED)? (0x[0-9a-fA-F]+)[^\n]*\n[^\n(]*?\b'+fn+r'\s*\(',s)[1],16)
with contextlib.redirect_stdout(io.StringIO()): F=cmp.ours(cmp.build(f))
A,B,G,size,gs,sm=cmp.compare(F[fn],pc)
def n(L):
    o=[]
    for t in L:
        t=re.sub(r'\[(e[sb]p)( \+ [a-z0-9*]+)? [+-] 0x[0-9a-f]+\]',r'[\1\2 S]',t); t=re.sub(r'\[esp\]','[esp S]',t); t=re.sub(r'^(j\w+) \+[-0-9a-f]+',r'\1',t); t=re.sub(r'\[?ADDR\]?','G',t); o.append(t)
    return o
a,b=n(A),n(B); m=difflib.SequenceMatcher(None,a,b,autojunk=False); print(fn,'ours',size,'game',gs,'ratio %.3f'%m.ratio())
T=collections.Counter()
for t,i,j,k,l in m.get_opcodes():
    if t=='equal':
        for x,y in zip(A[i:j],B[k:l]):
            p=re.findall(r'\[e[sb]p[^\]]*\]',x); q=re.findall(r'\[e[sb]p[^\]]*\]',y)
            for u,v in zip(p,q): T[(u,v)]+=1
        continue
    print(f'--{i}/{k}')
    for z in range(max(j-i,l-k)): print('  %-46s| %s'%(A[i+z] if i+z<j else '',B[k+z] if k+z<l else ''))
if len(sys.argv)>3:
    for (u,v),c in sorted(T.items(),key=lambda q:q[0][1]): print(u,'->',v,c) if u!=v else 0
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
