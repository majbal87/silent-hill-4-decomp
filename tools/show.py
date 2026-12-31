"""Everything known about one function, or the list of a whole source file.
Usage: python3 -I tools/show.py EnemyObjChara | 0045cbb0       the function: prototype's listing, Ghidra's text, the game's instructions
       python3 -I tools/show.py en_common.c                    the file: its functions in the order to write them, with addresses
Names come from the // PC lines in src/ and from names/*.tsv; for what stands in neither, from work/names2.tsv (guesses with a probability). Write a file's functions in the prototype's SOURCE order; the compiler
itself puts them in the PC's order (it writes them out in rounds, callees first)."""
import sys
if __name__=='__main__' and len(sys.argv)<2: sys.exit(__doc__)
import sys,pathlib; sys.path.insert(0,str(pathlib.Path(__file__).resolve().parent)); from setup import need,sizes; need('work/names2.tsv','work/ps2/functions.tsv')
import sys,csv,re,subprocess,pathlib
R=pathlib.Path(__file__).resolve().parent.parent; rd=lambda p:list(csv.DictReader(open(R/p),delimiter='\t',quoting=3))
w=sys.argv[1]; N=rd('work/names2.tsv')
# names settled by finished source and by names/*.tsv come before the guesses
fixed={}
for t in sorted((R/'names').glob('*.tsv')):
  for r in csv.DictReader(open(t),delimiter='\t',quoting=3): fixed[r['pc_address']]=(r['name'],'settled: '+(r.get('why') or ''))
for f in [*(R/'src').rglob('*.c'),*(R/'src').rglob('*.cpp')]:
  for a,n in re.findall(r'//\s*PC(?:-EDITED)? 0x([0-9a-fA-F]+)[^\n]*\n[^\n(]*?([\w:~]+)\s*\(',f.read_text(errors='replace')): fixed[a.lower().zfill(8)]=(n,'finished: '+str(f.relative_to(R)))
P2={}
for r in rd('work/ps2/functions.tsv'): P2.setdefault(r['name'],[]).append(r)
N=[r for r in N if r['pc_address'] not in fixed and r['name'] not in {n for n,_ in fixed.values()}]
for a,(n,y) in fixed.items():
  q=P2.get(n,[]); N.append(dict(pc_address=a,name=n,why=y,score='1.00',file=q[0]['file'] if len(q)==1 else '',ps2_address=f"{int(q[0]['address'],16):08x}" if len(q)==1 else '0'))
by={r['pc_address']:r for r in N}; size={f'{a:08x}':z for a,z in sizes().items()}
proven={r['address'] for r in rd('work/auto/proven.tsv') if r['result']=='proven'} if (R/'work/auto/proven.tsv').exists() else set()
done={a.lower().replace('0x',''):str(f.relative_to(R)) for f in (R/'src').rglob('*.c') for a in re.findall(r'// PC(?:-EDITED)? (0x[0-9a-fA-F]+)',f.read_text())}
D=R/'original/ps2-e3-prototype/dwarf2cpp'
listing=lambda f:D/f.replace('F:\\','').replace('\\','/')
st=lambda a:'done: '+done[a] if a in done else 'raw text identical' if a in proven else ''
if w.endswith('.c'):
  q=[r for r in rd('work/ps2/functions.tsv') if r['file'].lower().endswith('\\'+w.lower())]; m={r['ps2_address']:r for r in N if r['file'].lower().endswith('\\'+w.lower())}
  if not q: sys.exit('no such file in the prototype')
  print(q[0]['file'],'\nlisting with types:',listing(q[0]['file']).relative_to(R),f"\n{len(m)} of the prototype's {len(q)} functions have a PC address\n")
  for r in sorted(q,key=lambda r:int(r['address'],16)):
    p=m.get(f"{int(r['address'],16):08x}"); print(f"{p['pc_address'] if p else '   -    '} {size.get(p['pc_address'],0) if p else 0:5} bytes  p={p['score'] if p else '-   '}  {r['name']:44} {st(p['pc_address']) if p else 'not found on the PC (inlined, removed or not matched)'}")
  sys.exit()
r=by.get(w.lower().replace('0x','').zfill(8)) or next((x for x in N if x['name']==w),None); a=r['pc_address'] if r else w.lower().replace('0x','').zfill(8)
if a not in size:   # not in Ghidra's list: show it up to the next known function
  import bisect; S=sorted(int(x,16) for x in size); n=int(a,16); k=bisect.bisect_right(S,n); size[a]=S[k]-n if k<len(S) else 256; print('not in Ghidra\'s list of functions; shown up to the next known one')
print(f"PC {a}, {size[a]} bytes, {r['name']+' in '+r['file']+' (p='+r['score']+', '+r['why']+')' if r else 'no name'}  {st(a)}")
if r:
  t=listing(r['file']).read_text(errors='replace') if r['file'] else ''; m=re.search(r'// Start address: 0x%x\n(.*?\n}\n)'%int(r['ps2_address'],16),t,re.S)
  print('\n--- the prototype\'s listing (types and local variables are the developers\')\n'+re.sub(r'\t// (Line \d+), Address: \w+, (Func Offset: \w+)',r'\t// \1, \2',m[1]) if m else '\n(no listing found)')
q=next((x for x in (R/f'work/typed2/c/{a}.c',R/f'work/pc/c/{a}.c') if x.exists()),None); t=q.read_text() if q else '(none: python3 -I tools/setup.py --ghidra makes it)'; typed=bool(q) and 'typed2' in str(q); t=re.sub(r'FUN_([0-9a-f]{8})',lambda m:by[m[1]]['name'] if m[1] in by else m[0],t)
print('\n--- Ghidra\'s text'+(' with the prototype\'s types where they were checked against the PC code (work/typed2; the other fields stay plain)' if typed else '')+', called functions named\n'+re.sub(r'\n\s*\n','\n',t))
s=int(a,16); o=subprocess.run(['xcrun','llvm-objdump','-d','--no-show-raw-insn','--x86-asm-syntax=intel',f'--start-address={s}',f'--stop-address={s+size[a]}','work/sh4.exe'],cwd=R,capture_output=True,text=True).stdout.split('\n')[6:]
print('--- the game\'s instructions'); 
for l in o:
  m=re.search(r'\b(call|jmp)\s+0x([0-9a-f]+)',l); n=by.get(m[2].zfill(8)) if m else None; print(re.sub(r'\s*<.*?>','',l).replace('\t',' ')+(f"   ; {n['name']}" if n else ''))
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
