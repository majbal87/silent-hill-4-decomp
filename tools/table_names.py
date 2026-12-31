"""Name functions through the tables that point to them. The prototype's tables of function pointers (from its relocation data) are laid
beside the PC's; where several entries of a table are already named and agree, the others follow from their place in it.
Usage: python3 -I tools/table_names.py     Writes work/table-names.tsv."""
import sys,pathlib; sys.path.insert(0,str(pathlib.Path(__file__).resolve().parent)); from setup import need; need('original/ps2-e3-prototype/SLUS_208.73','work/sh4.exe','work/names2.tsv','work/pc/functions.tsv','work/ps2/functions.tsv')
import struct,csv,pathlib,collections,re,glob,bisect
R=pathlib.Path(__file__).resolve().parent.parent; rd=lambda p:list(csv.DictReader(open(p),delimiter='\t',quoting=3))
pc=(R/'work/sh4.exe').read_bytes(); el=(R/'original/ps2-e3-prototype/SLUS_208.73').read_bytes(); u=lambda b,f,o:struct.unpack_from('<'+f,b,o)
# prototype: every data word that is relocated to a function
sho=u(el,'I',32)[0]; S=[u(el,'10I',sho+40*i) for i in range(u(el,'H',48)[0])]; sn=lambda o:el[o:el.index(b'\0',o)].decode('latin1'); N=[sn(S[u(el,'H',50)[0]][4]+x[0]) for x in S]
sym=S[N.index('.symtab')]; st=S[sym[6]][4]; Y=[u(el,'IIIBBH',sym[4]+16*i) for i in range(sym[5]//16)]; fn={r['address']:r['name'] for r in rd(R/'work/ps2/functions.tsv')}; fn={int(a,16):n for a,n in fn.items()}
main=S[N.index('main')]; rel=S[N.index('.relmain')]; T2={}; obj=sorted((y[1],y[2],sn(st+y[0])) for y in Y if y[3]&15==1 and y[1])
for i in range(rel[5]//8):
  o,inf=u(el,'II',rel[4]+8*i)
  if inf&255==2:   # a plain 32-bit address
    at=o if o>=main[3] else main[3]+o; v=u(el,'I',main[4]+at-main[3])[0]; y=Y[inf>>8]; t=v if v in fn else (y[1]+v if y[1]+v in fn else y[1])
    if t in fn: T2[at]=fn[t]
# the levels' own files (overlays) are not in the program file, but their relocation lists are, with the function's symbol in each
for k,(x,nm) in enumerate(zip(S,N)):
  if nm.startswith('.relo_'):
    for i in range(x[5]//8):
      o,inf=u(el,'II',x[4]+8*i); y=Y[inf>>8]
      if inf&255==2 and y[3]&15==2: T2[(k<<32)+o]=sn(st+y[0])
def runs(T,step):   # words close together form one table (structures may hold other things between two pointers)
  out=[]; cur=[]
  for a in sorted(T):
    if cur and a-cur[-1]>step: out.append(cur); cur=[]
    cur.append(a)
  if cur: out.append(cur)
  return out
F={int(r['address'],16) for r in rd(R/'work/pc/functions.tsv')}; T1={}
for lo,hi in((0x5b7000,0x5b7000+0x1d302),(0x5d5000,0x5d5000+0xd2d76)):
  off=1791488-0x5b7000 if lo==0x5b7000 else 1911296-0x5d5000
  for a in range(lo,hi-3,4):
    v=u(pc,'I',a+off)[0]
    if v in F and v<0x575000: T1[a]=v
name={int(r['pc_address'],16):r['name'] for r in rd(R/'work/names2.tsv')}; sure=set()
for f in glob.glob(str(R/'names/*.tsv')): 
  for r in rd(f): name[int(r['pc_address'],16)]=r['name']; sure.add(int(r['pc_address'],16))
for f in [*(R/'src').rglob('*.c')]:
  for a,n in re.findall(r'//\s*PC(?:-EDITED)? (0x[0-9a-fA-F]+)[^\n]*\n[^\n(]*?(\w+)\s*\(',f.read_text(errors='replace')): name[int(a,16)]=n; sure.add(int(a,16))
where=collections.defaultdict(list); R2=runs(T2,64); pos={a:(i,k) for i,r in enumerate(R2) for k,a in enumerate(r)}
for a,n in T2.items(): where[n].append(a)
base=dict(name)
for turn in range(12):   # names found in one table help to recognise the next
  votes=collections.defaultdict(collections.Counter); used=0; agree=dis=0
  for r in runs(T1,64):
    # the shift between the two tables (PC address - PS2 address) that the known entries vote for, table by table
    c=collections.Counter(a-b for a in r if T1[a] in name for b in where.get(name[T1[a]],()))
    if not c: continue
    # walk the PC table with the best shifts, longest agreement first
    for sh,k in c.most_common(6):
      if k<3: break
      good=[a for a in r if a-sh in T2]; ok=sum(T1[a] in name and name[T1[a]]==T2[a-sh] for a in good); bad=sum(T1[a] in name and name[T1[a]]!=T2[a-sh] for a in good)
      if ok<3 or bad>ok*.25: continue
      used+=1; agree+=ok; dis+=bad
      for a in good: votes[T1[a]][T2[a-sh]]+=ok
  grown=dict(base)
  for p,c in votes.items():
    m=c.most_common(2)
    if p not in grown and (len(m)<2 or m[1][1]<=m[0][1]*.25): grown[p]=m[0][0]
  if grown==name: break
  name=grown
name=base
out=[]; new=ch=same=conf=0
for p,c in votes.items():
  n,k=c.most_common(1)[0]
  if len(c)>1 and c.most_common(2)[1][1]>k*.5: conf+=1; continue
  if p in name and name[p]==n: same+=1; continue
  if p in name: ch+=1
  else: new+=1
  out.append((p,n,k,name.get(p,''),'settled' if p in sure else ''))
with open(R/'work/table-names.tsv','w') as f: f.write('pc_address\tname\tvotes\tname_before\tbefore_was\n'); [f.write(f'{p:08x}\t{n}\t{k}\t{b}\t{w}\n') for p,n,k,b,w in sorted(out)]
print('prototype table entries',len(T2),'PC table entries',len(T1),'tables laid side by side',used,'entries agreeing',agree,'disagreeing',dis); print('names confirmed',same,'new',new,'different',ch,'unclear',conf)
print('against names settled by finished work:',[x for x in out if x[4]][:12])
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
