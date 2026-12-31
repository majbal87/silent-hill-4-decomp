"""Makes tools/blocks.tsv: where the game has the block of variables of each file at which nothing in the code points. tools/match.py uses it.
Usage: SH4_LINK=<name> python3 -I tools/link/ready.py src   (the link gives the places)
       python3 -I tools/match.py                            (writes work/noplace.tsv: what it could not place)
       SH4_LINK=<name> python3 -I tools/make_blocks.py
Only blocks whose first variable and place the link knows are taken; match.py then compares every byte, so a wrong place shows at once."""
import collections,os,pathlib
R=pathlib.Path(__file__).resolve().parent.parent; W=R/('work/link'+('-'+os.environ['SH4_LINK'] if os.environ.get('SH4_LINK') else ''))
import sys; sys.path.append(str(R/'tools')); from setup import need; need('work/noplace.tsv')
old=[l.split('\t') for l in (R/'tools/blocks.tsv').read_text().splitlines() if l.startswith('src/')] if (R/'tools/blocks.tsv').exists() else []
N=collections.OrderedDict(((f,k),(0,n)) for f,k,n,a in old)
for l in (R/'work/noplace.tsv').read_text().splitlines():
    f,k,n,v,z=l.split('\t')
    if k!='.bss' and ((f,k) not in N or int(v)<N[(f,k)][0]): N[(f,k)]=(int(v),n)
L=collections.defaultdict(list)
for l in open(W/'layout.tsv'):
    c=l.rstrip('\n').split('\t')
    if c[2] in('.data','.rdata') and c[3]=='held': L[(c[6],c[2])].append((int(c[0],16),c[8].split(' .. ')[0]))
out=[]; left=[]
for (f,k),(v,n) in sorted(N.items()):
    r=[a for a,first in L.get((f,k),[]) if v==0 and first.lstrip('_')==n.lstrip('_')]
    if len(r)==1: out.append(f'{f}\t{k}\t{n}\t{r[0]:#010x}')
    else: left.append(f'{f} {k} {n}')
(R/'tools/blocks.tsv').write_text('# Made by tools/make_blocks.py: where the game has the block of variables of a file when nothing in the code points at any of them.\n# The place is the link\'s (order of the files, sizes); tools/match.py compares the whole block there.\nfile\tsection\tfirst variable\taddress\n'+'\n'.join(out)+'\n')
print(len(out),'blocks,',len(left),'without a place:',*left[:20],sep='\n   ')
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
