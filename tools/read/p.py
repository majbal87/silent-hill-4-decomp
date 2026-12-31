"""p.py name...: the prototype's code by line number, squeezed: one text line per source line, moves of registers and vectors left out"""
import sys
if __name__=='__main__' and len(sys.argv)<2: sys.exit(__doc__)
import sys,subprocess,re,pathlib
R=pathlib.Path(__file__).resolve().parents[2]
for w in [x for x in sys.argv[1:] if x!='-s']:
  t=subprocess.run(['python3','-I','tools/ps2_lines.py',w],cwd=R,capture_output=True,text=True).stdout.split('\n')
  cur=None; out=[]; head=True
  consts={}
  for l in t:
    m=re.match(r'^\s{0,5}(\d+)?\s+([0-9a-f]+) (\w[\w.]*) ?(.*)$',l)
    if not m or (head and not m[1] and '\t' in l): print(l.rstrip()) if l.strip() and head else None; continue
    head=False
    ln,off,op,a=m[1],m[2],m[3],m[4]
    if op in('nop',): continue
    if op in('sq','lq','sd','ld') and re.match(r'[sr][0-9a], 0x[0-9a-f]*\(sp\)',a): continue
    if op=='addiu' and a.startswith('sp, sp'): continue
    if op=='swc1' and re.match(r'f2\d, .*\(sp\)',a): continue
    if op=='cop2':
      v=a.strip(); q=v[-2:]; full=int(v,16)
      n={'a8':'vadd','ac':'vsub','98':'vscale','aa':'vmul','ae':'vcross','ad':'vmax'}.get(q)
      fn=full&0x3f
      if v=='0x4a0603bd': n='vsqrt(len)'
      if v=='0x4a6603be': n='vrsqrt(normalize)'
      if v=='0x4bc73188': n='vlerp'
      if not n or v.startswith('0x4bc421aa') : continue
      s=n
    else: s=op+' '+a
    if '-s' in sys.argv and (op in('mtc1','nop') or op=='jr' or re.match(r'(move|li) ',s) and 0): continue
    s=s.replace('addiu ','add ').replace('zero','0')
    m2=re.match(r'lui (\w+), 0x([0-9a-f]+)$',s)
    if ln: out.append((ln,[]))
    if not out: out.append(('?',[]))
    if m2:
      import struct
      f=struct.unpack('<f',struct.pack('<I',int(m2[2],16)<<16))[0]; s+= ' {%g}'%f
    if op in('lqc2','sqc2','qmfc2','mfc1'): 
      if op in('lqc2','sqc2') and 'sp' not in a: s=op+' '+a
      else:continue
    out[-1][1].append(off+': '+s)
  prev=None
  for ln,xs in out:
    xs=[re.sub(r'^[0-9a-f]+: ','',x) for x in xs] if '-s' in sys.argv else xs
    if xs: print(' %s | %s'%(ln if ln!=prev else '   ','; '.join(xs))); prev=ln
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
