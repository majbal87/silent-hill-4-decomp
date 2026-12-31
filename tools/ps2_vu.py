"""Decode the vector unit 0 micro program the prototype sends with sgVu0SendMicroCode (the packet at 0x39ee00).
Usage: python3 -I tools/ps2_vu.py [first instruction] [count]
Where the entries of sg_vu0_micro.c begin (entry of the jump table -> instruction): 3 -> 60 (atan), 6 -> 41, 9 -> 129, 12 -> 209, 15 -> 242
(quaternion product), 18 -> 251, 21 -> 266, 24 -> 276, 27 -> 307 (sgVu0QuatAdjustToNormal), 30 -> 367, 33 -> 435, 36 -> 500, 39 -> 486."""
import struct,sys,pathlib; sys.path.insert(0,str(pathlib.Path(__file__).resolve().parent)); from setup import need; need('original/ps2-e3-prototype/SLUS_208.73')
ELF=(pathlib.Path(__file__).resolve().parent.parent/'original/ps2-e3-prototype/SLUS_208.73').read_bytes()
def segs():
    phoff,=struct.unpack_from('<I',ELF,28); phentsize,phnum=struct.unpack_from('<HH',ELF,42)
    out=[]
    for i in range(phnum):
        t,off,va,pa,fs,ms,fl,al=struct.unpack_from('<8I',ELF,phoff+i*phentsize)
        if t==1: out.append((va,off,fs))
    return out
SEG=segs()
def rd(va,n):
    for v,o,s in SEG:
        if v<=va<v+s: return ELF[o+va-v:o+va-v+n]
    raise ValueError(hex(va))
XYZW='xyzw'
def dest(d): return ''.join(c for i,c in enumerate(XYZW) if d>>(3-i)&1)
def upper(u):
    fl=''.join(n for b,n in ((31,'I'),(30,'E'),(29,'M'),(28,'D'),(27,'T')) if u>>b&1)
    d=u>>21&15; ft=u>>16&31; fs=u>>11&31; fd=u>>6&31; op=u&63; ds=dest(d)
    bc=XYZW[op&3]
    R=lambda n:f'vf{n}'
    t3=lambda name:f'{name}.{ds} {R(fd)}, {R(fs)}, {R(ft)}'
    tb=lambda name:f'{name}{bc}.{ds} {R(fd)}, {R(fs)}, {R(ft)}{bc}'
    if op<0x1c: s=tb(['ADD','SUB','MADD','MSUB','MAX','MINI','MUL'][op>>2])
    elif op==0x1c: s=f'MULq.{ds} {R(fd)}, {R(fs)}, Q'
    elif op==0x1d: s=f'MAXi.{ds} {R(fd)}, {R(fs)}, I'
    elif op==0x1e: s=f'MULi.{ds} {R(fd)}, {R(fs)}, I'
    elif op==0x1f: s=f'MINIi.{ds} {R(fd)}, {R(fs)}, I'
    elif op in (0x20,0x21,0x24,0x25): s=f'{ {0x20:"ADDq",0x21:"MADDq",0x24:"SUBq",0x25:"MSUBq"}[op]}.{ds} {R(fd)}, {R(fs)}, Q'
    elif op in (0x22,0x23,0x26,0x27): s=f'{ {0x22:"ADDi",0x23:"MADDi",0x26:"SUBi",0x27:"MSUBi"}[op]}.{ds} {R(fd)}, {R(fs)}, I'
    elif op in (0x28,0x29,0x2a,0x2b,0x2c,0x2d,0x2e,0x2f): s=t3({0x28:'ADD',0x29:'MADD',0x2a:'MUL',0x2b:'MAX',0x2c:'SUB',0x2d:'MSUB',0x2e:'OPMSUB',0x2f:'MINI'}[op])
    elif op>=0x3c:
        k=fd; bc=XYZW[op&3]
        T={0:['ADDA','SUBA','MADDA','MSUBA'],6:['MULA']}
        if k<4: s=f'{["ADDA","SUBA","MADDA","MSUBA"][k]}{bc}.{ds} ACC, {R(fs)}, {R(ft)}{bc}'
        elif k==4: s=f'ITOF{[0,4,12,15][op&3]}.{ds} {R(ft)}, {R(fs)}'
        elif k==5: s=f'FTOI{[0,4,12,15][op&3]}.{ds} {R(ft)}, {R(fs)}'
        elif k==6: s=f'MULA{bc}.{ds} ACC, {R(fs)}, {R(ft)}{bc}'
        elif k==7: s=[f'MULAq.{ds} ACC, {R(fs)}, Q',f'ABS.{ds} {R(ft)}, {R(fs)}',f'MULAi.{ds} ACC, {R(fs)}, I',f'CLIP {R(fs)}, {R(ft)}'][op&3]
        elif k==8: s=[f'ADDAq.{ds} ACC, {R(fs)}, Q',f'MADDAq.{ds} ACC, {R(fs)}, Q',f'ADDAi.{ds} ACC, {R(fs)}, I',f'MADDAi.{ds} ACC, {R(fs)}, I'][op&3]
        elif k==9: s=[f'SUBAq.{ds} ACC, {R(fs)}, Q',f'MSUBAq.{ds} ACC, {R(fs)}, Q',f'SUBAi.{ds} ACC, {R(fs)}, I',f'MSUBAi.{ds} ACC, {R(fs)}, I'][op&3]
        elif k==10: s=[f'ADDA.{ds} ACC, {R(fs)}, {R(ft)}',f'MADDA.{ds} ACC, {R(fs)}, {R(ft)}',f'MULA.{ds} ACC, {R(fs)}, {R(ft)}','?'][op&3]
        elif k==11: s=[f'SUBA.{ds} ACC, {R(fs)}, {R(ft)}',f'MSUBA.{ds} ACC, {R(fs)}, {R(ft)}',f'OPMULA.{ds} ACC, {R(fs)}, {R(ft)}','NOP'][op&3]
        else: s=f'?u{u:08x}'
    else: s=f'?u{u:08x}'
    return s,fl
def lower(l,pc):
    op=l>>25; d=l>>21&15; it=l>>16&31; is_=l>>11&31; id_=l>>6&31; imm11=l&0x7ff; s11=imm11-0x800 if imm11&0x400 else imm11
    ds=dest(d); V=lambda n:f'vf{n}'; I=lambda n:f'vi{n}'
    if l==0x8000033c: return 'nop'
    if op==0x00: return f'LQ.{ds} {V(it)}, {s11}({I(is_)})'
    if op==0x01: return f'SQ.{ds} {V(is_)}, {s11}({I(it)})'
    if op==0x04: return f'ILW.{ds} {I(it)}, {s11}({I(is_)})'
    if op==0x05: return f'ISW.{ds} {I(it)}, {s11}({I(is_)})'
    if op in (0x08,0x09): return f'{"IADDIU" if op==8 else "ISUBIU"} {I(it)}, {I(is_)}, {(l>>10&0x7800)|imm11}'
    if op in (0x10,0x11,0x12,0x13): return f'{["FCEQ","FCSET","FCAND","FCOR"][op-0x10]} {l&0xffffff:#x}'
    if op in (0x14,0x15,0x16,0x17): return f'{["FSEQ","FSSET","FSAND","FSOR"][op-0x14]} {I(it)}, {((l>>10)&0x800)|imm11:#x}'
    if op in (0x18,0x1a,0x1b): return f'{ {0x18:"FMEQ",0x1a:"FMAND",0x1b:"FMOR"}[op]} {I(it)}, {I(is_)}'
    if op==0x1c: return f'FCGET {I(it)}'
    if op in (0x20,0x21): return f'{"B" if op==0x20 else "BAL "+I(it)+","} ->{pc+1+s11}'
    if op==0x24: return f'JR {I(is_)}'
    if op==0x25: return f'JALR {I(it)}, {I(is_)}'
    if op in (0x28,0x29): return f'{"IBEQ" if op==0x28 else "IBNE"} {I(it)}, {I(is_)}, ->{pc+1+s11}'
    if op in (0x2c,0x2d,0x2e,0x2f): return f'{ {0x2c:"IBLTZ",0x2d:"IBGTZ",0x2e:"IBLEZ",0x2f:"IBGEZ"}[op]} {I(is_)}, ->{pc+1+s11}'
    if op==0x40:
        f=l&63
        if f in (0x30,0x31,0x34,0x35): return f'{ {0x30:"IADD",0x31:"ISUB",0x34:"IAND",0x35:"IOR"}[f]} {I(id_)}, {I(is_)}, {I(it)}'
        if f==0x32:
            imm5=id_-32 if id_&16 else id_
            return f'IADDI {I(it)}, {I(is_)}, {imm5}'
        if f>=0x3c:
            k=id_; b=f&3; fsf=XYZW[l>>21&3]; ftf=XYZW[l>>23&3]
            if k==12: return [f'MOVE.{ds} {V(it)}, {V(is_)}',f'MR32.{ds} {V(it)}, {V(is_)}','?','?'][b]
            if k==13: return [f'LQI.{ds} {V(it)}, ({I(is_)}++)',f'SQI.{ds} {V(is_)}, ({I(it)}++)',f'LQD.{ds} {V(it)}, (--{I(is_)})',f'SQD.{ds} {V(is_)}, (--{I(it)})'][b]
            if k==14: return [f'DIV Q, {V(is_)}{fsf}, {V(it)}{ftf}',f'SQRT Q, {V(it)}{ftf}',f'RSQRT Q, {V(is_)}{fsf}, {V(it)}{ftf}','WAITQ'][b]
            if k==15: return [f'MTIR {I(it)}, {V(is_)}{fsf}',f'MFIR.{ds} {V(it)}, {I(is_)}',f'ILWR.{ds} {I(it)}, ({I(is_)})',f'ISWR.{ds} {I(it)}, ({I(is_)})'][b]
            if k==16: return ['RNEXT','RGET','RINIT','RXOR'][b]+f'.{ds} {V(it)} {V(is_)}'
            if k==28: return ['ESADD','ERSADD','ELENG','ERLENG'][b]+f' P, {V(is_)}'
            if k==29: return ['EATANxy','EATANxz','ESUM','?'][b]+f' P, {V(is_)}'
            if k==30: return ['ESQRT','ERSQRT','ERCPR','WAITP'][b]+f' P, {V(is_)}{fsf}'
            if k==31: return ['ESIN','EATAN','EEXP','?'][b]+f' P, {V(is_)}{fsf}'
            if k==25: return f'MFP.{ds} {V(it)}, P'
    return f'?l{l:08x}'
def find_mpg(va,limit=0x4000):
    """the VIF packet: look for MPG codes (cmd 0x4a) and yield (load address, [(lower,upper)...])"""
    b=rd(va,limit); out=[]; i=16     # after the DMA tag (16 bytes: tag + 2 VIF codes)
    w=struct.unpack_from('<4I',b,0); print('dma tag',' '.join(f'{x:08x}' for x in w))
    for k in (8,12,16,20,24,28):
        code,=struct.unpack_from('<I',b,k)
        if code>>24&0x7f==0x4a:
            num=code>>16&0xff or 256; addr=code&0xffff
            ins=[struct.unpack_from('<II',b,k+4+8*j) for j in range(num)]
            out.append((addr,ins,k+4+8*num))
    return out,b
if __name__=='__main__':
    va=0x39ee00
    b=rd(va,0x2000)
    # walk VIF codes
    i=8; prog={}
    print('dma tag',' '.join(f'{x:08x}' for x in struct.unpack_from('<4I',b,0)))
    while i<len(b)-4:
        code,=struct.unpack_from('<I',b,i); cmd=code>>24&0x7f
        if cmd==0x4a:
            num=code>>16&0xff or 256; addr=code&0xffff
            for j in range(num): prog[addr+j]=struct.unpack_from('<II',b,i+4+8*j)
            i+=4+8*num
        elif cmd==0 : i+=4
        else:
            if prog: break
            i+=4
    print(len(prog),'instructions, addresses',min(prog),'to',max(prog))
    a0=int(sys.argv[1]) if len(sys.argv)>1 else 0; n=int(sys.argv[2]) if len(sys.argv)>2 else 400
    for pc in range(a0,min(a0+n,max(prog)+1)):
        if pc not in prog: continue
        lo,up=prog[pc]; us,fl=upper(up)
        low=f"I = {struct.unpack('<f',struct.pack('<I',lo))[0]:g}" if up>>31 else lower(lo,pc)   # with the I bit the lower word is a number
        print(f'{pc:4} {us:34} | {low:30} {fl}')
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
