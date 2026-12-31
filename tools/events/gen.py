"""gen.py: C text of a level's message programs and driver lines, made from the game's data.
  msgs(names, start): one MsgXxx[] per name, in order.   drv(name, addr): one _EventDriver line.  R: address -> name, filled as we go"""
import sys,pathlib; sys.path.insert(0,str(pathlib.Path(__file__).resolve().parent.parent)); from setup import need; need('work/sh4.exe')
import sys,struct,re; sys.path.insert(0,str(pathlib.Path(__file__).resolve().parents[1]/'read')); import pc
from rd import rd
u=lambda a:struct.unpack('<I',rd(a,4))[0]
R={}
def items():
    t=next(t for t in (h.read_text() for h in sorted((pathlib.Path(__file__).resolve().parents[2]/'include').glob('*.h'))) if re.search(r'^\s*ITEM_EMPTY\b',t,re.M)); i=t.index('ITEM_EMPTY'); j=t.index('ITEM_KIND_MAX',i); v=0; D={}
    for w in re.findall(r'(ITEM_\w+)(?:\s*=\s*(0x[0-9a-f]+|\d+))?\s*,',re.sub(r'/\*.*?\*/','',t[i:j],flags=re.S)):
        if w[1]: v=int(w[1],0)
        D[v]=w[0]; v+=1
    return D
IT=items()
CMD={0xffff0001:('LIST_END',0),0xffff0101:('MSG_SUBTITLES',1),0xffff0102:('MSG_SELECT',1),0xffff0103:('MSG_MEMO',1),0xffff0104:('MSG_MEMO_PICT',2),0xffff0105:('MSG_DEMO_TIME',2),0xffff0106:('MSG_WAIT_TIME',2),0xffff0107:('MSG_BLUR_IN',0),0xffff0108:('MSG_BLUR_OUT',0),0xffff0109:('MSG_SUBTITLES_PICT',2),0xffff0201:('ANSWER_0',0),0xffff0202:('ANSWER_1',0),0xffff0203:('ANSWER_2',0),0xffff0204:('ANSWER_3',0),0xffff0301:('GO_END',0),0xffff0302:('GO_NEXT',0),0xffff0303:('GO_MSG',1),0xffff0401:('FUNC_PACK',1),0xffff0402:('FUNC_CALL',1),0xffff0403:('FUNC_GET_ITEM',1),0xffff0404:('FUNC_CALL_DISP',1)}
def name(v):
    k='%08x'%v; return R.get(v) or pc.names.get(k) or pc.syms.get(k)
def words(a):
    w=[]
    while 1:
        c=u(a); w.append(c); a+=4
        if c not in CMD: raise SystemExit('unknown command %x at %x'%(c,a-4))
        for _ in range(CMD[c][1]): w.append(u(a)); a+=4
        if c==0xffff0001: return w,a
def msg(n,a,static=''):
    w,e=words(a); R[a]=n
    if len(w)==6 and w[2]==0xffff0101 and w[4]==0xffff0301: b='MSG_TEXT(%d, %d);'%(w[1],w[3])
    elif len(w)==16 and w[2]==0xffff0102 and w[5]==0x50abe0 and w[6:11]==[0xffff0201,0xffff0302,0xffff0202,0xffff0301,0xffff0101] and w[12]==0xffff0403: b='MSG_GET_ITEM(%d, %d, %d, %s);'%(w[1],w[3],w[11],IT[w[13]])
    else:
        L=[]; i=0
        while i<len(w):
            c,k=CMD[w[i]]; L.append('MCD_'+c); i+=1
            for _ in range(k):
                x=w[i]; i+=1
                if c in('FUNC_CALL','FUNC_CALL_DISP'): L.append('(unsigned int)'+(name(x) or '0x%x'%x))
                elif c=='FUNC_GET_ITEM': L.append(IT[x])
                else: L.append(str(x-2**32 if x>2**31 else x))
        out=[]; cur='   '
        for x in L:
            if len(cur)+len(x)+2>138: out.append(cur); cur='   '
            cur+=' '+x+','
        out.append(cur.rstrip(',')); b='{\n'+'\n'.join(out)+'\n};'
    return '%sunsigned int %s[] = %s'%(static,n,b),e
def msgs(names,a):
    T=[]
    for n in names:
        while u(a)==0: a+=4
        t,a=msg(n,a); T.append(t)
    return '\n'.join(T),a
def drv(n,a,static=''):
    R[a]=n; f=[u(a+4*i) for i in range(11)]; F=[str(f[0])]
    for x in f[1:6]: F.append(name(x) or ('ev_demo_trgchk' if x==0x44bdd0 else 'FUN_%x'%x) if x else '0')
    F.append((name(f[6]) or 'file_%x'%f[6]) if f[6] else '0')
    V=[]
    for x in f[7:]:
        V.append('(int)'+(name(x) or 'data_%x'%x) if 0x5d5000<=x<0x6b0000 else str(x if x<2**31 else x-2**32))
    while V and V[-1]=='0': V.pop()
    if V: F.append('{ '+', '.join(V)+' }')
    else:
        while F[-1]=='0': F.pop()
    s='%s_EventDriver %s = { %s };'%(static,n,', '.join(F))
    return s if len(s)<=140 else s.replace(' = { ',' = {\n    ',1)[:-3]+'\n};'
def tsv(path,why):
    pass
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
