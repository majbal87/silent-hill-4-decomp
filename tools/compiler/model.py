"""model.py: the measured layouts (DATA) and the first, simpler rule tried on them; model2.py has the rule that fits all."""
import itertools
def ranges(ev):
    R={}
    for i,e in enumerate(ev):
        k,x=e.split()
        if x not in R: R[x]=[i,i,0,len(R)]
        R[x][1]=i; R[x][2]+=1
    return R
def sim(ev,key,fit,direction,decl=None):
    R=ranges(ev)
    names=sorted(R,key=lambda x:key(R[x],x,decl))
    slots=[]
    for x in names:
        s,e=R[x][0],R[x][1]
        idx=range(len(slots)) if fit=='first' else range(len(slots)-1,-1,-1)
        for i in idx:
            if all(e<R[y][0] or R[y][1]<s for y in slots[i]): slots[i].append(x); break
        else: slots.append([x])
    n=len(slots)
    return {frozenset(g):(4*i if direction=='asc' else 4*(n-1-i)) for i,g in enumerate(slots)}
DATA=[]
def add(ev,res,decl=None): DATA.append((ev.split('|'),{frozenset(g.split(',')):o for o,g in res},decl))
add('D a|U a|D b|U b',[(0,'a,b')])
add('D a|D b|U a|U b',[(0,'a'),(4,'b')])
add('D a|D b|U b|U a',[(0,'b'),(4,'a')])
add('D a|D b|U a|D c|U b|U c',[(0,'a,c'),(4,'b')])
add('D a|D b|U b|D c|U c|U a',[(0,'b,c'),(4,'a')])
add('D b|U b|D a|D c|U c|U a',[(0,'b,c'),(4,'a')])
add('D a|D b|U a|U b|D c|D d|U c|U d',[(0,'a,d'),(4,'b,c')])
add('D a|D b|U a|U b|D c|D d|U d|U c',[(0,'a,c'),(4,'b,d')])
add('D a|D b|D c|U a|U b|U c|D d|D e|U d|U e',[(0,'a'),(4,'b,e'),(8,'c,d')])
add('D a|D b|D c|U a|U b|U c|D d|U d|D e|U e',[(0,'a'),(4,'b'),(8,'c,d,e')])
add('D a|D b|U a|U a|U b|D c|D d|U c|U d',[(0,'a,d'),(4,'b,c')])
add('D a|D b|U a|U b|U b|D c|D d|U c|U d',[(0,'b,d'),(4,'a,c')])
add('D a|D b|U a|U b|D c|D d|U c|U c|U d',[(0,'a,c'),(4,'b,d')])
add('D a|D b|U a|U b|D c|D d|U c|U d|U d',[(0,'a,d'),(4,'b,c')])
add('D a|D b|U b|U a|D c|D d|U c|U d',[(0,'b,d'),(4,'a,c')])
add('D a|D b|U b|U a|D c|D d|U d|U c',[(0,'b,c'),(4,'a,d')])
add('D a|D b|D c|U a|U b|U c|D d|U d',[(0,'a'),(4,'b'),(8,'c,d')])
add('D a|D b|D c|U a|U b|U c|D d|D e|D x|U d|U e|U x',[(0,'a,x'),(4,'b,e'),(8,'c,d')])
add('D a|D b|U a|U b|D c|D d|D e|U c|U d|U e',[(0,'a,d'),(4,'b,c'),(8,'e')])
add('D a|U a|D b|D c|D d|U b|U c|U d',[(0,'a,b'),(4,'c'),(8,'d')])
add('D inv_w|D full|D dis|U full|U dis|D dar|D mdy|D dist|U dist|D axz|U mdy|U axz|D edge|D s|D t|U dar|U edge|D alpha|D sx|D sy|U alpha|U sx|U sy|U s|U t|D ang|U ang|U inv_w|U sx|U sy|U s|U t',
    [(0,'edge,sx'),(4,'dar,sy'),(8,'dis,mdy,s'),(12,'full,dist,axz,t'),(16,'alpha,ang'),(20,'inv_w')])
KEYS={'start':lambda r,x,d:r[0],'-start':lambda r,x,d:-r[0],'end':lambda r,x,d:r[1],'-end':lambda r,x,d:-r[1],
 'len':lambda r,x,d:r[1]-r[0],'-len':lambda r,x,d:-(r[1]-r[0])}
if __name__=='__main__':
    for k1 in [None,'refs','-refs']:
      for k2 in KEYS:
        for fit in ['first','last']:
          for d in ['asc','desc']:
            def key(r,x,decl,k1=k1,k2=k2):
                a=0 if k1 is None else (r[2] if k1=='refs' else -r[2])
                return (a,KEYS[k2](r,x,decl))
            ok=sum(1 for ev,res,decl in DATA if sim(ev,key,fit,d,decl)==res)
            okg=sum(1 for ev,res,decl in DATA if set(sim(ev,key,fit,d,decl))==set(res))
            if okg>=10: print(k1,k2,fit,d,'exact',ok,'groups',okg,'of',len(DATA))
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
