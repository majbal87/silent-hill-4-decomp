"""pc.py addr...|name...: Ghidra's text (typed, if it was made) with names and constants filled in (reading aid)"""
import sys
if __name__=='__main__' and len(sys.argv)<2: sys.exit(__doc__)
import sys,pathlib; sys.path.insert(0,str(pathlib.Path(__file__).resolve().parent.parent)); from setup import need; need('work/sh4.exe','work/names2.tsv','work/symbols.tsv')
import sys,re,csv,pathlib,struct
sys.path.insert(0,str(pathlib.Path(__file__).resolve().parent)); from rd import rd,R
names={}
for r in csv.DictReader(open(R/'work/names2.tsv'),delimiter='\t',quoting=3): names[r['pc_address'].lower().replace('0x','').zfill(8)]=r['name']
for f in (R/'names').glob('*.tsv'):
  for r in csv.DictReader(open(f),delimiter='\t',quoting=3): names[r['pc_address'].lower().replace('0x','').zfill(8)]=r['name']
for f in (R/'src').rglob('*.c'):
  for a,n in re.findall(r'//\s*PC(?:-EDITED)? 0x([0-9a-fA-F]+)[^\n]*\n[^\n(]*?([\w:~]+)\s*\(',f.read_text(errors='replace')): names[a.lower().zfill(8)]=n
syms={}
p=R/'work/symbols.tsv'
for l in open(p).read().split('\n')[1:]:
  c=l.split('\t')
  if len(c)>1:
    for x,y in ((c[0],c[1]),(c[1],c[0])):
      if re.fullmatch(r'(0x)?[0-9a-f]{6,8}',x): syms[x.replace('0x','').zfill(8)]=y
inv={n:a for a,n in names.items()}
def con(m):
  a=int(m[1],16)
  if '%08x'%a in syms: return syms['%08x'%a]
  if 0x5b7000<=a<0x5d4300 or a==0x5ce064:
    v=struct.unpack('<f',rd(a,4))[0]; d=struct.unpack('<d',rd(a,8))[0]
    return '%.9gf'%v
  return m[0]
if __name__=='__main__':
  for w in sys.argv[1:]:
    a=w.lower().replace('0x','').zfill(8)
    if a not in names and w in inv: a=inv[w]
    p=next((x for x in (R/f'work/typed2/c/{a}.c',R/f'work/pc/c/{a}.c') if x.exists()),None)   # with the prototype's types if tools/typed_text.sh has run
    t=p.read_text() if p else '(none: python3 -I tools/setup.py --ghidra makes it)'
    t=re.sub(r'(?:thunk_)?FUN_([0-9a-f]{8})',lambda m:names.get(m[1],m[0]),t)
    t=re.sub(r'_?DAT_([0-9a-f]{8})',con,t)
    t=re.sub(r'/\*.*?\*/','',t,flags=re.S); t=re.sub(r'\n\s*\n+','\n',t)
    print('//',a,names.get(a)); print(t)
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
