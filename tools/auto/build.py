"""Runs the compiler on many small files at once, and adds the casts C++ asks for."""
import tempfile,re,subprocess,shutil,pathlib,concurrent.futures as cf
from text import *
W=R/'toolchain/wibo/wibo'; CL=R/'toolchain/msvc7.0/Bin/CL.EXE'; ERR={}
def build(items,jobs=5,flags=('/O2','/GS'),size=40):
  "items: list of (key, text, ext). returns {key: Obj or error text}"
  D=pathlib.Path(tempfile.mkdtemp(prefix='sh4auto')); out={}
  chunks=[items[i:i+size] for i in range(0,len(items),size)]
  def one(q):
    n,ch=q; d=D/str(n); d.mkdir(); fs=[]
    for i,(k,t,e) in enumerate(ch): f=f'{i}.{e}'; (d/f).write_text(t,encoding='latin1',errors='replace'); fs.append(f)
    todo=fs; log=''
    while todo:
      try: p=subprocess.run([W,CL,'/nologo','/c','/w',*flags,*todo],cwd=d,capture_output=True,timeout=120)
      except subprocess.TimeoutExpired: 
        done=[f for f in todo if (d/(f.split('.')[0]+'.obj')).exists()]; todo=todo[len(done)+1:]; continue
      l=p.stdout.decode('latin1'); log+=l; m=re.search(r'^(?:.*\\)?(\d+\.\w+)\(\d+\) : fatal error',l,re.M)
      if not m and p.returncode>=0: break
      bad=m[1] if m else next((f for f in todo if not (d/(f.split('.')[0]+'.obj')).exists()),todo[0])
      left=[f for f in todo if f!=bad and not (d/(f.split('.')[0]+'.obj')).exists()]
      if len(left)>=len(todo): break
      todo=left
    r={}
    for i,(k,t,e) in enumerate(ch):
      o=d/f'{i}.obj'
      if o.exists(): r[k]=Obj(o.read_bytes())
      else: m=re.search(rf'^(?:.*\\)?{i}\.{e}\((\d+)\) : (?:fatal )?error (.*)$',log,re.M); ERR[k]=[(int(a),b.strip()) for a,b in re.findall(rf'^(?:.*\\)?{i}\.{e}\((\d+)\) : (?:fatal )?error (.*)$',log,re.M)]; r[k]=(m[2].strip()+' | '+(t.splitlines()+['']*int(m[1]))[int(m[1])-1].strip()[:150]) if m else 'no message '+log[-300:]
    shutil.rmtree(d); return r
  with cf.ThreadPoolExecutor(jobs) as ex:
    for r in ex.map(one,enumerate(chunks)): out.update(r)
  shutil.rmtree(D,ignore_errors=True)
  return out
def repair(t,errs):
  "C++ wants the casts that C leaves out: add exactly the ones the compiler asks for"
  L=t.split('\n'); done=set(); ch=False
  for ln,e in errs:
    if ln in done or ln>len(L): continue
    m=re.match(r"C2440: '(=|return|initializing)' : cannot convert from '.*?' to '(.*?)'",e)
    if m:
      x=L[ln-1]; k=ln-1
      while not x.rstrip().endswith((';','{')) and k+1<len(L) and k<ln+6: k+=1; x+=' '+L[k].strip()
      if m[1]=='=': y=re.sub(r'^(\s*(?:if \(.*?\) )?[^=;]*?[^=!<>;]) = (?!=)(.*);\s*$',lambda q:f'{q[1]} = ({m[2]})({q[2]});',x,1)
      else: y=re.sub(r'\breturn (.*);',lambda q:f'return ({m[2]})({q[1]});',x,1)
      if y!=x: L[ln-1]=y; L[ln:k+1]=['']*(k-ln+1); done.add(ln); ch=True
      continue
    m=re.match(r"C2440: 'type cast' : cannot convert from '.*?' to '(.*?)\s*'",e)
    if m:
      k=re.escape(m[1]).replace('\\ ',' ?'); y=re.sub(r'\('+k+r'\)('+LV+r')(?=[ ,;)])',lambda q:asfloat(q[1],m[1]),L[ln-1],1)
      if y!=L[ln-1]: L[ln-1]=y; done.add(ln); ch=True
      continue
    m=re.match(r"C2664: '(?:\w+::)?(\w+)' : cannot convert parameter (\d+) from '.*?' to '(.*?)'",e)
    if m:
      x=L[ln-1]; i=x.find(m[1]+'('); k=ln-1
      while i>=0 and x.count('(')>x.count(')') and k+1<len(L) and k<ln+6: k+=1; x+=' '+L[k].strip()
      if i<0: continue
      d=0
      for j in range(i+len(m[1]),len(x)):
        d+=(x[j]=='(')-(x[j]==')')
        if d==0: break
      a=args(x[i+len(m[1])+1:j]); q=int(m[2])-1
      if q<len(a): a[q]=f'({m[3]})({a[q].strip()})'; L[ln-1]=x[:i+len(m[1])+1]+','.join(a)+x[j:]; L[ln:k+1]=['']*(k-ln+1); done.add(ln); ch=True
  return '\n'.join(L) if ch else None
def mend(it,r,**k):
  "repair C++ texts, up to 6 passes; it: (key,text,ext)"
  T={a:(t,e) for a,t,e in it}
  for _ in range(6):
    n=[(a,y,e) for a,(t,e) in T.items() if isinstance(r[a],str) and a in ERR and (y:=repair(t,ERR[a]))]
    if not n: break
    q=build(n,**k); r.update(q)
    for a,y,e in n: T[a]=(y,e)
  return {a:t for a,(t,_) in T.items()}
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
