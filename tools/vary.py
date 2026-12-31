"""Try versions of one function inside its whole file (what else is in the file can change a function).
vary(file, pc, {name: new text of the function's body or a list of (old, new) replacements}) prints how like the game each is."""
import sys,re,pathlib,atexit,os
atexit.register(lambda: [x.unlink() for x in (pathlib.Path(__file__).resolve().parent.parent/'work/try').glob(f'vary-{os.getpid()}.*')])   # its own files only
sys.path.insert(0,str(pathlib.Path(__file__).resolve().parent)); import cmpfn as cmp
def vary(file,pc,V,top=12,show=None):
  R=cmp.R; (R/'work/try').mkdir(parents=True,exist_ok=True); s=(R/file).read_text(); i=s.index('// PC '+pc); j=s.find('\n// PC ',i+5); j=len(s) if j<0 else j+1; f=s[i:j]; e=f.index('\n}\n')+3 if '\n}\n' in f else len(f); f,rest=f[:e],f[e:]; out=[]
  n=re.search(r'\n[^\n(]*?(\w+)\s*\(',f)[1]; d=R/f'work/try/vary-{__import__("os").getpid()}.c'
  for k,v in V.items():
    if isinstance(v,str): g=f[:f.index('{')+1]+v+'}\n'
    else:
      g=f
      for a,b in v:
        assert a in g,(k,a); g=g.replace(a,b)
    d.write_text(s[:i]+g+rest+s[j:]); F=cmp.ours(cmp.build(d)); A,B,G,size,gs,sm=cmp.compare(F[n],int(pc,16)); out.append((1.0 if A==B else sm.ratio()-1e-9,k,size,gs,(F[n],A,B,G,sm)))
  out.sort(key=lambda t:(-t[0],t[1]))
  for r,k,a,b,_ in out[:top]: print(f'{r:.3f} {k} ours {a} game {b}')
  if show:
    O,A,B,G,sm=out[0][4]; cmp.show(O,A,B,G,int(pc,16),sm,False,show=='d')
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
