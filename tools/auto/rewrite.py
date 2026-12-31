"""Rewrites of one function's text, for tools/automatch.py --search. sites(s, numbers) gives every single change as (label, new text).
Add a rewrite by writing a generator like the others and calling it in sites()."""
import re,copy
from ctree import *
import ctree
NUM=r'(?:0x[0-9a-f]+|\d+)'
def num(x): return int(x,0)
def fmtn(n): return hex(n) if n>9 else str(n)
def lists(o):
  "every statement list, with a path so a copy can be changed at the same place"
  def go(o,p):
    yield o,p
    for i,x in enumerate(o):
      if x[0]=='if':
        yield from go(x[2],p+((i,2),)); 
        if x[3]: yield from go(x[3],p+((i,3),))
      elif x[0] in('do','while','for','switch'): yield from go(x[2],p+((i,2),))
      elif x[0]=='{': yield from go(x[1],p+((i,1),))
  return go(o,())
def at(o,p):
  for i,k in p: o=o[i][k]
  return o
def uses(v,t): return len(re.findall(r'\b'+v+r'\b',t))
ASG=re.compile(r'^(\w+) = (.*)$',re.S)
def structure(d,o):
  "changes to the shape: (label, declarations, statements)"
  full=text(d,o)
  for L,p in lists(o):
    for i,x in enumerate(L):
      if x[0]=='if':
        A,B,rest=x[2],x[3],L[i+1:]
        def new(f):
          n=copy.deepcopy(o); f(at(n,p)); return d,n
        if B:
          yield 'swap',*new(lambda M:M.__setitem__(i,['if',neg(x[1]),M[i][3],M[i][2]]))
          if term(A): yield 'unelse',*new(lambda M:M.__setitem__(slice(i,i+1),[['if',x[1],M[i][2],None]]+M[i][3]))
          if term(B): yield 'unelse2',*new(lambda M:M.__setitem__(slice(i,i+1),[['if',neg(x[1]),M[i][3],None]]+M[i][2]))
          if len(A)==1 and len(B)==1 and A[0][0]==B[0][0]=='s':
            a,b=ASG.match(A[0][1]),ASG.match(B[0][1])
            if a and b and a[1]==b[1]:
              yield 'ternary',*new(lambda M:M.__setitem__(i,['s',f'{a[1]} = ({x[1]}) ? {a[2]} : {b[2]}']))
              yield 'default',*new(lambda M:M.__setitem__(slice(i,i+1),[['s',f'{a[1]} = {b[2]}'],['if',x[1],[['s',f'{a[1]} = {a[2]}']],None]]))
              yield 'default2',*new(lambda M:M.__setitem__(slice(i,i+1),[['s',f'{a[1]} = {a[2]}'],['if',neg(x[1]),[['s',f'{a[1]} = {b[2]}']],None]]))
        else:
          if term(A) and rest and term(rest): yield 'invert',*new(lambda M:M.__setitem__(slice(i,None),[['if',neg(x[1]),M[i+1:],None]]+M[i][2]))
          if not term(A) and rest and len(rest)<=2 and rest[-1][0]=='s' and rest[-1][1].startswith('return'):
            yield 'early',*new(lambda M:M.__setitem__(slice(i,None),[['if',neg(x[1]),copy.deepcopy(M[i+1:]),None]]+M[i][2]+M[i+1:]))
          if not term(A) and not rest and not p: yield 'early0',*new(lambda M:M.__setitem__(slice(i,None),[['if',neg(x[1]),[['s','return']],None]]+M[i][2]))
          if len(A)==1 and A[0][0]=='do' and A[0][1].replace(' ','')!='true':
            yield 'while',*new(lambda M:M.__setitem__(i,['while',A[0][1],A[0][2]]))
            yield 'while1',*new(lambda M:M.__setitem__(i,['while',x[1],A[0][2]]))
          if len(A)==1 and A[0][0]=='if' and not A[0][3]: pass
          if (m:=split_and(x[1])):
            for q in range(1,len(m)): yield 'nest',*new(lambda M:M.__setitem__(i,['if','&&'.join(m[:q]),[['if','&&'.join(m[q:]),A,None]],None]))
            if term(rest) and len(rest)==1: yield 'or',*new(lambda M:M.__setitem__(slice(i,None),[['if','||'.join('('+neg(y.strip()[1:-1] if y.strip()[:1]=='(' and ctree._match(y.strip(),0)==len(y.strip()) else y)+')' for y in m),rest,None]]+M[i][2]+([] if term(A) else rest)))
      if x[0]=='s' and i+1<len(L) and L[i+1][0]=='if' and not L[i+1][3] and len(L[i+1][2])==1 and L[i+1][2][0][0]=='s':
        a,b,c=ASG.match(x[1]),ASG.match(L[i+1][2][0][1]),L[i+1][1]
        if a and b and a[1]==b[1]:
          c2=re.sub(r'\b'+a[1]+r'\b',lambda _:'('+a[2]+')',c); b2=re.sub(r'\b'+a[1]+r'\b',lambda _:'('+a[2]+')',b[2])
          for q,(u1,u2,u3) in enumerate([(c2,b2,a[2]),(neg(c2),a[2],b2)]):
            n=copy.deepcopy(o); at(n,p)[i:i+2]=[['s',f'{a[1]} = ({u1}) ? {u2} : {u3}']]; yield f'cond{q}',d,n
      if x[0]=='do' and x[1].replace(' ','') not in('true','1'):
        # counting loops
        if i and L[i-1][0]=='s' and (a:=ASG.match(L[i-1][1])):
          s=split(x[1])
          def f(M): M[i]=['while',x[1],M[i][2]]
          n=copy.deepcopy(o); f(at(n,p)); yield 'dowhile',d,n
          # x counts down to zero: count up instead
          if re.fullmatch(NUM,a[2]) and s and s[0]==a[1] and s[1]=='!=' and s[2]=='0' and len(re.findall(r'\b'+a[1]+r'\b',show(x[2])))==2 and re.search(r'\b'+a[1]+' = '+a[1]+r' \+ -1;',show(x[2])):
            n=copy.deepcopy(o); M=at(n,p); M[i-1]=['s',a[1]+' = 0']; body=[y for y in M[i][2] if y!=['s',f'{a[1]} = {a[1]} + -1']]
            if len(body)==len(M[i][2])-1: M[i]=['for',f'; {a[1]} < {a[2]}; {a[1]}++',body]; yield 'countup',d,n
      if x[0]=='while' and x[1].replace(' ','') in('true','1'): 
        n=copy.deepcopy(o); at(n,p)[i][0]='for'; at(n,p)[i][1]=';;'; yield 'forever',d,n
      if x[0]=='s' and (a:=ASG.match(x[1])) and i+1<len(L):
        v=a[1]; loc=any(re.search(r'\b'+v+r'$',y) for y in d)
        # value used once, right after: put it back where it is used
        if loc and uses(v,full)==3 or (loc and i+1<len(L) and uses(v,a[2])==0):
          y=L[i+1]; tgt=y[1] if y[0] in('s','if','switch') else ''
          later=show(L[i+2:])+(show([['{',(y[2] or [])+(y[3] or [] if y[0]=='if' else [])]]) if y[0]=='if' else '')
          if uses(v,tgt)==1 and not re.match(v+r' = ',tgt) and (uses(v,later)==0 or re.search(r'^\s*'+v+' = ',later)):
            e=a[2] if re.fullmatch(r'\w+|\w+\([^()]*\)',a[2]) else '('+a[2]+')'
            ty=next((re.sub(r'\s*\b'+v+'$','',y) for y in d if re.search(r'\b'+v+r'$',y)),'')
            n=copy.deepcopy(o); M=at(n,p); M[i+1][1]=re.sub(r'\b'+v+r'\b',lambda _:('('+ty+')' if '*' in ty else '')+e,M[i+1][1]); del M[i]; yield 'inline:'+v,d,n
      if x[0]=='s' and i+1<len(L) and L[i+1][0]=='s' and not x[1].startswith(('return','goto','break')) and not L[i+1][1].startswith(('return','goto','break','continue')):
        a,b=ASG.match(x[1]),ASG.match(L[i+1][1])
        if a and b and uses(a[1],L[i+1][1])==0 and uses(b[1],x[1])==0 and ('(' not in a[2]+b[2] or not re.search(r'\w\(',a[2]) or not re.search(r'\w\(|\*',b[2])):
          n=copy.deepcopy(o); M=at(n,p); M[i],M[i+1]=M[i+1],M[i]; yield 'order',d,n
def split_and(c):
  o=[];dd=0;l=0;i=0
  while i<len(c):
    if c[i] in '([': dd+=1
    elif c[i] in ')]': dd-=1
    elif dd==0 and c[i:i+2]=='&&': o.append(c[l:i]); l=i+2; i+=1
    elif dd==0 and c[i:i+2]=='||': return None
    i+=1
  return o+[c[l:]] if o else None
def returns(d,o,ret):
  "one result variable instead of several returns"
  R=[(L,p,i) for L,p in lists(o) for i,x in enumerate(L) if x[0]=='s' and x[1].startswith('return')]
  for L,p,i in R:   # return a == b
    e=at(o,p)[i][1][6:].strip(); q=split(e) if e else None
    if q:
      def nw(new,pre=[]): n=copy.deepcopy(o); at(n,p)[i:i+1]=new; return n
      yield 'boolif',d,nw([['if',e,[['s','return 1']],None],['s','return 0']]); yield 'boolif0',d,nw([['if',neg(e),[['s','return 0']],None],['s','return 1']])
      yield 'booltern',d,nw([['s',f'return ({e}) ? 1 : 0']])
      yield 'boolvar',['int rb']+d,nw([['s','rb = 0'],['if',e,[['s','rb = 1']],None],['s','return rb']])
  if ret!='void' and ret in('undefined1','undefined2','byte','char','short','ushort') and all(re.match(r'return \((?:char|short|undefined1|undefined2|byte|ushort)\)',at(o,p)[i][1]) for _,p,i in R):
    n=copy.deepcopy(o)
    for L,p,i in R: M=at(n,p); M[i]=['s',re.sub(r'^return \(\w+\)','return ',M[i][1])]
    yield 'wideret',d,n
  if ret=='void' or len(R)<2: return
  E=[at(o,p)[i][1][6:].strip() for _,p,i in R]
  if all(E):
    for z in [None]+sorted({e for e in E if re.fullmatch(r'-?'+NUM+r'|-?\d+\.\d+f?|\(\w+ \*+\)0x0',e)}):
      n=copy.deepcopy(o)
      for L,p,i in sorted(R,key=lambda r:(-len(r[1]),r[1],-r[2]),reverse=False):
        M=at(n,p); M[i]=['{',[['s','rv = '+M[i][1][6:].strip()],['s','goto LAB_end']]] if M[i][1][6:].strip()!=z else ['s','goto LAB_end']
      yield ('retgoto' if z is None else 'retgoto:'+z),[f'{ret} rv']+d,([['s','rv = '+z]] if z else [])+n+[['l','LAB_end'],['s','return rv']]
  last=o[-1]
  if last[0]!='s' or not last[1].startswith('return'): return
  dv=last[1][6:].strip()
  if re.fullmatch(r'\(?\w+\s*\**\)?\s*'+NUM+'|'+NUM+'|true|false|-1|0xffffffff',dv):
    n=copy.deepcopy(o)
    for L,p,i in R: M=at(n,p); M[i]=['s','rv = '+(M[i][1][6:].strip() or '0')]
    # only when every other return ends its branch and nothing follows it
    def ok(L,tailpos):
      for i,x in enumerate(L):
        lastone=i==len(L)-1
        if x[0]=='s' and x[1].startswith('rv = ') and not (lastone and tailpos): return False
        if x[0]=='if':
          if not ok(x[2],lastone and tailpos) or (x[3] and not ok(x[3],lastone and tailpos)): return False
        elif x[0]=='l': return False
        elif x[0] in('do','while','for','switch','{') and 'rv = ' in show([x]): return False
      return True
    body=n[:-1]
    if ok(body,True):
      yield 'retvar',[f'{ret} rv']+d,[['s','rv = '+dv]]+body+[['s','return rv']]
    v=re.escape
  # tail: if (c) return A; return B;
  if len(o)>=2 and o[-2][0]=='if' and not o[-2][3] and len(o[-2][2])==1 and o[-2][2][0][0]=='s' and o[-2][2][0][1].startswith('return'):
    a=o[-2][2][0][1][6:].strip(); n=copy.deepcopy(o[:-2])
    yield 'rettern',d,n+[['s',f'return ({o[-2][1]}) ? {a} : {dv}']]
    yield 'rettern2',d,n+[['s',f'return ({neg(o[-2][1])}) ? {dv} : {a}']]
    yield 'retvar2',[f'{ret} rv']+d,n+[['s','rv = '+dv],['if',o[-2][1],[['s','rv = '+a]],None],['s','return rv']]
    yield 'retvar3',[f'{ret} rv']+d,[['s','rv = '+dv]]+n+[['if',o[-2][1],[['s','rv = '+a]],None],['s','return rv']]
    if a=='1' and dv=='0': yield 'retbool',d,n+[['s',f'return ({o[-2][1]})']]
    if a=='0' and dv=='1': yield 'retbool',d,n+[['s',f'return ({neg(o[-2][1])})']]
def ghostvec(d,o):
  "floats read from p[0], p[1], p[2] were the x, y and z of one vector on the stack"
  if '__declspec(align(16)) float ghost[4]' not in d: return
  t=text([],o); M={}
  for x in d:
    m=re.fullmatch(r'(?:float|float10|undefined4|int) (\w+)',x)
    if not m: continue
    a=re.findall(r'\b'+m[1]+r' = ([^;]*);',t)
    if len(a)!=1: continue
    k=re.fullmatch(r'.*?\w\[([1-3])\]',a[0]); k=int(k[1]) if k else 0 if re.fullmatch(r'\*\w+',a[0]) else None
    if k is not None: M.setdefault(k,[]).append(m[1])
  for n in range(max([len(v) for v in M.values()] or [0])):
    q=t
    for k,v in M.items():
      if n<len(v): q=re.sub(r'\b'+v[n]+r'\b',f'ghost[{k}]',q)
    yield 'ghostvec',d,parse(q.replace('ghost[0] = 0;\n','\n',1) if any(n<len(v) for k,v in M.items() if k==0) else q)[1]
  for k,v in M.items():
    for w in v: yield 'ghost1',d,parse(re.sub(r'\b'+w+r'\b',f'ghost[{k}]',t))[1]
def unreduce(d,o):
  "a counter that goes up in steps of 4 was an index that the compiler multiplied out"
  t=text([],o)
  for x in d:
    m=re.fullmatch(r'(?:int|uint|undefined4) (\w+)',x)
    if not m: continue
    v=m[1]; st=re.findall(r'\b'+v+r' = '+v+r' \+ ('+NUM+r');',t); ini=re.findall(r'\b'+v+r' = (?!'+v+r' \+)([^;]*);',t)
    if len(st)!=1 or not ini or not all(re.fullmatch(NUM,z) for z in ini): continue
    k=num(st[0]); cs=re.findall(r'\b'+v+r' (?:<=?|>=?|!=|==) ('+NUM+r')',t)
    if k<2 or not cs or any(num(z)%k for z in ini+cs) or re.search(r'&'+v+r'\b',t): continue
    q=re.sub(r'\b'+v+r' = '+v+r' \+ '+NUM+';','@@I;',t); q=re.sub(r'\b'+v+r' = ('+NUM+');',lambda m:f'@@S{num(m[1])//k};',q)
    q=re.sub(r'\b'+v+r' (<=?|>=?|!=|==) ('+NUM+')',lambda m:f'@@V {m[1]} {num(m[2])//k}',q); q=re.sub(r'\b'+v+r'\b',f'{v} * {k}',q)
    q=q.replace('@@I',f'{v} = {v} + 1').replace('@@V',v); q=re.sub(r'@@S(\d+)',v+r' = \1',q); yield 'index',d,parse(q)[1]
def switches(d,o):
  "a chain of == tests on one value was a switch"
  for L,p in lists(o):
    for i,x in enumerate(L):
      if x[0]!='if': continue
      cases=[]; y=[x]; rest=L[i+1:]; dflt=None; ok=True; var=None; j=i
      cur=x; 
      while True:
        s=split(cur[1])
        if not s or s[1] not in('==','!=') or not re.fullmatch(r'-?'+NUM+r"|'.'",s[2]) : ok=False; break
        if var is None: var=s[0]
        if s[0]!=var: ok=False; break
        if s[1]=='==': cases.append((s[2],cur[2])); nxt=cur[3]
        else:
          cases.append((s[2],cur[3] if cur[3] is not None else [])); nxt=cur[2]
        if not nxt: break
        if len(nxt)==1 and nxt[0][0]=='if' and (q:=split(nxt[0][1])) and q[0]==var and q[1] in('==','!=') and re.fullmatch(r'-?'+NUM+r"|'.'",q[2]): cur=nxt[0]; continue
        dflt=nxt; break
      if not cases: continue
      # following ifs on the same value when the earlier ones leave
      if ok and dflt is None:
        while j+1<len(L) and all(term(c[1]) for c in cases) and L[j+1][0]=='if' and not L[j+1][3] and (q:=split(L[j+1][1])) and q[0]==var and q[1]=='==' and re.fullmatch(NUM,q[2]): j+=1; cases.append((q[2],L[j][2]))
      if ok and len(cases)>=1 and not any(b[-1:]==[['s','break']] for _,b in cases) and '(' not in re.sub(r'\*\(|\(\w+[ *]*\)','',var):
        for rev in (0,1):
          b=[]
          for c,z in (cases if not rev else sorted(cases,key=lambda c:num(c[0]) if re.fullmatch(NUM,c[0]) else 0)): b+=[['l','case '+c]]+copy.deepcopy(z)+([] if term(z) else [['s','break']])
          if dflt: b+=[['l','default']]+copy.deepcopy(dflt)+([] if term(dflt) else [['s','break']])
          n=copy.deepcopy(o); M=at(n,p); M[i:j+1]=[['switch',var,b]]; yield f'switch{rev}',d,n
          if len(cases)<2 or [c for c,_ in cases]==[c for c,_ in sorted(cases,key=lambda c:num(c[0]) if re.fullmatch(NUM,c[0]) else 0)]: break
def compares(body,imm):
  "x < 5 against x <= 4: Ghidra always writes one form"
  for m in re.finditer(r'(?<=[\w)\]] )(<=?|>=?) (-?'+NUM+r')(?![\w.])',body):
    k=num(m[2]); op=m[1]; alt={'<':('<=',k-1),'<=':('<',k+1),'>':('>=',k+1),'>=':('>',k-1)}[op]
    if (alt[1]&0xffffffff) in imm or alt[1]==0 or k==1: yield 'cmp',m.start(),m.end(),f'{alt[0]} {fmtn(alt[1]) if alt[1]>=0 else alt[1]}'
  for m in re.finditer(r'(?<![\w.])(-?'+NUM+r') (<=?) ',body):
    k=num(m[1]); alt=('<=',k+1) if m[2]=='<' else ('<',k-1)
    if (alt[1]&0xffffffff) in imm or alt[1]==0 or k==-1: yield 'cmp',m.start(),m.end(),f'{fmtn(alt[1]) if alt[1]>=0 else alt[1]} {alt[0]} '
A1=r'(?:-?\*?[A-Za-z_]\w*(?:\.m\w+)?(?:\[\w+\])?|\*\((?:float|int|undefined4) \*\)\([^()]*\)|\(\(\w+ \*\)\w+\)\[\w+\]|\d+\.\d+f)'
def operands(body):
  "a + b against b + a, and the two sides of a comparison"
  for m in re.finditer(r'(?<![\w.)\]])(\w+|\w+ \* '+NUM+r') \+ (\w+ \* '+NUM+r'|\w+)(?= \+ |\)|;|,)(?! \*)',body):
    if m[1]!=m[2] and not re.fullmatch(NUM,m[2]): yield 'comm',m.start(),m.end(),f'{m[2]} + {m[1]}'
  for m in re.finditer(r'(?:(?<=\()|(?<=, )|(?<=&& )|(?<=\|\| ))((?:[^()&|<>=;{},]|\((?:[^()]|\([^()]*\))*\))+?) (<=?|==|!=) ((?:[^()&|<>=;{}]|\((?:[^()]|\([^()]*\))*\))+)(?=\)|,| &&| \|\|)',body):
    if re.fullmatch(r'-?'+NUM+r"|'.*'|\(.*\*\)0x0",m[3].strip()) or re.fullmatch(NUM,m[1]): continue
    yield 'sides',m.start(),m.end(),f"{m[3]} {({'<':'>','<=':'>='}.get(m[2],m[2]))} {m[1]}"
  for m in re.finditer(r'(?<![*/] )(?<![\w)\]*&])('+A1+r') \* ('+A1+r')(?! [*/])(?=[ );,])',body):
    if m[1]!=m[2]: yield 'mul',m.start(),m.end(),f'{m[2]} * {m[1]}'
  for m in re.finditer(r'(?<![-*/] )(?<![\w)\]*&])('+A1+r'(?: \* '+A1+r')?) \+ ('+A1+r'(?: \* '+A1+r')?)(?! [*/])(?=[ );,])',body):
    if re.search(r'\d\.\d|float| \* |\.m\d|fVar',m[0]): yield 'fadd',m.start(),m.end(),f'{m[2]} + {m[1]}'
  for m in re.finditer(r'(?<=[(&| ])\(?((?:[^()&|<>=;{}!,?]|\((?:[^()]|\([^()]*\))*\))+?) (<=?|>=?) ((?:[^()&|<>=;{},]|\((?:[^()]|\([^()]*\))*\))+?)(?=\)| &&| \|\|)',body):
    if isfloat(m[1]+m[3]) or re.search(r'\d\.\d*f|_DAT|float',m[0]): yield 'fneg',m.start(1),m.end(),f'!({m[1]} {FL[m[2]]} {m[3]})'
  for m in re.finditer(r'\b(\w+) = \1 ([-+|&^*]) ',body): yield 'opassign',m.start(),m.end(),f'{m[1]} {m[2]}= '
def signs(body):
  "x < 0 against a test of the sign bit"
  for m in re.finditer(r"(?<=[(&| ])((?:\([a-z]+\))?[A-Za-z_]\w*) < ('\\0'|0)(?=[ );])",body):
    if not isfloat(m[1]): yield 'sign',m.start(),m.end(),f"({m[1]} & {'0x80' if m[2]!='0' else '0x80000000'}) != 0"
  for m in re.finditer(r"(?<![\w)])('\\0'|-1|0) (<=?) ([A-Za-z_]\w*)(?=[ );])",body):
    if m[1]=='-1' and m[2]=='<' or m[1]!='-1' and m[2]=='<=': yield 'sign',m.start(),m.end(),f"({m[3]} & {'0x80' if m[1][0]==chr(39) else '0x80000000'}) == 0"
def edits(body,L):
  "each change alone, all of one kind on a line, all of one kind"
  L=list(L); put=lambda b,E: put(b[:E[-1][1]]+E[-1][3]+b[E[-1][2]:],E[:-1]) if E else b
  def clean(E):
    o=[]
    for e in sorted(E,key=lambda e:e[1]):
      if not o or e[1]>=o[-1][2]: o.append(e)
    return o
  K={}; 
  for e in L: K.setdefault(e[0],[]).append(e)
  for k,E in K.items():
    if len(E)>1: yield k+'*',put(body,clean(E))
  for k,E in K.items():
    ln={}
    for e in E: ln.setdefault(body.count('\n',0,e[1]),[]).append(e)
    if len(ln)>1:
      for q in ln.values():
        if len(q)>1: yield k+'/',put(body,clean(q))
  for e in L: yield e[0],put(body,[e])
TY={'undefined4':['float','int'],'uint':['int'],'int':['uint','short'],'short':['int'],'ushort':['uint','int'],'byte':['uint','int'],'char':['int'],'bool':['int'],'undefined2':['short','int'],'undefined1':['char'],'float10':['float'],'float':['float10']}
def types(d,params):
  for i,x in enumerate(d):
    m=re.fullmatch(r'(\w+) (\w+)',x)
    if m and m[1] in TY:
      for t in TY[m[1]]: yield f'type:{m[1]}>{t}',d[:i]+[f'{t} {m[2]}']+d[i+1:],None
  P=params
  for i,x in enumerate(P):
    m=re.fullmatch(r'(\w+) (\w+)',x)
    if m and m[1] in TY:
      for t in TY[m[1]]: yield f'ptype:{m[1]}>{t}',None,P[:i]+[f'{t} {m[2]}']+P[i+1:]
def structcopy(d,o):
  "four fields copied one after the other were one vector copy"
  F=re.compile(r'^(.*) = (.*)$')
  def key(e):
    e=e.strip(); m=re.fullmatch(r'(\w+)\[('+NUM+r')\]',e)
    if m: return m[1],num(m[2])*4
    m=re.fullmatch(r'\*(\w+)',e)
    if m: return m[1],0
    m=re.fullmatch(r'\*\(\w+ \*\)\((.+) \+ ('+NUM+r')\)',e)
    if m: return m[1],num(m[2])
    m=re.fullmatch(r'\*\(\w+ \*\)(\w+)',e)
    if m: return m[1],0
    m=re.fullmatch(r'(S_\w+)\.m([0-9a-f]+)',e)
    if m: return '&'+m[1],int(m[2],16)
    m=re.fullmatch(r'(_?DAT_)([0-9a-f]{8})',e)
    if m: return 'DAT',int(m[2],16)
  for L,p in lists(o):
    i=0
    while i+3<len(L):
      ks=[]; k=i; tmp={}; got=[]
      while k<len(L) and L[k][0]=='s' and len(got)<4 and (m:=F.match(L[k][1])):
        a,b=key(m[1]),key(m[2])
        if a and b: got.append((a,b)); k+=1; continue
        if b and re.fullmatch(r'\w+',m[1]): tmp[m[1]]=b; k+=1; continue
        if a and m[2] in tmp: got.append((a,tmp[m[2]])); k+=1; continue
        break
      if len(got)==4:
        A=sorted(got,key=lambda g:g[0][1]); a0,b0=A[0]
        if all(g[0]==(a0[0],a0[1]+4*q) and g[1]==(b0[0],b0[1]+4*q) for q,g in enumerate(A)):
          def ex(z): return f'*(VEC4 *)&{re.sub("x","",hex(z[1]))}' if 0 else (f'*(VEC4 *)&DAT_{z[1]:08x}' if z[0]=='DAT' else f'*(VEC4 *)((char *){z[0] if re.fullmatch("[&]?[A-Za-z_][A-Za-z_0-9]*",z[0]) else "("+z[0]+")"} + {z[1]})' if z[1] else f'*(VEC4 *)({z[0]})')
          n=copy.deepcopy(o); M=at(n,p); M[i:k]=[['s',f'{ex(a0)} = {ex(b0)}']]; yield 'veccopy',d,n
      i+=1
def sites(s,imm,kinds=None):
  try: d,o=parse(s['body'])
  except Exception: return
  for lab,a,b in structure(d,o): yield lab,dict(s,body=text(a,b))
  for lab,a,b in returns(d,o,s['ret'] if s['ret']!='bool' else 'int'): yield lab,dict(s,body=text(a,b),ret='int') if lab=='wideret' else dict(s,body=text(a,b))
  for lab,a,b in ghostvec(d,o): yield lab,dict(s,body=text(a,b))
  for lab,a,b in unreduce(d,o): yield lab,dict(s,body=text(a,b))
  for lab,a,b in switches(d,o): yield lab,dict(s,body=text(a,b))
  for lab,a,b in structcopy(d,o): yield lab,dict(s,body=text(a,b))
  P=[x.strip() for x in s['params'].split(',')] if s['params'] not in('','void') else []
  for lab,a,q in types(d,P): yield lab,dict(s,body=text(a,o)) if q is None else dict(s,params=', '.join(q))
  t=text([],o); h='\n'+''.join('  '+x+';\n' for x in d)
  import itertools
  for lab,b in edits(t,itertools.chain(compares(t,imm),operands(t),signs(t))): yield lab,dict(s,body=h+b)
  for k in ('inline','invert','veccopy','swap','unelse','early','while','fneg'):
    q,n=(d,o),0
    while n<12:
      z=next((z for z in structure(*q) if z[0].split(':')[0]==k) if k!='veccopy' else structcopy(*q),None)
      if not z or (k in('swap','invert') and n>=1): break
      q=(z[1],z[2]); n+=1
    if n>1: yield k+'*',dict(s,body=text(*q))
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
