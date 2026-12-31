"""callers.py addr...: which named PC functions refer to addr, and what their PS2 twins call"""
import sys
if __name__=='__main__' and len(sys.argv)<2: sys.exit(__doc__)
import sys,pathlib; sys.path.insert(0,str(pathlib.Path(__file__).resolve().parent)); from setup import need; need('original/ps2-e3-prototype/SLUS_208.73','work/ps2/elf-symbols.txt','work/names2.tsv','work/ps2/functions.tsv','work/pc/refs.tsv')
import os; ROOT=os.path.dirname(os.path.dirname(os.path.abspath(__file__)))+'/'
import csv,re,sys,struct
R=ROOT
b=open(R+'original/ps2-e3-prototype/SLUS_208.73','rb').read(); u=lambda f,o:struct.unpack_from('<'+f,b,o)
sym={}
for l in open(ROOT+'work/ps2/elf-symbols.txt'):
  a,k,z,m=l.rstrip('\n').split(' ',3); a=int(a,16)
  if not m.startswith('.') and not m.startswith('_') and 'gcc2' not in m and '$' not in m: sym[a]=m
by={r['pc_address']:r for r in csv.DictReader(open(R+'work/names2.tsv'),delimiter='\t',quoting=3)}
sz={int(r['address'],16):int(r['size']) for r in csv.DictReader(open(R+'work/ps2/functions.tsv'),delimiter='\t',quoting=3)}
def ps2calls(a):
  c=b[a-0x100000+0x200:a-0x100000+0x200+sz.get(a,0)]; o=[]
  for i in range(0,len(c)-3,4):
    w=struct.unpack_from('<I',c,i)[0]
    if w>>26 in(2,3): o.append(sym.get((w&0x3ffffff)<<2,hex((w&0x3ffffff)<<2)))
  return o
refs=[l.rstrip('\n').split('\t') for l in open(R+'work/pc/refs.tsv')]
for q in sys.argv[1:]:
  q=q.zfill(8); print('##',q,by.get(q,{}).get('name'))
  for r in refs:
    n=sum(x.endswith(':'+q) for x in r[1:])
    if n:
      t=by.get(r[0]); print('  ',r[0],n,(t['name'],t['score'],ps2calls(int(t['ps2_address'],16))) if t else '?')
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
