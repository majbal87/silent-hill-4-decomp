"Ghidra's C as a small statement tree, and rewrites that keep the meaning"
import re
def _match(t,i):
  "index after the bracket that closes the one at i"
  d=0; q=None
  while i<len(t):
    c=t[i]
    if q:
      if c=='\\': i+=1
      elif c==q: q=None
    elif c in '"\'': q=c
    elif c in '([{': d+=1
    elif c in ')]}':
      d-=1
      if d==0: return i+1
    i+=1
  raise ValueError('brackets')
def _ws(t,i):
  while i<len(t) and t[i].isspace(): i+=1
  return i
def stmts(t,i,end):
  o=[]
  while True:
    i=_ws(t,i)
    if i>=end or t[i]=='}': return o,i
    s,i=stmt(t,i,end); o+=[x for x in s if x!=['s','']]
def block(t,i,end):
  "a statement body, as a list"
  i=_ws(t,i)
  if t[i]=='{': o,j=stmts(t,i+1,end); return o,j+1
  return stmt(t,i,end)
def stmt(t,i,end):
  m=re.compile(r'(if|while|switch|for)\s*\(').match(t,i)
  if m:
    j=_match(t,m.end()-1); c=re.sub(r'\s+',' ',t[m.end():j-1]); b,k=block(t,j,end)
    if m[1]!='if': return [[m[1],c,b]],k
    n=_ws(t,k); e=None
    if re.compile(r'else\b').match(t,n): e,k=block(t,n+4,end)
    return [['if',c,b,e]],k
  if re.compile(r'do\b').match(t,i):
    b,k=block(t,i+2,end); k=_ws(t,k); assert t[k:k+5]=='while'; k=t.index('(',k); j=_match(t,k); return [['do',re.sub(r'\s+',' ',t[k+1:j-1]),b]],t.index(';',j)+1
  if t[i]=='{': o,j=stmts(t,i+1,end); return [['{',o]],j+1
  m=re.compile(r'(case\s+[^:;{}]+|default|[A-Za-z_]\w*)\s*:(?!:)').match(t,i)
  if m: return [['l',re.sub(r'\s+',' ',m[1])]],m.end()
  j=i;d=0;q=None
  while True:
    c=t[j]
    if q:
      if c=='\\': j+=1
      elif c==q: q=None
    elif c in '"\'': q=c
    elif c in '([{': d+=1
    elif c in ')]}': d-=1
    elif c==';' and d==0: break
    j+=1
  return [['s',re.sub(r'\s+',' ',t[i:j]).strip()]],j+1
DEC=re.compile(r'(?!return\b|goto\b|break\b|continue\b)(?:\w+\s+)+\**\s*\w+(?:\s*\[\w+\])*$|(?:\w+\s+)+\(\*\w+\)|__declspec')
def parse(body):
  "(declarations, statements)"
  o,_=stmts(body,0,len(body)); k=0
  while k<len(o) and o[k][0]=='s' and (DEC.match(o[k][1]) or o[k][1]==''): k+=1
  return [x[1] for x in o[:k] if x[1]],o[k:]
def show(o,n=1):
  p='  '*n; r=''
  for x in o:
    k=x[0]
    if k=='s': r+=p+x[1]+';\n'
    elif k=='l': r+=x[1]+':;\n' if not x[1].startswith(('case','default')) else p+x[1]+':\n'
    elif k=='{': r+=p+'{\n'+show(x[1],n+1)+p+'}\n'
    elif k=='do': r+=p+'do {\n'+show(x[2],n+1)+p+'} while ('+x[1]+');\n'
    elif k=='if': r+=p+'if ('+x[1]+') {\n'+show(x[2],n+1)+p+'}\n'+(p+'else {\n'+show(x[3],n+1)+p+'}\n' if x[3] is not None else '')
    else: r+=p+k+' ('+x[1]+') {\n'+show(x[2],n+1)+p+'}\n'
  return r
def text(d,o): return '\n'+''.join('  '+x+';\n' for x in d)+'\n'+show(o)
FL={'==':'!=','!=':'==','<':'>=','>=':'<','>':'<=','<=':'>'}
def split(c):
  "a op b at the outer level, for a single comparison"
  c=c.strip()
  while c[:1]=='(' and _match(c,0)==len(c): c=c[1:-1].strip()
  d=0;q=None;i=0;hit=None
  while i<len(c):
    x=c[i]
    if q:
      if x=='\\': i+=1
      elif x==q: q=None
    elif x in '"\'': q=x
    elif x in '([': d+=1
    elif x in ')]': d-=1
    elif d==0:
      if c[i:i+2] in('&&','||'): return None
      if c[i:i+2] in('<<','>>','->'): i+=2; continue
      if c[i:i+2] in('==','!=','<=','>='): hit=hit or (i,2); i+=2; continue
      if x in '<>': hit=hit or (i,1)
      if x in '?=' : return None
      if x==',' : return None
    i+=1
  return (c[:hit[0]].strip(),c[hit[0]:hit[0]+hit[1]],c[hit[0]+hit[1]:].strip()) if hit else None
def isfloat(e): return bool(re.search(r'float|fVar|_DAT_005[b-c]|\d\.\d|SQRT',e))
def neg(c):
  s=split(c)
  if s and (s[1] in('==','!=') or not isfloat(c)): return f'{s[0]} {FL[s[1]]} {s[2]}'
  if c.startswith('!') and re.fullmatch(r'!\w+|!\(.*\)',c) and (c[1]!='(' or _match(c,1)==len(c)): return c[1:]
  return f'!({c})'
def term(o): return bool(o) and (o[-1][0]=='s' and re.match(r'(return|goto|break|continue)\b',o[-1][1]) is not None or o[-1][0]=='if' and o[-1][3] is not None and term(o[-1][2]) and term(o[-1][3]) or o[-1][0]=='{' and term(o[-1][1]))
def retn(o): return bool(o) and (o[-1][0]=='s' and o[-1][1].startswith('return') or o[-1][0]=='if' and o[-1][3] is not None and retn(o[-1][2]) and retn(o[-1][3]))
def walk(o,path=()):
  "every statement list in the tree"
  yield o
  for x in o:
    if x[0]=='if': yield from walk(x[2]); yield from (walk(x[3]) if x[3] else ())
    elif x[0] in('do','while','for','switch'): yield from walk(x[2])
    elif x[0]=='{': yield from walk(x[1])
def labels(o): return any(x[0]=='l' for l in walk(o) for x in l)
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
