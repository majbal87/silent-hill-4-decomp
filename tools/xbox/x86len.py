"""A small decoder of 32-bit x86 instructions: length, kind of flow, target, and where 4-byte numbers stand in the instruction. For tools/xbox/library_scan.py.
one(b,o,a) -> None (no instruction) or (length, kind, target, fields, cls)
 kind: seq jcc jmp call ret ijmp icall int3 trap; fields: [(offset in the instruction, value, 'disp'|'imm'|'moffs')]; cls: int x87 mmx sse 3dnow sys
Usage as a program:  python3 -I tools/xbox/x86len.py     compares it with llvm-objdump over the program's code sections and prints how many instructions get the same length (docs/xbox/library-code.md)."""
import struct
M1=set()
for h in range(0,0x40,8): M1|={h,h+1,h+2,h+3}
M1|={0x62,0x63,0x69,0x6b,*range(0x80,0x90),0xc0,0xc1,0xc4,0xc5,0xc6,0xc7,*range(0xd0,0xd4),*range(0xd8,0xe0),0xf6,0xf7,0xfe,0xff}
IB={0x6a,0x6b,0x80,0x82,0x83,0xa8,0xc0,0xc1,0xc6,0xcd,0xd4,0xd5,0xe4,0xe5,0xe6,0xe7,*range(0xb0,0xb8),*[h+4 for h in range(0,0x40,8)]}
IZ={0x68,0x69,0x81,0xa9,0xc7,*range(0xb8,0xc0),*[h+5 for h in range(0,0x40,8)]}
N2={0x05,0x06,0x08,0x09,0x0b,0x0e,0x30,0x31,0x32,0x33,0x34,0x35,0x77,0xa0,0xa1,0xa2,0xa8,0xa9,0xaa,*range(0xc8,0xd0)}
BAD2={0x04,0x07,0x0a,0x0c,0x19,0x1a,0x1b,0x1c,0x1d,0x1e,0x1f,*range(0x24,0x28),*range(0x36,0x40),*range(0x78,0x7e),0xa6,0xa7,0xb8,0xb9,0xff,0xd0,0x04}
IB2={0x70,0x71,0x72,0x73,0xa4,0xac,0xba,0xc2,0xc4,0xc5,0xc6,0x0f}
D3NOW={0x0d,0x1d,0x90,0x94,0x96,0x97,0x9a,0x9e,0xa0,0xa4,0xa6,0xa7,0xaa,0xae,0xb0,0xb4,0xb6,0xb7,0xbf,0x0c,0x1c,0x8a,0x8e,0xbb}
SYS={0x6c,0x6d,0x6e,0x6f,0xe4,0xe5,0xe6,0xe7,0xec,0xed,0xee,0xef,0xf4,0xfa,0xfb,0xcf}
RARE={0x06,0x07,0x0e,0x16,0x17,0x1e,0x1f,0x27,0x2f,0x37,0x3f,0x62,0x63,0x82,0x9a,0xc4,0xc5,0xca,0xcb,0xce,0xd4,0xd5,0xd6,0xf1,0xe0,0xe1,0xe2}   # never seen in the library: taken as data by the strict reading
def one(b,o,a):
  s=o; opsz=4; seg=0; rep=0; n=len(b)
  try:
    while b[o] in (0x26,0x2e,0x36,0x3e,0x64,0x65,0x66,0x67,0xf0,0xf2,0xf3):
      if b[o]==0x66: opsz=2
      if b[o]==0x67: return None
      if b[o] in(0x64,0x65): seg=1
      if b[o] in(0xf2,0xf3): rep=b[o]
      o+=1
      if o-s>4: return None
    c=b[o]; o+=1; f=[]; cls='int'; kind='seq'; tgt=None; modrm=None; two=False
    if c==0x0f:
      two=True; c=b[o]; o+=1
      if c in BAD2: return None
      if c in (0x0f,0x0e,0x0d): cls='3dnow'
      elif c in(0x08,0x09,0x20,0x21,0x22,0x23,0x30,0x32,0x33): cls='sys'
      elif 0x10<=c<=0x18 or 0x28<=c<=0x2f or 0x50<=c<=0x5f or c in(0xae,0xc2,0xc6,0xc3,0x2b): cls='sse'
      elif 0x60<=c<=0x7f or c in(0xc4,0xc5) or c>=0xd1: cls='mmx' if opsz==4 and not rep else 'sse2'
      if 0x80<=c<0x90:
        t=struct.unpack_from('<i',b,o)[0]; o+=4; return (o-s,'jcc',(a+o-s+t)&0xffffffff,f,cls)
      has=c not in N2; ib=c in IB2; iz=False
    else:
      if 0xd8<=c<=0xdf or c==0x9b: cls='x87'
      if c in SYS: cls='sys'
      if c in RARE: cls='rare'
      has=c in M1; ib=c in IB; iz=c in IZ
    if has:
      m=b[o]; o+=1; mod=m>>6; rm=m&7; reg=m>>3&7; modrm=m; ind=False
      if mod!=3:
        base=rm
        if rm==4: sib=b[o]; o+=1; base=sib&7; ind=True
        if mod==1: o+=1
        elif mod==2 or base==5 and mod==0:
          f.append((o-s,struct.unpack_from('<I',b,o)[0],'disp')); o+=4
      elif not two and c in(0x8d,0xc4,0xc5,0x62): return None
      if not two:
        if c in(0xc6,0xc7,0x8f) and reg: return None
        if c==0xfe and reg>1 or c==0xff and reg==7: return None
        if c in(0x8c,0x8e) and reg>5: return None
        if c==0xf6 and reg<2: ib=True
        if c==0xf7 and reg<2: iz=True
        if c==0xff:
          if reg in(3,5): return None
          if reg==2: kind='icall'
          if reg==4: kind='ijmp'
        if c==0xd9 and mod==3 and m in(0xd1,0xd2,0xd3,0xd4,0xd5,0xd6,0xd7,0xe2,0xe3,0xe6,0xe7,0xef): return None
        if c==0xda and mod==3 and (m>=0xe0 and m!=0xe9): return None
    if ib:
      if two and c==0x0f and b[o] not in D3NOW: return None
      o+=1
    if iz:
      if opsz==2: o+=2
      else: f.append((o-s,struct.unpack_from('<I',b,o)[0],'imm')); o+=4
    if not two:
      if 0xa0<=c<=0xa3: f.append((o-s,struct.unpack_from('<I',b,o)[0],'fs' if seg else 'moffs')); o+=4
      elif c==0xc2: o+=2; kind='ret'
      elif c==0xc3: kind='ret'
      elif c in(0xca,): o+=2; kind='ret'
      elif c in(0xcb,0xcf): kind='ret'
      elif c==0xc8: o+=3
      elif c in(0x9a,0xea):
        tgt=struct.unpack_from('<I',b,o)[0]; o+=6; kind='jmp' if c==0xea else 'seq'
      elif c==0xcc: kind='int3'
      elif c==0xf4: kind='seq'
      elif 0x70<=c<0x80 or 0xe0<=c<=0xe3 or c==0xeb:
        t=b[o]; o+=1; t-=256 if t>127 else 0; kind='jmp' if c==0xeb else 'jcc'; tgt=(a+o-s+t)&0xffffffff
      elif c in(0xe8,0xe9): t=struct.unpack_from('<i',b,o)[0]; o+=4; kind='call' if c==0xe8 else 'jmp'; tgt=(a+o-s+t)&0xffffffff
    elif c==0x0b: kind='trap'
    if o>n: return None
    if seg: f=[(p,v,'fs' if k=='disp' else k) for p,v,k in f]
    return (o-s,kind,tgt,f,cls)
  except (IndexError,struct.error): return None
if __name__=='__main__':
  import sys,pathlib; sys.path.insert(0,str(pathlib.Path(__file__).resolve().parent)); sys.argv=[sys.argv[0],'0']      # dis.py wants an argument when it is loaded
  from xbe import Xbe; from dis import dis
  x=Xbe()
  for nm,va,vs,ra,rs,fl in x.sec:
    if nm in('.rdata','.data','$$XTIMAGE','.XTLID','DOLBY'): continue      # no x86 code in them
    b=x.b[ra:ra+rs]; L=dis(b,va); ok=0; ex=[]
    for i,(a,s) in enumerate(L[:-1]):
      if 'unknown' in s: continue
      n=L[i+1][0]-a; r=one(b,a-va,a)
      if r and r[0]==n: ok+=1
      else: ex.append(f'{a:#x} {s}')
    print(nm,'instructions',len(L),'the same length',ok,'another',len(ex),ex[:4])
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
