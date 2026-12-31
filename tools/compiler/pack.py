"""pack.py: learn how the compiler shares stack places. A test is a list of events 'D x' (x = g(n)) and 'U x' (h(x));
decl gives the order of declarations. Prints each variable's stack place (relative to the lowest)."""
import sys,re,subprocess,pathlib
sys.path.insert(0,str(pathlib.Path(__file__).resolve().parent))
from sched import build,dis
def gen(events,decl,blocks=None):
    L=['float g(int);','void h(float);','void k(void);','void f(void) {']
    L.append('    float '+', '.join(decl)+';')
    n=0; u=0; order=[]
    for e in events:
        k,x=e.split()
        if k=='D': n+=1; L.append(f'    {x} = g({n}); k();'); order.append((n,x))
        elif k=='U': u+=1; L.append(f'    h({x} + {u}.5f);')
        elif k=='{': L.append('    {'+(' float '+x+';' if x!='-' else ''))
        elif k=='}': L.append('    }')
    L.append('}')
    return '\n'.join(L)+'\n',order
def places(src,order):
    o=build(src,'pk')
    if not o: return None
    A=dis(o,'f'); P={}; depth=0; cur=None
    # track esp: pushes and add esp
    sp=0
    for x in A:
        m=re.match(r'sub esp, (0x[0-9a-f]+|\d+)',x)
        if m: sp+=int(m[1],0); continue
        if x.startswith('push'): 
            m=re.match(r'push (0x[0-9a-f]+|\d+)$',x)
            if m: cur=int(m[1],0)
            sp+=4; continue
        m=re.match(r'add esp, (0x[0-9a-f]+|\d+)',x)
        if m: sp-=int(m[1],0); continue
        if x.startswith('pop'): sp-=4; continue
        m=re.match(r'fstp \[esp(?: \+ (0x[0-9a-f]+|\d+))?\]',x)
        if m and cur is not None:
            off=int(m[1],0) if m[1] else 0
            P[cur]=off-sp; cur=None
    lo=min(P.values()) if P else 0
    return {x:P.get(n,None) and P[n]-lo if n in P else None for n,x in order},A
def show(name,events,decl):
    src,order=gen(events,decl)
    r=places(src,order)
    if not r: print(name,'fail'); return
    P,A=r
    by={}
    for x,o in P.items(): by.setdefault(o,[]).append(x)
    print(f'{name}: '+'  '.join(f'{o}:{{{",".join(v)}}}' for o,v in sorted(by.items(),key=lambda t:(t[0] is None,t[0]))))
    return P
if __name__=='__main__':
    ev='D inv_w|D full|D dis|U full|U dis|D dar|D mdy|D dist|U dist|D axz|U mdy|U axz|D edge|D s|D t|U dar|U edge|D alpha|D sx|D sy|U alpha|U sx|U sy|U s|U t|D ang|U ang|U inv_w|U sx|U sy|U s|U t'.split('|')
    show('proto-order',ev,'inv_w ang dar edge full dis mdy dist axz sx sy s t alpha'.split())
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
