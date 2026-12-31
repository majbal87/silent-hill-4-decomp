"""Two checks of the type headers.
1. The game's own compiler reads pc_types.h, and every size and offset it works out must be the one in pc_types.json.
2. Every structure of the prototype's text form (original/ps2-e3-prototype/dwarf2cpp, made by somebody else's tool) must have the
   same field names, in the same order, as ps2_types.json.
Usage: python3 -I tools/check_header.py"""
import sys,os,re,json,subprocess,pathlib,collections
R=pathlib.Path(__file__).resolve().parent.parent; O=R/os.environ.get('TYPED','work/typed'); import sys; sys.path.append(str(R/'tools')); from setup import need; need(os.environ.get('TYPED','work/typed')+'/pc_types.json'); PC=json.load(open(O/'pc_types.json'))['types']; T=json.load(open(O/'ps2_types.json'))['types']
c=['#include "../pc_types.h"','#define OFF(t,m) ((int)&((t*)0)->m)']; want=[]; k=0
for n,x in PC.items():
  if x['kind']=='enum': continue
  if x['size']: c.append(f'char a{k}[sizeof({n})=={x["size"]}?1:-1];'); k+=1
  for m in x['members']: c.append(f'char a{k}[OFF({n},{m[1]})=={m[0]}?1:-1];'); k+=1
(O/'hdr').mkdir(exist_ok=True); (O/'hdr/check.c').write_text('\n'.join(c)+'\n'); CL=next(p for p in (R/'toolchain/msvc7.0/Bin').iterdir() if p.name.lower()=='cl.exe')
q=subprocess.run([R/'toolchain/wibo/wibo',CL,'/nologo','/c','/w',f"/Fo{(O/'hdr/check.obj').relative_to(R)}",str((O/'hdr/check.c').relative_to(R))],cwd=R,capture_output=True,text=True,errors='replace'); e=[l for l in q.stdout.splitlines() if 'error' in l]
print(f'compiler: {k} sizes and offsets,',len(e),'errors',e[:4])
bad=[]; n=miss=0; seen=set()
for p in sorted((R/'original/ps2-e3-prototype/dwarf2cpp').rglob('*')):
  if not p.is_file(): continue
  for m in re.finditer(r'^(?:struct|union) (\w+)\n\{\n(.*?)^\};',p.read_text(errors='replace'),re.S|re.M):
    if m[1].startswith('_anon') or m[1] in seen: continue
    F=[re.search(r'\(\*(\w+)|(\w+)(?:\[\w*\])*(?: *: *\d+)?;$',l.strip()) for l in re.sub(r'\bunion\b|\bstruct\b','',m[2]).splitlines() if l.strip() and l.strip() not in('{','}','};')]
    F=[f[1] or f[2] for f in F if f]; seen.add(m[1]); v=[x for q,x in T.items() if re.sub(r'__\d+$','',q)==m[1]]
    if not v: miss+=1; continue
    n+=1; ok=any([q[1] for q in x.get('members',[])]==F for x in v) or not F
    if not ok: bad.append((m[1],[q[1] for q in v[0]['members']][:6],F[:6]))
print('text form:',n,'structures compared,',len(bad),'differ,',miss,'not found',bad[:4])
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
