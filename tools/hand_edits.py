"""Look for changes made to the finished program by hand: jumps from the game's code into the unused
space between library functions, where such edits were found (0x5a9350).
Usage: python3 -I tools/hand_edits.py"""
import sys,pathlib; sys.path.insert(0,str(pathlib.Path(__file__).resolve().parent)); from setup import need; need('work/sh4.exe','work/pc/functions.tsv')
import struct,csv,pathlib,bisect
R=pathlib.Path(__file__).resolve().parent.parent; b=(R/'work/sh4.exe').read_bytes(); T0=0x401000; code=b[512:512+0x1b5294]
F=sorted((int(r['address'],16),int(r['size']),r['name']) for r in csv.DictReader(open(R/'work/pc/functions.tsv'),delimiter='\t',quoting=3)); S=[f[0] for f in F]
def owner(v):
  i=bisect.bisect_right(S,v)-1; return F[i] if i>=0 and F[i][0]<=v<F[i][0]+F[i][1] else None
out={}
for p in range(len(code)-5):
  if code[p] in(0xe9,0xe8):
    a=T0+p; v=(a+5+struct.unpack_from('<i',code,p+1)[0])&0xffffffff
    if not T0<=v<T0+len(code): continue
    f,t=owner(a),owner(v)
    if t and t[0]==v and not (code[p]==0xe9 and a<0x575000<=v): continue            # a normal call or jump to a function
    if f and t and f[0]==t[0]: continue   # a jump inside the function
    if a<0x575000<=v: out[a]=(v,f,t)
import subprocess,collections
to=collections.Counter((T0+p+5+struct.unpack_from('<i',code,p+1)[0])&0xffffffff for p in range(len(code)-5) if code[p] in(0xe8,0xe9))   # how often each place is called or jumped to
def real(a,f):   # is there really an instruction at a, or is it the middle of another one?
  o=subprocess.run(['xcrun','llvm-objdump','-d','--no-show-raw-insn',f'--start-address={f[0]}',f'--stop-address={f[0]+f[1]}',str(R/'work/sh4.exe')],capture_output=True,text=True).stdout; return f'  {a:x}:' in o
n=0
for a,(v,f,t) in sorted(out.items()):
  if t and t[0]==v and to[v]>1: continue   # an ordinary call to a library function that others use too
  if f is None or real(a,f): n+=1; print(f'{a:#x} in '+(f'{f[2]} at {f[0]:#x}' if f else 'no known function')+f' -> {v:#x}',f'inside {t[2]} ({t[0]:#x})' if t else 'between functions: '+code[v-T0:v-T0+16].hex())
print(n,'places')
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
