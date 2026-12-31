"""Turn the PS2 E3 prototype's debug data into one set of types and a list of function signatures.
Usage: python3 -I tools/ps2_types.py      Writes, in work/typed/:
  ps2_types.h     every structure, union, enum and function pointer as C, with the PS2 offsets and sizes in comments
  ps2_types.json  the same for the other tools
  ps2_signatures.tsv   one line per prototype function: address, name, file, return type, parameters
How equal names are handled: two descriptions are one type only when everything in them is equal (field names, offsets, sizes and,
through every pointer, the field types). A name that really has different shapes gets one type per shape, called Name__1, Name__2...,
and every signature and field uses the shape of its own source file. An empty description (declared, never described in that file) is
joined to the full one. Nameless types get a name from where they are used (sgLight has a nameless 'u' -> sgLight_u_t)."""
import sys,pathlib; sys.path.insert(0,str(pathlib.Path(__file__).resolve().parent)); from setup import need; need('original/ps2-e3-prototype/SLUS_208.73')
import sys,json,re,collections,pathlib
R=pathlib.Path(__file__).resolve().parent.parent; sys.path.insert(0,str(R/'tools'))
from ps2_dwarf import Dwarf
FT={1:'char',2:'signed char',3:'unsigned char',4:'short',5:'short',6:'unsigned short',7:'int',8:'int',9:'unsigned int',0xa:'__int64',0xb:'__int64',0xc:'unsigned __int64',0xe:'float',0xf:'double',0x14:'void',0xa510:'u128'}
FS={'char':1,'signed char':1,'unsigned char':1,'short':2,'unsigned short':2,'int':4,'unsigned int':4,'__int64':8,'unsigned __int64':8,'float':4,'double':8,'void':0,'u128':16}
def ctype(t,n=''):
  """A type and a name as C text."""
  k=t[0]
  if k in 'ft': return (t[1]+' '+n).rstrip()
  if k=='p': return ctype(t[1],('*'+n) if t[1][0] not in('a','fn') else f'(*{n})')
  if k=='a': return ctype(t[2],f'{n}[{t[1]}]')
  return ctype(t[1],n+'('+(', '.join(ctype(x) for x in t[2]))+')')
def main():
  D=Dwarf(R/'original/ps2-e3-prototype/SLUS_208.73'); E=D.E; OUT=R/'work/typed'; OUT.mkdir(exist_ok=True)
  T=[e for e in E.values() if e['tag'] in('struct','union','enum','array','subtype')]; anon=lambda e:e['name'][0]=='@'
  full=collections.defaultdict(list); [full[e['name']].append(e['pos']) for e in T if e['tag'] in('struct','union') and e['kids']]
  red={e['pos']:full[e['name']][0] for e in T if e['tag'] in('struct','union') and not e['kids'] and full.get(e['name'])}   # empty -> full
  cls={e['pos']:0 for e in T}
  def rk(r):
    if r is None: return ('f',0x14)
    return ('u',cls[red.get(r[1],r[1])]) if r[0]=='u' else r if r[0]=='f' else (r[0],rk(r[1])) if r[0]!='r' else ('p',rk(r[1]))
  def sig(e):
    t=e['tag']; nm='' if t in('array','subtype') or anon(e) else e['name']
    if t=='enum': return (t,nm,e['size'],tuple(D.enum(e)))
    if t=='array': d,r=D.dims(e); return (t,tuple(d),rk(r))
    if t=='subtype': return (t,rk(e['type']),tuple(rk(k['type']) for k in e['kids']))
    return (t,nm,e['size'],tuple((m['name'],D.loc(m)[1],m.get('bitoff'),m.get('bitsize'),rk(m['type'])) for m in e['kids']))
  n=0
  while 1:   # start with 'all equal' and split until nothing splits any more
    ids={}; cls={e['pos']:ids.setdefault(sig(e),len(ids)) for e in T}
    if len(ids)==n: break
    n=len(ids)
  rep={}; files=collections.defaultdict(set); cu=lambda e:e['parent']['name'] if e['parent'] else '?'
  for e in T:
    if e['pos'] not in red: rep.setdefault(cls[e['pos']],e)
    files[cls[red.get(e['pos'],e['pos'])]].add(cu(e))
  # names
  shapes=collections.defaultdict(list); [shapes[e['name']].append(c) for c,e in rep.items() if e['tag'] in('struct','union','enum') and not anon(e)]
  name={}; [name.update({c:nm if len(cs)==1 else f'{nm}__{i+1}'}) for nm,cs in shapes.items() for i,c in enumerate(cs)]; used=set(name.values())
  def leaf(r):
    while r and r[0]!='u' and r[0]!='f': r=r[1]
    if r and r[0]=='u':
      e=E[red.get(r[1],r[1])]
      if e['tag']=='array': return leaf(D.dims(e)[1])
      if e['tag'] in('struct','union','enum'): return cls[e['pos']]
  def give(c,nm):
    if c is None or c in name: return
    q=nm; i=2
    while q in used: q=f'{nm}{i}'; i+=1
    name[c]=q; used.add(q)
  owners=collections.defaultdict(set)
  for c,e in rep.items():
    if e['tag'] in('struct','union') and not anon(e): [owners[leaf(m['type'])].add(e['name']) for m in e['kids']]
  for c,ow in sorted(owners.items(),key=lambda t:str(t[0])):   # a nameless type that many structures share is named by its fields
    if c is not None and c not in name and len(ow)>3 and rep[c]['tag']!='enum': give(c,'any_'+'_'.join(m['name'] for m in rep[c]['kids'][:4]))
  while 1:   # name the nameless by their first named owner; repeat, since owners get names on the way
    b=len(name)
    for c,e in sorted(((c,e) for c,e in rep.items() if e['tag'] in('struct','union') and c in name),key=lambda t:name[t[0]]):
      for m in e['kids']: give(leaf(m['type']),re.sub(r'_t$','',name[c])+'_'+m['name'].strip('_@')+'_t')
    if len(name)==b: break
  for e in E.values():
    if e['tag'] in('gvar','lvar','param'): give(leaf(e['type']),re.sub(r'\W','_',e['name'])+'_t') if 'name' in e else None
  for c,e in rep.items():
    if e['tag'] in('struct','union','enum'): give(c,f'nameless_{c}')
  def conv(r):
    if r is None: return ['f','void']
    if r[0]=='f': return ['f',FT[r[1]]]
    if r[0] in 'cv': return conv(r[1])
    if r[0] in 'pr': return ['p',conv(r[1])]
    e=E[red.get(r[1],r[1])]
    if e['tag']=='array':
      d,x=D.dims(e); t=conv(x)
      for k in reversed(d): t=['a',k,t]
      return t
    if e['tag']=='subtype': return ['fn',conv(e['type']),[conv(k['type']) for k in e['kids'] if k['tag']=='param']]
    return ['t',name[cls[e['pos']]]]
  types={}
  for c,e in rep.items():
    if e['tag'] not in('struct','union','enum'): continue
    x={'kind':e['tag'],'size':e['size'],'files':sorted(files[c]),'nameless':anon(e)}
    if e['tag']=='enum': x['values']=D.enum(e)
    else: x['members']=[[D.loc(m)[1],m['name'],conv(m['type'])]+([m['bitoff'],m['bitsize'],m.get('size',0)] if 'bitsize' in m else []) for m in e['kids']]
    types[name[c]]=x
  sigs=[]; seen=set()
  for e in E.values():
    if e['tag'] in('func','sfunc') and e['lo'] not in seen:
      seen.add(e['lo']); sigs.append({'address':f"{e['lo']:08x}",'name':e['name'],'file':e['parent']['name'],'static':e['tag']=='sfunc','ret':conv(e['type']),'params':[[k.get('name',''),conv(k['type'])] for k in e['kids'] if k['tag']=='param']})
  # globals: name -> type, for the readers of the header
  gl=[{'address':f'{D.loc(e)[1]:08x}','name':e['name'],'file':e['parent']['name'],'type':conv(e['type'])} for e in E.values() if e['tag'] in('gvar','lvar') and D.loc(e) and D.loc(e)[0]=='mem' and e['parent'] and e['parent']['tag']=='unit']
  json.dump({'types':types,'functions':sigs,'globals':gl},open(OUT/'ps2_types.json','w'),indent=0)
  with open(OUT/'ps2_types.h','w') as f:
    f.write('/* Types of the PS2 E3 prototype, made by tools/ps2_types.py from its debug data. PS2 offsets and sizes. Not the PC layout: see pc_types.h. */\n')
    f.write(header(types,True))
  with open(OUT/'ps2_signatures.tsv','w') as f:
    f.write('ps2_address\tname\tfile\tscope\tsignature\n')
    for s in sigs: f.write(f"{s['address']}\t{s['name']}\t{s['file']}\t{'static' if s['static'] else 'global'}\t{proto(s)}\n")
  K=collections.Counter(x['kind'] for x in types.values()); print('types',len(types),dict(K),'of',sum(e['tag'] in('struct','union','enum') for e in T),'descriptions; functions',len(sigs),'globals',len(gl))
  print('names with several shapes:',{k:[(name[c],rep[c]['size'],len(files[c])) for c in v] for k,v in shapes.items() if len(v)>1})
def proto(s,nm=None): return ctype(s['ret'],(nm or s['name'])+'('+(', '.join(ctype(t,n) for n,t in s['params']) or 'void')+')')
def body(types,nm):
  """The members of a structure as C, with members that share memory put in unions named u_<offset>."""
  x=types[nm]
  if x['kind']=='union': return [('m',m) for m in x['members']]
  M=x['members']; out=[]; i=0; end=0
  sz=lambda m:max(tsize(types,m[2]),1)
  while i<len(M):
    m=M[i]; 
    if len(m)>3: out.append(('m',m)); i+=1; continue
    # a later member starting before this one ends means both live in one union
    lo=m[0]; hi=lo+sz(m); j=i+1
    while j<len(M) and len(M[j])==3 and M[j][0]<hi: hi=max(hi,M[j][0]+sz(M[j])); lo=min(lo,M[j][0]); j+=1
    if j==i+1: out.append(('m',m)); i=j; continue
    arms=[]; 
    for q in M[i:j]:
      if arms and q[0]>=arms[-1][-1][0]+sz(arms[-1][-1]): arms[-1].append(q)
      else: arms.append([q])
    out.append(('u',lo,hi-lo,arms)); i=j
  return out
def tsize(types,t):
  k=t[0]
  return FS[t[1]] if k=='f' else types[t[1]]['size'] if k=='t' else 4 if k=='p' else t[1]*tsize(types,t[2]) if k=='a' else 4
def order(types):
  """Names in an order where everything held by value comes first."""
  done=[]; st={}
  def go(n):
    if st.get(n): return
    st[n]=1
    for m in types[n].get('members',[]):
      t=m[2]
      while t[0]=='a': t=t[2]
      if t[0]=='t': go(t[1])
    done.append(n)
  for n in sorted(types): go(n)
  return done
def header(types,comments):
  o=['typedef struct { unsigned int w[4]; } u128;']; O=order(types)
  o+=[f"typedef {types[n]['kind']} {n} {n};" for n in O if types[n]['kind']!='enum']
  en=[n for n in O if types[n]['kind']=='enum']; seen=set()
  for n in en:
    v=[]
    for k,x in types[n]['values']: v.append(f'{k if k not in seen else n+"__"+k} = {x}'); seen.add(k)
    o.append(f"/* {types[n]['size']} byte(s) in the PS2 build */ typedef enum {n} {{ {', '.join(v)} }} {n};")
  for n in O:
    x=types[n]
    if x['kind']=='enum': continue
    fl=x['files']; o.append(f"\n{x['kind']} {n} {{ /* {x['size']:#x} bytes; "+(', '.join(q.replace('F:\\E3\\','').replace('\\','/') for q in fl[:3]))+(f' and {len(fl)-3} more' if len(fl)>3 else '')+' */')
    line=lambda m,ind:f"{ind}{ctype(m[2],m[1])}{' : %d'%m[4] if len(m)>3 else ''}; /* {m[0]:x} */"
    for b in body(types,n):
      if b[0]=='m': o.append(line(b[1],'  '))
      else:
        o.append('  union {'); [o.append(line(a[0],'    ') if len(a)==1 else '    struct {\n'+'\n'.join(line(q,'      ') for q in a)+f'\n    }} s{k};') for k,a in enumerate(b[3])]; o.append(f'  }} u_{b[1]:x}; /* {b[1]:x} */')
    o.append('};')
  return '\n'.join(o)+'\n'
if __name__=='__main__': main()
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
