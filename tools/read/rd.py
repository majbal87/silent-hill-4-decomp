"""rd.py address bytes [x|f|i|h|b|d|c]: numbers of the game's program at an address: hexadecimal, float, int, short, byte, double, text"""
import sys
if __name__=='__main__' and len(sys.argv)<3: sys.exit(__doc__)
import sys,pathlib; sys.path.insert(0,str(pathlib.Path(__file__).resolve().parent.parent)); from setup import need; need('work/sh4.exe')
import sys,struct,pathlib
R=pathlib.Path(__file__).resolve().parents[2]
exe=(R/'work/sh4.exe').read_bytes(); u=lambda f,o:struct.unpack_from('<'+f,exe,o)
pe=u('I',60)[0]; so=pe+24+u('H',pe+20)[0]
SEC=[(0x400000+u('I',so+40*i+12)[0],*u('II',so+40*i+16)) for i in range(u('H',pe+6)[0])]
def rd(a,n):
  for va,rs,ro in SEC:
    if va<=a<va+rs: return exe[ro+a-va:ro+a-va+n]
  return b''
if __name__=='__main__':
  a=int(sys.argv[1],16); n=int(sys.argv[2],0); k=sys.argv[3] if len(sys.argv)>3 else 'x'
  b=rd(a,n)
  sz={'f':4,'x':4,'i':4,'h':2,'b':1,'d':8,'c':1}[k]
  for i in range(0,n,sz*8 if sz>1 else 16):
    r=b[i:i+(sz*8 if sz>1 else 16)]; m=len(r)//sz
    if k=='x': s=' '.join('%08x'%x for x in struct.unpack('<%dI'%m,r))
    elif k=='c': s=repr(r)
    else: s=' '.join(('%.9g'%x if k in 'fd' else str(x)) for x in struct.unpack('<%d%s'%(m,k),r))
    print('%x: %s'%(a+i,s))
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
