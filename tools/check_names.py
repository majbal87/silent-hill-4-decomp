"""Second, independent check of names.tsv: offsets inside data structures, which match_names.py never looks at.
For each named function, is the chosen prototype function a better fit than its 5 neighbours on each side?
Usage: python3 -I check_names.py <project folder> [names file, default work/names.tsv]   Writes <names file>-check.tsv (rank 1 = best fit)."""
import sys
if __name__=='__main__' and len(sys.argv)<2: sys.exit(__doc__)
import sys,csv,collections,math
R=sys.argv[1]; NF=sys.argv[2] if len(sys.argv)>2 else R+'/work/names.tsv'
def load(p,k):
  F={}
  for l in open(p):
    t=l.rstrip('\n').split('\t'); F[int(t[0],16)]={int(x[2:],16) for x in t[1:] if x[:2]==k and not x.startswith('n:EXT') and 8<=int(x[2:],16)<0x4000}
  return F
P=load(R+'/work/pc/refs.tsv','o:'); Q=load(R+'/work/ps2/refs.tsv','o:'); QL=list(Q); QI={a:i for i,a in enumerate(QL)}
df=collections.Counter(x for s in Q.values() for x in s); w=lambda x:math.log(len(Q)/(1+df[x]))
def fit(a,b):
  u=sum(w(x) for x in a|b); return sum(w(x) for x in a&b)/u if u else 0
T=collections.defaultdict(collections.Counter); out=[]
for r in csv.DictReader(open(NF),delimiter='\t',quoting=3):
  p,q=int(r['pc_address'],16),int(r['ps2_address'],16)
  if q not in Q: T['level function']['no code to compare']+=1; continue
  if len(Q[q])<4 or len(P[p])<4: T[r['why']]['too little data']+=1; continue
  if q not in QI: T['level function']['too little data']+=1; continue
  i=QI[q]; f=fit(P[p],Q[q]); o=[fit(P[p],Q[QL[j]]) for j in range(max(0,i-5),min(len(QL),i+6)) if j!=i]
  k=1+sum(x>f for x in o); T[r['why']]['best' if k==1 else 'second' if k==2 else 'worse']+=1; out.append((r['pc_address'],r['name'],r['why'],r['score'],k,f'{f:.2f}',f'{max(o):.2f}'))
with open(NF.replace('.tsv','-check.tsv'),'w') as h:
  h.write('pc_address\tname\twhy\tscore\trank\tfit\tbest_neighbour\n'); [h.write('\t'.join(map(str,x))+'\n') for x in out]
tot=sum(T.values(),collections.Counter()); print('ALL',dict(tot)); [print(k,dict(v)) for k,v in sorted(T.items(),key=lambda t:-sum(t[1].values()))[:14]]
print('doubtful',[x for x in out if x[4]>2][:12])
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
