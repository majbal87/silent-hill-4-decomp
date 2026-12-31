"""Every symbol of the prototype's program file, library code included. Usage: python3 -I tools/ps2_elfsyms.py > work/ps2/elf-symbols.txt
Columns: address, kind (1 data, 2 function), size, name."""
import sys,pathlib; sys.path.insert(0,str(pathlib.Path(__file__).resolve().parent)); from setup import need; need('original/ps2-e3-prototype/SLUS_208.73')
import struct,pathlib
b=(pathlib.Path(__file__).resolve().parent.parent/'original/ps2-e3-prototype/SLUS_208.73').read_bytes(); u=lambda f,o:struct.unpack_from('<'+f,b,o)
sho=u('I',32)[0]; S=[u('10I',sho+40*i) for i in range(u('H',48)[0])]; t=next(x for x in S if x[1]==2); st=S[t[6]][4]; cs=lambda o:b[o:b.index(b'\0',o)].decode('latin1')
for i in range(0,t[5],16):
  n,v,z,inf,_,sh=u('IIIBBH',t[4]+i)
  if n and inf&15 in(1,2): print(f'{v:08x} {inf&15} {z} {cs(st+n)}')
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
