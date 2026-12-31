"""Compare the worked-out PC layouts with the headers in include/ (last commit), whose used fields are proven by matching code.
For every structure name both have, the game's compiler works out the size and the place of every field name both have.
Usage: python3 -I tools/check_against_src.py     (TYPED=<folder> as for the other typed tools)   Writes src-check.tsv there;
check_types.py uses it when it is there: run check_types.py, this, and check_types.py again."""
import os,re,json,subprocess,pathlib,collections,csv,shutil,concurrent.futures as cf
R=pathlib.Path(__file__).resolve().parent.parent; O=R/os.environ.get('TYPED','work/typed'); import sys; sys.path.append(str(R/'tools')); from setup import need; need(os.environ.get('TYPED','work/typed')+'/pc_types_full.json'); PC=json.load(open(O/'pc_types_full.json'))['types']; W=O/'src-check'; shutil.rmtree(W,ignore_errors=True); W.mkdir()
subprocess.run(f"git archive HEAD include | tar -x -C '{W}'",shell=True,cwd=R,check=True); CL=next(p for p in (R/'toolchain/msvc7.0/Bin').iterdir() if p.name.lower()=='cl.exe')
ver={r['structure']:r['verdict'] for r in csv.DictReader(open(O/'layout-check.tsv'),delimiter='\t',quoting=3)}
def build(n,c):
  f=W/f'{n}.c'; f.write_text(c); q=subprocess.run([R/'toolchain/wibo/wibo',CL,'/nologo','/c','/w','/I'+str((W/'include').relative_to(R)),'/I'+str((CL.parent.parent/'Include').relative_to(R)),f'/Fo{(W/n).relative_to(R)}.obj',str(f.relative_to(R))],cwd=R,capture_output=True,text=True,errors='replace')
  return [l for l in q.stdout.splitlines() if 'error' in l]
where={}
for h in sorted((W/'include').glob('*.h')):
  t=re.sub(r'/\*.*?\*/','',h.read_text(errors='replace'),flags=re.S)
  for m in re.finditer(r'\}\s*(\w+)\s*;|\bstruct (\w+)\s*\{',t):
    n=m[1] or m[2]
    if n in PC and PC[n]['kind']!='enum': where.setdefault(n,h.name)
def one(n):
  x=PC[n]; I=f'#include "{where[n]}"\n#define OFF(t,m) ((int)&((t*)0)->m)\n'; bad=[]; ok=no=0; to=''
  e=build(n,I+f'char a[sizeof({n})];'); 
  if e: return n,None,0,0,[e[0][-110:]],''
  size=not build(n,I+f'char a[sizeof({n})=={x["size"]}?1:-1];')
  L=[m for m in x['members'] if not m[1].startswith(('u_','bits_'))]
  e=build(n,I+'\n'.join(f'int a{i}=OFF({n},{m[1]});' for i,m in enumerate(L))); miss={int(q[1])-2-1 for q in (re.search(r'\((\d+)\)',l) for l in e) if q}   # the names only one side has
  for i,m in enumerate(L):
    if i in miss: no+=1
  K=[m for i,m in enumerate(L) if i not in miss]; e=build(n,I+'\n'.join(f'char a{i}[OFF({n},{m[1]})=={m[0]}?1:-1];' for i,m in enumerate(K))); w={int(q[1])-3 for q in (re.search(r'\((\d+)\)',l) for l in e) if q}
  for i,m in enumerate(K):
    if i in w: break
    to=f'{m[0]:x}'
  return n,size,len(K)-len(w),no,[f'{K[i][1]} (here {K[i][0]:x})' for i in sorted(w) if i<len(K)],to
with cf.ThreadPoolExecutor(2) as ex: res=list(ex.map(one,sorted(where)))
C=collections.Counter(); f=collections.Counter()
with open(O/'src-check.tsv','w') as o:
  o.write('structure\theader\tverdict_here\tsize_same\tfields_same\tfields_only_here\tfields_elsewhere\tchecked_to\n')
  for n,s,k,no,w,to in res:
    o.write(f"{n}\t{where[n]}\t{ver.get(n,'')}\t{s}\t{k}\t{no}\t{'; '.join(w)}\t{to}\n"); r='cannot compare' if s is None else 'same' if s and not w else 'differs'; C[ver.get(n,'?'),r]+=1; f['same']+=k; f['elsewhere']+=len(w) if s is not None else 0
print('structures both have',len(res),dict(C)); print('fields',dict(f)); [print(n,ver.get(n),'size same' if s else 'size differs',k,'same;',w[:5]) for n,s,k,no,w,to in res if s is not None and (not s or w)]
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
