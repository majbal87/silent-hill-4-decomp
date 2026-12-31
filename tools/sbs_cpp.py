"""sbs_cpp.py file.c|cpp func [-a]: side by side, works for C++ too. func: Class::method or name (as in match.py)"""
import sys
if __name__=='__main__' and len(sys.argv)<3: sys.exit(__doc__)
import sys,pathlib; sys.path.insert(0,str(pathlib.Path(__file__).resolve().parent)); from setup import need; need('toolchain','work/sh4.exe')
import sys,re,subprocess,pathlib,difflib
R=pathlib.Path(__file__).resolve().parent.parent; sys.argv=[a for a in sys.argv]
ALL='-a' in sys.argv; av=[a for a in sys.argv[1:] if a!='-a']; f=pathlib.Path(av[0]).resolve(); src=f.read_text()
per={n:int(a,16) for a,n in re.findall(r'//\s*PC(?:-EDITED)? (0x[0-9a-fA-F]+)[^\n]*\n[^\n(]*?([\w:~]+)\s*\(',src)}
fn=av[1]; A=per[fn]
def plain(n):
  if n.startswith('?'):
    special={'?0':'{c}','?1':'~{c}'}
    if n[1:3] in special and '$' not in n.split('@@')[0]: q=n[3:].split('@@')[0].split('@'); return '::'.join(q[::-1])+'::'+special[n[1:3]].format(c=q[0])
    q=n[1:].split('@@')[0]
    return n if '?' in q or '$' in q else '::'.join(q.split('@')[::-1])
  if n.startswith('@'): return n[1:].split('@')[0]
  return n.split('@')[0].lstrip('_')
OD=['xcrun','llvm-objdump','-d','--no-show-raw-insn','--x86-asm-syntax=intel']
o=R/'build/7.0'/f.relative_to(R).with_suffix('.obj')
t=subprocess.run(OD+['-r','--no-demangle',str(o)] if 0 else OD+['-r',str(o)],capture_output=True,text=True).stdout
L=[];on=False
for l in t.split('\n'):
  m=re.match(r'^([0-9a-f]+) <(.*)>:$',l)
  if m:
    if m[2].startswith('$L') and on: continue
    on=plain(m[2])==fn; base=int(m[1],16) if on else 0; continue
  if on and l.strip(): L.append(l)
def norm(L,base,ours):
  out=[]
  for l in L:
    if 'IMAGE_REL' in l:
      if out:
        s=l.split()[-1]; x=out[-1]
        x=re.sub(r'^(call|jmp) .*',r'\1 X',x) if x.startswith(('call X','call L','jmp')) else re.sub(r'\[(?:0x[0-9a-f]+)\]|(?<![\w])0x[0-9a-f]+(?!.*0x)|(?<=, )0$|\b0$',lambda m:'[G]' if m[0].startswith('[') else 'G',x,count=1) if 'G' not in x else x
        out[-1]=x; names.append((len(out)-1,s))
      continue
    m=re.match(r'\s*([0-9a-f]+):\s*(.*)',l)
    if not m: continue
    s=re.sub(r'\s+',' ',re.sub(r'<.*?>','',m[2])).strip().replace('dword ptr ','').replace(' ptr ',' ')
    j=re.match(r'(j\w+|call|loop) 0x([0-9a-f]+)$',s)
    if j:
      d=int(j[2],16)-base
      s=f'{j[1]} L{d:x}' if (ours and j[1]!='call') or (not ours and 0<=d<0x4000 and j[1]!='call') else f'{j[1]} X'
      if j[1]=='call': s='call X'
    if not ours: s=re.sub(r'\[0x([0-9a-f]{6,7})\]',lambda m:'[G]' if 0x401000<=int(m[1],16)<0x1400000 else m[0],s); s=re.sub(r'0x([0-9a-f]{6,7})\b',lambda m:'G' if 0x5b7000<=int(m[1],16)<0x1400000 or 0x401000<=int(m[1],16)<0x5b7000 else m[0],s)
    out.append(s)
  while out and out[-1] in('nop','int3'): out.pop()
  return out
names=[]; a=norm(L,base if False else (int(re.match(r'\s*([0-9a-f]+):',L[0])[1],16) if L else 0),True)
import csv
from setup import sizes; size=sizes().get(A,0x200)
if len(av)>2: size=int(av[2],0)
g=subprocess.run(OD+[f'--start-address={A}',f'--stop-address={A+size}',str(R/'work/sh4.exe')],capture_output=True,text=True).stdout.split('\n')[6:]
b=norm(g,A,False)
strip=lambda s:re.sub(r'^(j\w+) L.*',r'\1 L',s).replace('[G + ','[G + ')
sm=difflib.SequenceMatcher(None,[strip(x) for x in a],[strip(x) for x in b],autojunk=False)
print(f'--- {fn} ours {len(a)} game {len(b)}')
for tag,i1,i2,j1,j2 in sm.get_opcodes():
  if tag=='equal':
    rows=[(' ',a[i1+k],b[j1+k]) for k in range(i2-i1)]
    if not ALL and len(rows)>5: rows=rows[:2]+[(' ','...','')]+rows[-2:]
  else: rows=[('*',a[i1+k] if i1+k<i2 else '',b[j1+k] if j1+k<j2 else '') for k in range(max(i2-i1,j2-j1))]
  for m,x,y in rows: print(f'{m} {x:46}| {"" if m==" " and x==y else y}')
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
