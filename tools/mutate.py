"""mutate.py file.c func [-2]: tries every small rewriting of the function's statements that means the same (one at a time; -2: also pairs of those that
changed something), and prints those that change the number of bytes differing from the game's"""
import sys
if __name__=='__main__' and len(sys.argv)<3: sys.exit(__doc__)
import sys,re,subprocess,pathlib,itertools,random
R=pathlib.Path(__file__).resolve().parent.parent; two='-2' in sys.argv; rnd=next((int(a[2:]) for a in sys.argv if a.startswith('-r')),0); av=[a for a in sys.argv if a!='-2' and not a.startswith('-r')]
f=R/av[1]; fn=av[2]; src=f.read_text(); import os; W=R/f'work/try/mt-{os.getpid()}'; W.mkdir(parents=True,exist_ok=True)
for b in W.glob('*.*'): b.unlink()
sys.argv=['v',str(f),fn]; t=(R/'tools/variants.py').read_text(); t=t[:t.index("src=pathlib.Path(sys.argv[1])")].replace('work/try/vt-','work/try/mt-').replace('__file__',repr(str(R/'tools/variants.py')))
exec(t)
i=[m.start() for m in re.finditer(r'\n[\w ]*[\w\*] \**'+fn+r'\([^;{]*\)\s*\{',src)][-1]; j=src.index('\n}\n',i); body=src[i:j]
def args(s):
  out=[]; d=0; c=''
  for ch in s:
    if ch in '([': d+=1
    if ch in ')]': d-=1
    if ch==',' and d==0: out.append(c.strip()); c=''
    else: c+=ch
  return out+[c.strip()]
M=[]   # (start,end,new,label)
def add(a,b,new,l): M.append((a,b,new,l))
def close(s,k):
  d=0
  for q in range(k,len(s)):
    if s[q]=='(': d+=1
    if s[q]==')':
      d-=1
      if d==0: return q
for m in re.finditer(r'\b(sgVector\w+|sgMath\w+F|camAbsF|sgLength2)\(',body):
  e=close(body,m.end()-1); A=args(body[m.end():e]); n=m[1]; s0=m.start(); st=body[e+1:e+2]==';'; pre=body[:s0].rstrip(); ln=body[:s0].count('\n')+src[:i].count('\n')+1; lab=f'{ln}:{n}'
  stmt=st and pre[-1:] in ';{})' or st and pre.endswith('else')
  x=lambda v,k:f'{v}[{k}]' if re.fullmatch(r'[\w\.\->\[\]&]+',v) else f'({v})[{k}]'
  if stmt:
    if n in('sgVectorCopy','sgVector3Copy'):
      d,s=A; add(s0,e+1,f'sgVector3Copy({d}, {s})',lab+'->3Copy'); add(s0,e+1,f'sgVectorSet({d}, {x(s,0)}, {x(s,1)}, {x(s,2)}, {x(s,3)})',lab+'->Set'); add(s0,e+1,'{ '+' '.join(f'{x(d,k)} = {x(s,k)};' for k in range(4))+' }',lab+'->plain')
    if n in('sgVector3Add','sgVector3Sub','sgVectorAdd','sgVectorSub'):
      d,a,b=A; op='+' if 'Add' in n else '-'
      if op=='+': add(s0,e+1,f'{n}({d}, {b}, {a})',lab+'->swap')
      add(s0,e+1,f'sgVector3Set({d}, {x(a,0)} {op} {x(b,0)}, {x(a,1)} {op} {x(b,1)}, {x(a,2)} {op} {x(b,2)})',lab+'->Set'); add(s0,e+1,'{ '+' '.join(f'{x(d,k)} = {x(a,k)} {op} {x(b,k)};' for k in range(3))+' }',lab+'->plain')
      if d==a: add(s0,e+1,'{ '+' '.join(f'{x(d,k)} {op}= {x(b,k)};' for k in range(3))+' }',lab+'->op=')
      if n=='sgVector3Add': add(s0,e+1,f'sgVectorAdd({d}, {a}, {b})',lab+'->4')
      if n=='sgVector3Sub': add(s0,e+1,f'sgVectorSub({d}, {a}, {b})',lab+'->4')
    if n in('sgVector3Scale','sgVectorScale'):
      d,a,s=A; add(s0,e+1,'{ float s_ = '+s+f'; {n}({d}, {a}, s_); }}',lab+'->local'); add(s0,e+1,'{ float s_ = '+s+'; '+' '.join(f'{x(d,k)} = {x(a,k)} * s_;' for k in range(3))+' }',lab+'->plain'); add(s0,e+1,f'{"sgVectorScale" if n=="sgVector3Scale" else "sgVector3Scale"}({d}, {a}, {s})',lab+'->other')
    if n=='sgVector3Normalize':
      pass
  if n in('sgVector3Dot','sgVectorDot'):
    a,b=A; add(s0,e+1,f'{n}({b}, {a})',lab+'->swap')
    if n=='sgVector3Dot': add(s0,e+1,'('+' + '.join(f'{x(a,k)} * {x(b,k)}' for k in range(3))+')',lab+'->plain')
for m in re.finditer(r'\bif \(',body):   # condition's calls through a local
  e=close(body,m.end()-1); c=body[m.end():e]; ln=body[:m.start()].count('\n')+src[:i].count('\n')+1
  for q in re.finditer(r'\b(sgVector3Dot|sgVector3Length|sgMath\w+F|camAbsF|sgPlaneDistance)\(',c):
    k=close(c,q.end()-1); 
    if '&&' in c[:q.start()] or '||' in c[:q.start()]: continue
    call=c[q.start():k+1]; nc=c[:q.start()]+'l_'+c[k+1:]
    pre=body[:m.start()].rstrip()
    if pre.endswith('else'): continue
    add(m.start(),e+1,'l_ = '+call+'; if ('+nc+')',f'{ln}:if->local {q[1]}')
  q=re.fullmatch(r'([^&|()]+?) (<|>|<=|>=) ([^&|()]+)',c)
  if q: add(m.end(),e,f"{q[3]} {{'<':'>','>':'<','<=':'>=','>=':'<='}}".split(' {')[0]+' '+{'<':'>','>':'<','<=':'>=','>=':'<='}[q[2]]+' '+q[1],f'{ln}:if->turned')
for m in re.finditer(r'(?<=\n)( *)([\w\.\->\[\]]+) = ([^;\n{}]*);',body):
  ln=body[:m.start()].count('\n')+src[:i].count('\n')+1; rhs=m[3]
  add(m.start(),m.end(),f'{m[1]}{{ float t_ = {rhs}; {m[2]} = t_; }}',f'{ln}:assign->local') if not re.search(r'&|\b0;|sfMap|Poly\b|pObst|PolyNum',rhs) else None
  q=re.fullmatch(r'([\w\.\->\[\]]+) (\*|\+) ([\w\.\->\[\]]+)',rhs)
  if q: add(m.start(),m.end(),f'{m[1]}{m[2]} = {q[3]} {q[2]} {q[1]};',f'{ln}:swap')
def make(ms):
  b=body
  for a,e,new,l in sorted(ms,key=lambda z:-z[0]): b=b[:a]+new+b[e:]
  k=b.index('{')+1; b=b[:k]+'\n    float l_;'+b[k:] if any('l_ =' in z[2] for z in ms) else b
  return src[:i]+b+src[j:]
(W/'another_cam_data').mkdir(exist_ok=True); (W/'another_cam_data/another_cam_data.h').write_text((R/'src/sh4/game/gamemain/camera/another_cam_data/another_cam_data.h').read_text()); CL='toolchain/msvc7.0/Bin/'+next(p.name for p in (R/'toolchain/msvc7.0/Bin').iterdir() if p.name.lower()=='cl.exe')
A=int(re.search(r'//\s*PC(?:-EDITED)? (0x[0-9a-fA-F]+)[^\n]*\n[^\n(]*?\b'+fn+r'\s*\(',src)[1],16)
def run(sets,tag):
  fl=[]; res=[]
  for n,s in enumerate(sets): g=W/f'{tag}{n}.c'; g.write_text(make(s)); fl.append(g)
  for q in range(0,len(fl),30):
    r=subprocess.run(['nice','-n','10','toolchain/wibo/wibo',CL,'/nologo','/c','/O2','/GS','/Iinclude','/I'+str(f.parent.relative_to(R)),'/Itoolchain/msvc7.0/Include',f'/Fo{W.relative_to(R)}/',*[str(g.relative_to(R)) for g in fl[q:q+30]]],cwd=R,capture_output=True,text=True,errors='replace')
  for n,g in enumerate(fl):
    o=g.with_suffix('.obj')
    if not o.exists(): res.append((9999,sets[n])); continue
    x=func(o,fn); c,rel=x; m={z for r in rel for z in range(r,r+4)}; q=rd(A,len(c)+1); d=sum(1 for z in range(len(c)) if z not in m and c[z]!=q[z])+(q[len(c)] not in(0x90,0xcc) and (A+len(c))%16!=0); res.append((d,sets[n])); o.unlink(); g.unlink()
  return res
base=run([[]],'b')[0][0]; res=run([[m] for m in M],'m'); bad=sum(d==9999 for d,_ in res); print(f'base {base}; {len(M)} changes, {bad} do not build')
ch=sorted([(d,s) for d,s in res if d not in(base,9999)],key=lambda z:z[0])
for d,s in ch[:40]: print(d,s[0][3])
if two:
  C=[s[0] for d,s in ch if d<base+400][:24]; P=[[a,b] for a,b in itertools.combinations(C,2) if a[1]<=b[0] or b[1]<=a[0]]
  for d,s in sorted(run(P,'p'),key=lambda z:z[0])[:12]: print(d,[z[3] for z in s])

if rnd:   # random sets of harmless changes: they shift the compiler's count of temporaries, on which the order of float operands depends
  random.seed(1); C=[s[0] for d,s in res if d<=base+8]; S=[]
  for q in range(rnd):
    x=[]
    for m in random.sample(C,min(len(C),random.choice([1,2,2,3,3,4,5]+[7,9,12]*2))):
      if all(m[1]<=y[0] or y[1]<=m[0] for y in x): x.append(m)
    S.append(x)
  out=sorted(run(S,'r'),key=lambda z:(z[0],len(z[1]))); print(len(C),'harmless changes; random sets:')
  for d,s in out[:14]: print(d,[z[3] for z in s])
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
