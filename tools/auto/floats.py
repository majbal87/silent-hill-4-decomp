"Ghidra prints a float kept in an 'undefined4' as if it were a number: say what is really stored"
import re
from ctree import _match
LV=r'(?:\*?\w+|\w+\[[^\[\]=]*\]|\*\(\w+ \*+\)\w+|\*\(\w+ \*+\)\((?:[^()=]|\((?:[^()=]|\([^()=]*\))*\))*\)|\(&?\w+\)\[[^\[\]=]*\]|\w+\.m\w+)'
FT=('float','float10','double'); UT=('undefined4',)
def decls(d,params,extra):
  T=dict(extra)
  for x in d+params:
    m=re.match(r'^(?:__declspec\(align\(16\)\) )?(\w+) (\**)\s*(\w+)\s*(\[\w+\])?$',x)
    if m: T[m[3]]=m[1]+m[2]+('*' if m[4] else '')
    m=re.match(r'^(?:__declspec\(align\(16\)\) )?struct \{ (.*) \} (S_\w+)$',x)
    if m:
      for f in m[1].split(';'):
        q=f.split()
        if len(q)==2: T[f'{m[2]}.{q[1]}']=q[0]
  return T
def typ(e,T,ret):
  "a rough type of an expression, '' if unsure"
  e=e.strip()
  while e[:1]=='(' and _match(e,0)==len(e): e=e[1:-1].strip()
  m=re.match(r'^\((\w+)( ?\**)\)',e)
  if m and m[1] in('float','float10','int','uint','undefined4','short','byte','undefined2','char','ushort','undefined1','bool') and not re.search(r' [-+*/] (?![^(]*\))',re.sub(r'\([^()]*\)','',e[m.end():])): return (m[1]+m[2]).replace(' ','')
  if re.fullmatch(r'-?\d+\.\d*(e-?\d+)?f?',e): return 'float'
  if e in T: return T[e]
  m=re.fullmatch(r'\*(\w+)',e) or re.fullmatch(r'(\w+)\[[^\[\]]*\]',e)
  if m: t=T.get(m[1],''); return t[:-1] if t.endswith('*') else ''
  m=re.fullmatch(r'\*\((\w+) \*(\**)\)(?:\w+|\(.*\))',e)
  if m and (e.endswith(')')==False or _match(e,e.index(')')+1)==len(e)): return m[1]+m[2]
  m=re.fullmatch(r'-?(\w+)\(.*\)',e)
  if m and m[1] in('SQRT','ABS','fcos','fsin','fptan','fpatan','crt_CIpow','sqrt','fabs'): return 'float'
  if m and m[1] in ret: return ret[m[1]]
  if e.startswith('-') and typ(e[1:],T,ret) in FT: return 'float'
  s=re.split(r' [-+*/] ',re.sub(r'\([^()]*\)',lambda q:q[0].replace(' ','~'),e))
  if len(s)>1 and any(typ(x.replace('~',' '),T,ret) in FT for x in s if x.count('(')==x.count(')')): return 'float'
  return ''
def asfloat(e,to='float'):
  e=e.strip()
  m=re.fullmatch(r'\*(\w+)',e)
  if m: return f'*({to} *){m[1]}'
  m=re.fullmatch(r'(\w+)(\[.*\])',e)
  if m: return f'(({to} *){m[1]}){m[2]}'
  m=re.fullmatch(r'\*\(\w+ \*\)(.*)',e,re.S)
  if m: return f'*({to} *){m[1]}'
  return f'*({to} *)&{e}'
def fixtypes(body,d,params,extra,ret,fret):
  T=decls(d,params,extra); n=0
  def one(m):
    l,r=m[2],m[3]; a,b=typ(l,T,ret),typ(r,T,ret)
    if a in UT and b in FT: return f'{m[1]}{asfloat(l)} = {r}{m[4]}'
    if a in FT and b in UT and re.fullmatch(LV,r): return f'{m[1]}{l} = {asfloat(r)}{m[4]}'
    return m[0]
  body=re.sub(r'(^\s*|\()('+LV+r') = ([^;\n]*)(;)$',one,body,flags=re.M)
  # (float)x of something kept as undefined4 is not a conversion either
  def cast(m):
    return asfloat(m[2]) if typ(m[2],T,ret) in UT else m[0]
  body=re.sub(r'\((float|float10)\)('+LV+r')(?=[ ,;)])',cast,body)
  def rt(m):
    b=typ(m[1],T,ret)
    if fret in UT and b in FT or fret in FT and b in UT and re.fullmatch(LV,m[1]): return m[0] if fret in UT else f'return {asfloat(m[1])};'
    return m[0]
  return re.sub(r'\breturn ([^;\n]*);',rt,body),T
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
