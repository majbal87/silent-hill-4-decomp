"""model2.py: the packing rule found by experiment, checked against every layout measured (python3 -I tools/compiler/model2.py).
A variable: refs = number of D and U events; alive = the stretches from each D to the last U before the next D.
Order: most refs first, then earliest last use. Each takes the newest place none of whose variables is alive together with it."""
import sys,pathlib; sys.path.insert(0,str(pathlib.Path(__file__).resolve().parent))
import model
def segs(ev):
    S={}; R={}
    for i,e in enumerate(ev):
        k,x=e.split()
        R.setdefault(x,[0,0]); R[x][0]+=1; R[x][1]=i
        if k=='D': S.setdefault(x,[]).append([i,i])
        else: S[x][-1][1]=i
    return S,R
def sim(ev):
    S,R=segs(ev)
    names=sorted(R,key=lambda x:(-R[x][0],R[x][1]))
    slots=[]
    clash=lambda a,b:any(not(e1<s2 or e2<s1) for s1,e1 in S[a] for s2,e2 in S[b])
    for x in names:
        for i in range(len(slots)-1,-1,-1):
            if not any(clash(x,y) for y in slots[i]): slots[i].append(x); break
        else: slots.append([x])
    return {frozenset(g):4*i for i,g in enumerate(slots)}
if __name__=='__main__':
    from pack import gen,places
    extra=['D d|U d|U d|U d|U d|U d|U d|U d|D x|D y|U x|U y|U x|U y|U x|U y|U x|U y|U x|U y|U x|U y|U x|U y|U x|U y',
     'D d|U d|U d|U d|U d|U d|U d|U d|D x|D y|U x|U y|U x|U y|U x|U y|U x|U y|U x|U y|U x|U y|U x|U y',
     'D m|D d|U d|U d|U d|U d|U d|U d|U d|U m|D x|D y|U x|U y|U x|U y|U x|U y|U x|U y|U x|U y|U x|U y|U x|U y|U x|U y',
     'D a|D b|U a|U b|D a|D b|U a|U b|D c|U c','D a|D b|U a|U b|D c|U c|D a|D b|U a|U b','D c|U c|D a|D b|U a|U b|D e|U e|D a|D b|U a|U b|D x|U x']
    tests=['|'.join(ev) for ev,res,decl in model.DATA]+extra
    ok=0
    for t in tests:
        ev=t.split('|'); decl=[]
        for e in ev:
            k,x=e.split()
            if x not in decl: decl.append(x)
        src,order=gen(ev,decl); P,A=places(src,order)
        got={}
        for x,o in P.items(): got.setdefault(o,set()).add(x)
        got={frozenset(v):o for o,v in got.items()}
        m=sim(ev); ok+=m==got
        if m!=got: print('DIFFERENT',t,got,m)
    print(ok,'of',len(tests),'layouts predicted')
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
