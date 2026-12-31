"""The alignment study: every line of the PC source that asks for 16-byte alignment, what kind of thing it is (a local of a function, a
variable of the file, a type, a field), and what the Xbox program shows for it: for a local whether its function aligns its stack in the
Xbox program (`push ebp; mov ebp, esp; and esp, -10h` at its place from work/xbox/map.tsv), for a variable whether its Xbox address is a
multiple of 16 (addresses from a judge run on the untouched copy: tools/xbox/align_trial.py run none none).
Usage, from the project's folder: python3 -I tools/xbox/align_places.py      prints counts, writes work/xbox/align/places.tsv
docs/xbox/alignment.md has what came out."""
import sys,re,csv,pathlib,collections
R=pathlib.Path('.'); sys.path.insert(0,'tools/xbox')
from xbe import Xbe
X=Xbe(); AL=re.compile(r'__declspec\(align\(16\)\)[ \t]*')
M={(r['file'],r['function']):r for r in csv.DictReader(open('work/xbox/map.tsv'),delimiter='\t',quoting=3)}
S={}
for r in csv.DictReader(open('work/xbox/match-symbols-align-trial-none.tsv'),delimiter='\t',quoting=3): S[r['name']]=int(r['address'],16)
def frame(a):
    b=X.rd(a,16); return b[:6]==b'\x55\x8b\xec\x83\xe4\xf0'
out=[]
for top in ('include','src'):
  for f in sorted((R/top).rglob('*')):
    if f.suffix.lower() not in('.c','.cpp','.h','.inc'): continue
    t=f.read_text(errors='surrogateescape')
    if not AL.search(t): continue
    blank=re.sub(r'/\*.*?\*/|//[^\n]*|"(?:\\.|[^"\\])*"',lambda m:re.sub(r'[^\n]',' ',m[0]),t,flags=re.S)
    lines=t.split('\n'); bl=blank.split('\n'); depth=0; cur=None; pend=None; rel=str(f)
    funcs=[(m.start(),m[1]) for m in re.finditer(r'^[^\n(;{}#]*?([\w:~]+)\s*\([^;{}]*\)\s*\{',blank,re.M)]
    pos=0; fstarts={}
    for st,name in funcs: fstarts[blank[:st].count('\n')+1+blank[st:blank.index('{',st)].count('\n')]=name   # line of the opening brace
    for i,l in enumerate(bl,1):
        if depth==0 and i in fstarts: cur=fstarts[i]
        if AL.search(lines[i-1]):
            txt=lines[i-1].strip()
            d0=depth
            nm=re.search(r'(\w+)\s*(?:\[[^\]]*\])*\s*(?:=|;)',AL.sub('',bl[i-1]))
            var=nm[1] if nm else '?'
            if 'typedef' in bl[i-1]: kind='type'
            elif '#define' in bl[i-1]: kind='macro'
            elif d0==0: kind='file variable'
            elif cur and d0>=1 and re.search(r'\bstatic\b',bl[i-1]): kind='static in function'
            elif cur and d0>=1: kind='local'
            else: kind='field'
            # field: inside struct braces at depth>=1 with no function
            out.append([rel,i,kind,cur if kind in('local','static in function') else '',var,txt])
        depth+=l.count('{')-l.count('}')
        if depth==0 and '}' in l: cur=None
c=collections.Counter(); rows=[]
for rel,i,kind,fn,var,txt in out:
    note=''
    if kind=='local':
        r=M.get((rel,fn))
        if r is None: note='function not in the map'
        elif not r['xbox_address']: note='function has no place'
        else:
            a=int(r['xbox_address'],16); note=('FRAME ALIGNED' if frame(a) else 'frame not aligned')+f' at {a:#x} ({r["verdict"]}, {r["confirmed_by"] or "guess"})'
    elif kind in('file variable','static in function'):
        cand=[S.get(var),S.get('work/xbox/align-trial-none/'+rel+' '+var)]
        a=next((x for x in cand if x),None)
        note='address not known' if a is None else (f'at {a:#x}: on a 16-byte line' if a%16==0 else f'at {a:#x}: NOT on a 16-byte line')
    c[(kind,re.sub(r' at 0x[0-9a-f]+','',note).split(' (')[0])]+=1; rows.append((rel,i,kind,fn,var,note,txt))
for k,v in sorted(c.items()): print(v,k)
open('work/xbox/align/places.tsv','w').write('file\tline\tkind\tfunction\tname\txbox\tpc_line\n'+''.join('\t'.join(map(str,r))+'\n' for r in rows))
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
