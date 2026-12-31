"""Find variables in the typed text that Ghidra shows as a list of structures although the program only reads past the end of one:
the object is really something bigger that starts with that structure (an enemy's work starts with its sfCharacter), so the field
names Ghidra prints there are wrong. A real list shows itself: the same fields at several positions, or a running index.
It also finds signatures that made a text worse: the function now shows registers it reads (in_EAX, unaff_ESI), so its parameters come
in registers and not on the stack. Their addresses are added to work/typed/leave.txt, which check_types.py obeys.
Usage: python3 -I tools/past_end.py     Adds to work/typed/untype.tsv (address, variable), which FixPointers.java turns into void *."""
import os,re,json,collections,pathlib
R=pathlib.Path(__file__).resolve().parent.parent; O=R/os.environ.get('TYPED','work/typed'); import sys; sys.path.append(str(R/'tools')); from setup import need; need(os.environ.get('TYPED','work/typed')+'/pc_types.json'); PC=json.load(open(O/'pc_types.json'))['types']; f=O/'untype.tsv'
lines=[l.split('\t') for l in f.read_text().splitlines()] if f.exists() else []; old={tuple(l[:2]) for l in lines}; again={(l[0],l[2]) for l in lines}; new=[]; left=[]; kept=collections.Counter()
for p in sorted((O/'c').glob('*.c')):
  t=re.sub(r'/\*.*?\*/','',p.read_text(encoding='latin1'),flags=re.S)
  wrong={x for x in re.findall(r'\(\((\w+) \*\)\(\(int\)\w+ \+ (?:0x[0-9a-f]+|\d+)\)\)->',t) if x in PC}   # already void *, but the type comes back from another variable
  odd1=re.findall(r'\(\*\((\w+) \*\*\)[^;]*?\)\[(?:0x[0-9a-f]+|\d+)\]\.',t); left+=[(p.stem,x) for x in odd1 if x in PC]
  for ty,v in re.findall(r'\b(\w+) \*(\w+)\s*[;,)]',t):
    if ty in wrong and (p.stem,v) not in old: new.append((p.stem,v,ty,'comes back')); continue
    if (p.stem,ty) in again and (p.stem,v) not in old and re.search(r'\b'+v+r'\[(?:0x[0-9a-f]+|\d+)\]\.',t): wrong.add(ty); new.append((p.stem,v,ty,'comes back')); continue
    if ty not in PC or PC[ty]['kind']!='struct' or (p.stem,v) in old: continue
    at=collections.defaultdict(set)   # position -> first field names used there
    for i,m in re.findall(r'\b'+v+r'\[(0x[0-9a-f]+|\d+)\]\.(\w+(?:\.\w+)*)',t): at[int(i,0)].add(m)
    at[0]|=set(re.findall(r'\b'+v+r'->(\w+(?:\.\w+)*)',t)); past=set().union(set(),*(s for k,s in at.items() if k)); odd=any('field_0x' in x for x in past)
    plus=re.search(r'\b'+v+r' \+ (?:0x[0-9a-f]+|\d+)\b',t)
    if not past and not plus: continue
    runs=re.search(r'\b'+v+r'\[[a-z]\w*\]|\b'+v+r' = '+v+r' \+ 1\b|\b'+v+r' \+ [a-z]',t); same=len([k for k in at if at[k]&past])>1 and past<=set().union(*(s for k,s in at.items() if s is not None and k==0)) or len([k for k in at if k and at[k]])>1 and len({frozenset(s) for k,s in at.items() if k})==1
    if (runs or same) and not odd: kept[ty]+=1; continue
    new.append((p.stem,v,ty,','.join(sorted(past))[:80]))
with open(f,'a') as w: [w.write('\t'.join(x)+'\n') for x in new]
print('real lists kept',dict(kept)); print('no variable to change, wrong names stay in',len({a for a,_ in left}),sorted({a for a,_ in left})[:40]); print('to untype',len(new),collections.Counter(x[2] for x in new).most_common(12)); [print(*x) for x in new[:14]]
reg=re.compile(r'\b(?:in|unaff)_(?:E[A-D]X|E[SD]I|[A-D][LHX])\b'); L=O/'leave.txt'; have=set(L.read_text().split()) if L.exists() else set(); more=[]
for x in json.load(open(O/'pc_types.json'))['functions']:
  a=x['address']; rd=lambda d:set(reg.findall((d/f'{a}.c').read_text(encoding='latin1')))
  if a not in have and (O/f'c/{a}.c').exists() and rd(O/'c')-rd(O/'control/c'): more.append(a)
with open(L,'a') as w: [w.write(a+'\n') for a in more]
print('signatures to leave: parameters come in registers',len(more),more[:8])
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
