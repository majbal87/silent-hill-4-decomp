"""model3.py [seed] [count]: the packing rule of model2.py against random layouts."""
import sys,random,pathlib; sys.path.insert(0,str(pathlib.Path(__file__).resolve().parent))
from model2 import sim
from pack import gen,places
random.seed(int(sys.argv[1]) if len(sys.argv)>1 else 1); N=int(sys.argv[2]) if len(sys.argv)>2 else 40
ok=0; bad=[]
for t in range(N):
    nv=random.randint(3,9); names=[f'v{i}' for i in range(nv)]
    ev=[]; alive=[]; pending=names[:]; random.shuffle(pending)
    while pending or alive:
        r=random.random()
        if pending and (not alive or r<0.4):
            x=pending.pop(); ev.append('D '+x); alive.append(x)
        else:
            x=random.choice(alive); ev.append('U '+x)
            if random.random()<0.5: alive.remove(x)
            elif random.random()<0.15: alive.remove(x); pending.insert(0,x)   # set again later
    # every variable needs a use after its last def
    last={}
    for i,e in enumerate(ev): last[e.split()[1]]=e.split()[0]
    for x,k in last.items():
        if k=='D': ev.append('U '+x)
    decl=[]
    for e in ev:
        x=e.split()[1]
        if x not in decl: decl.append(x)
    src,order=gen(ev,decl); r=places(src,order)
    if not r: continue
    P,A=r; got={}
    # a variable defined twice: take its first place
    for x,o in P.items(): got.setdefault(o,set()).add(x)
    got={frozenset(v):o for o,v in got.items()}
    m=sim(ev)
    if m==got: ok+=1
    else: bad.append(('|'.join(ev),got,m))
print(ok,'of',N)
for b in bad[:6]: print(b)
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
