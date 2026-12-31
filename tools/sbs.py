"""sbs.py file.c func...   side by side, ours | game; only differing regions with context (-a: all)"""
import sys
if __name__=='__main__' and len(sys.argv)<3: sys.exit(__doc__)
import sys,pathlib; sys.path.insert(0,str(pathlib.Path(__file__).resolve().parent)); from setup import need; need('toolchain','work/sh4.exe')
import os; ROOT=os.path.dirname(os.path.dirname(os.path.abspath(__file__)))+'/'
import subprocess,sys,re,pathlib,difflib
R=pathlib.Path(ROOT)
av=[a for a in sys.argv[1:] if a!='-a']; ALL='-a' in sys.argv
f=pathlib.Path(av[0]).resolve(); src=f.read_text()
per={n:int(a,16) for a,n in re.findall(r'//\s*PC(?:-EDITED)? (0x[0-9a-fA-F]+)[^\n]*\n[^\n(]*?(\w+)\s*\(',src)}
o=R/'build/7.0'/f.relative_to(R).with_suffix('.obj')
OD=['xcrun','llvm-objdump','-d','--no-show-raw-insn','--x86-asm-syntax=intel']
dis=subprocess.run(OD+['-r',str(o)],capture_output=True,text=True).stdout
def norm(L,base):
  out=[]
  for l in L:
    if 'IMAGE_REL' in l:
      s=l.split()[-1]
      if out and out[-1].startswith('call'): out[-1]='call X'
      elif out: out[-1]=re.sub(r'0x[0-9a-f]{6,}|0x0(?=\])|\b0x0$|(?<=, )0x0','G',out[-1],1)
      continue
    m=re.match(r'\s*([0-9a-f]+):\s*(.*)',l)
    if not m: continue
    t=re.sub(r'\s*<.*?>','',m[2]).replace('\t',' ').replace('dword ptr ','').strip()
    j=re.match(r'(j\w+|call)\s+(0x[0-9a-f]+)$',t)
    if j: t='call X' if j[1]=='call' else f'{j[1]} +{int(j[2],16)-base:x}'
    t=re.sub(r'0x(5[b-f]|6|e|f|13)[0-9a-f]{4,5}\b','G',t)
    out.append(t)
  return out
for n in av[1:] or per:
  m=re.search(r'\n([0-9a-f]+) <_'+n+r'(?:@\d+)?>:\n(.*?)(?=\n[0-9a-f]+ <_\w|\Z)',dis,re.S)
  if not m: print('no',n); continue
  body=re.sub(r'\n[0-9a-f]+ <\$L\w+>:','',m[2]); ours=norm(body.split('\n'),int(m[1],16))
  while ours and re.search(r'^(nop|int3)$',ours[-1]): ours.pop()
  a=per[n]; from setup import sizes; g=sizes().get(a,'')
  g=int(g or 200)
  game=norm(subprocess.run(OD+[f'--start-address={a}',f'--stop-address={a+g}',str(R/'work/sh4.exe')],capture_output=True,text=True).stdout.split('\n')[6:],a)
  print(f'--- {n}  ours {len(ours)} game {len(game)}')
  sm=difflib.SequenceMatcher(None,ours,game,autojunk=False)
  for tag,i1,i2,j1,j2 in sm.get_opcodes():
    if tag=='equal':
      L=ours[i1:i2]
      if not ALL and len(L)>6: L=L[:2]+[f'... {len(L)-4} same']+L[-2:]
      for x in L: print('   ',x)
    else:
      for k in range(max(i2-i1,j2-j1)):
        print('  *',(ours[i1+k] if i1+k<i2 else '').ljust(44),'|',game[j1+k] if j1+k<j2 else '')
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
