"""The tables of a level's events, prototype beside PC. The prototype's file does not hold the levels' code or data, but its relocation lists do say
which function (or message, or file list) every word of every _EventDriver points to. The PC's tables stand in the same order, file by file.
Usage: python3 -I tools/drivers.py forest            the prototype's drivers of a level: name, then what each field points to
       python3 -I tools/drivers.py forest 4de170 4e10f0   and the PC's drivers in this range of its data, with the names known so far
Fields: trgchk init exec draw end | file | val0..3; a dot is 0 (or a plain number: the relocation lists do not show those)."""
import sys
if __name__=='__main__' and len(sys.argv)<2: sys.exit(__doc__)
import sys,pathlib; sys.path.insert(0,str(pathlib.Path(__file__).resolve().parent)); from setup import need; need('original/ps2-e3-prototype/SLUS_208.73','work/sh4.exe','work/names2.tsv')
import struct,sys,csv,pathlib,re
R=pathlib.Path(__file__).resolve()
while not (R/'tools').is_dir(): R=R.parent
rd=lambda p:list(csv.DictReader(open(R/p),delimiter='\t',quoting=3))
el=(R/'original/ps2-e3-prototype/SLUS_208.73').read_bytes(); pc=(R/'work/sh4.exe').read_bytes(); u=lambda b,f,o:struct.unpack_from('<'+f,b,o)
sho=u(el,'I',32)[0]; S=[u(el,'10I',sho+40*i) for i in range(u(el,'H',48)[0])]; sn=lambda o:el[o:el.index(b'\0',o)].decode('latin1'); N=[sn(S[u(el,'H',50)[0]][4]+x[0]) for x in S]
sym=S[N.index('.symtab')]; st=S[sym[6]][4]; Y=[u(el,'IIIBBH',sym[4]+16*i) for i in range(sym[5]//16)]
lv=sys.argv[1]
def ps2():
  out=[]
  for k,(x,n) in enumerate(zip(S,N)):
    if n!=('.relmain' if lv=='main' else f'.relo_{lv}.bin'): continue
    t=x[7]
    T={}
    for i in range(x[5]//8):
      o,inf=u(el,'II',x[4]+8*i); y=Y[inf>>8]
      if inf&255==2: T[o]=sn(st+y[0])
    obj=sorted((y[1],y[2],sn(st+y[0]),y[5]) for y in Y if y[3]&15==1 and y[2]==44 and y[5]==t)
    base=S[t][3]
    for a,z,nm,_ in obj: out.append((nm,[T.get(a+4*j) or T.get(a-base+4*j) for j in range(11)]))
  return out
LV=[n[6:-4] for n in N if n.startswith('.relo_')]
if lv not in LV+['main']: sys.exit('levels of the prototype: '+' '.join(LV)+' main')
if '--sections' in sys.argv: print([(i,n,hex(x[3]),x[5],x[7]) for i,(x,n) in enumerate(zip(S,N)) if 'relo' in n or i<40][:80]); sys.exit()
for nm,f in ps2():
  if nm.startswith('@') or not any(f[1:6]): continue
  print(f"{nm:44} {' '.join(x or '.' for x in f[1:6])} | {f[6] or '.'} | {' '.join(x or '.' for x in f[7:])}")
if len(sys.argv)>3:
  name={int(r['pc_address'],16):r['name']+'?' for r in rd('work/names2.tsv')}
  for t in sorted((R/'names').glob('*.tsv')):
    for r in rd(t): name[int(r['pc_address'],16)]=r['name']
  for f in (R/'src').rglob('*.c'):
    for a,n in re.findall(r'//\s*PC(?:-EDITED)? (0x[0-9a-fA-F]+)[^\n]*\n[^\n(]*?(\w+)\s*\(',f.read_text(errors='replace')): name[int(a,16)]=n
  name[0x44bdd0]='<returns 1>'; name[0x401000]='<empty>'
  lo,hi=int(sys.argv[2],16),int(sys.argv[3],16); w=lambda a:u(pc,'I',a-0x5d5000+1911296)[0]; code=lambda v:0x401000<=v<0x575000; data=lambda v:0x5d5000<=v<0x6a8000
  print('\n---- PC'); a=0x5d5000; hi_=0x6a7000; nn=lambda v:name.get(v,'%x'%v) if v else '.'
  while a+44<=hi_:
    f=[w(a+4*j) for j in range(11)]
    if f[0]<4000 and all(v==0 or code(v) for v in f[1:6]) and (f[6]==0 or data(f[6])) and (f[2] or f[3]) and all(v==0 or data(v) or v<0x10000 or v>0xf0000000 or code(v) for v in f[7:]):
      if any(lo<=v<hi for v in f[1:6]): print(f"{a:06x} {f[0]:5} {' '.join(map(nn,f[1:6]))} | {nn(f[6])} | {' '.join(nn(v) if data(v) or code(v) else str(v) for v in f[7:])}")
      a+=44
    else: a+=4
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
