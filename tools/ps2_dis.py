G='zero at v0 v1 a0 a1 a2 a3 t0 t1 t2 t3 t4 t5 t6 t7 s0 s1 s2 s3 s4 s5 s6 s7 t8 t9 k0 k1 gp sp fp ra'.split()
SP={0:'sll',2:'srl',3:'sra',4:'sllv',6:'srlv',7:'srav',8:'jr',9:'jalr',10:'movz',11:'movn',12:'syscall',16:'mfhi',17:'mthi',18:'mflo',19:'mtlo',20:'dsllv',22:'dsrlv',23:'dsrav',24:'mult',25:'multu',26:'div',27:'divu',32:'add',33:'addu',34:'sub',35:'subu',36:'and',37:'or',38:'xor',39:'nor',42:'slt',43:'sltu',44:'dadd',45:'daddu',46:'dsub',47:'dsubu',56:'dsll',58:'dsrl',59:'dsra',60:'dsll32',62:'dsrl32',63:'dsra32',15:'sync'}
OP={8:'addi',9:'addiu',10:'slti',11:'sltiu',12:'andi',13:'ori',14:'xori',24:'daddi',25:'daddiu',30:'lq',31:'sq',32:'lb',33:'lh',34:'lwl',35:'lw',36:'lbu',37:'lhu',38:'lwr',39:'lwu',40:'sb',41:'sh',42:'swl',43:'sw',46:'swr',49:'lwc1',57:'swc1',55:'ld',63:'sd',26:'ldl',27:'ldr',44:'sdl',45:'sdr',54:'lqc2',62:'sqc2'}
F={0:'add',1:'sub',2:'mul',3:'div',4:'sqrt',5:'abs',6:'mov',7:'neg',22:'rsqrt',24:'adda',25:'suba',26:'mula',28:'madd',29:'msub',30:'madda',31:'msuba',36:'cvt.w',40:'max',41:'min',48:'c.f',50:'c.eq',52:'c.lt',54:'c.le'}
def dis(i,pc,nm):
  op=i>>26; rs,rt,rd,sa,fn=(i>>21)&31,(i>>16)&31,(i>>11)&31,(i>>6)&31,i&63; im=(i&0xffff)-((i&0x8000)<<1); b=pc+4+im*4
  if i==0: return 'nop'
  if op==0:
    n=SP.get(fn,f'sp{fn}')
    if fn in(33,45,37) and rt==0: return f'move {G[rd]}, {G[rs]}'
    if fn in(33,45) and rs==0: return f'move {G[rd]}, {G[rt]}'
    if fn in(0,2,3,56,58,59,60,62,63): return f'{n} {G[rd]}, {G[rt]}, {sa}'
    if fn==8: return f'jr {G[rs]}'
    if fn==9: return f'jalr {G[rs]}'
    if fn in(16,18): return f'{n} {G[rd]}'
    if fn in(24,25,26,27): return f'{n} {G[rd]+", " if rd else ""}{G[rs]}, {G[rt]}'
    if fn in(4,6,7,20,22,23): return f'{n} {G[rd]}, {G[rt]}, {G[rs]}'
    return f'{n} {G[rd]}, {G[rs]}, {G[rt]}'
  if op==1: return f"{ {0:'bltz',1:'bgez',2:'bltzl',3:'bgezl',16:'bltzal',17:'bgezal'}.get(rt,'ri%d'%rt)} {G[rs]}, {b:#x}"
  if op in(2,3): return ('jal ' if op==3 else 'j ')+nm((i&0x3ffffff)<<2)
  if op in(4,5,20,21):
    n={4:'beq',5:'bne',20:'beql',21:'bnel'}[op]
    return f'b {b:#x}' if op==4 and rs==rt==0 else f'{n} {G[rs]}, {G[rt]}, {b:#x}'
  if op in(6,7,22,23): return f"{ {6:'blez',7:'bgtz',22:'blezl',23:'bgtzl'}[op]} {G[rs]}, {b:#x}"
  if op==15: return f'lui {G[rt]}, {i&0xffff:#x}'
  if op in(8,9,10,11,14,12,13,24,25):
    if rs==0 and op in(9,13,25): return f'li {G[rt]}, {im if op!=13 else i&0xffff:#x}'
    return f'{OP[op]} {G[rt]}, {G[rs]}, {im if op not in(12,13,14) else i&0xffff:#x}'
  if op in OP: return f"{OP[op]} {'f%d'%rt if op in(49,57) else 'vf%d'%rt if op in(54,62) else G[rt]}, {im:#x}({G[rs]})"
  if op==17:
    if rs==0: return f'mfc1 {G[rt]}, f{rd}'
    if rs==4: return f'mtc1 {G[rt]}, f{rd}'
    if rs==8: return f"{ {0:'bc1f',1:'bc1t',2:'bc1fl',3:'bc1tl'}[rt]} {b:#x}"
    if rs==20 and fn==32: return f'cvt.s.w f{sa}, f{rd}'
    n=F.get(fn,f'fp{fn}')
    if fn>=48: return f'{n} f{rd}, f{rt}'
    if fn in(5,6,7,36): return f'{n} f{sa}, f{rd}'
    if fn==4: return f'{n} f{sa}, f{rt}'
    return f'{n} f{sa}, f{rd}, f{rt}'
  if op==28:
    if fn in(24,25): return f"{'mult1' if fn==24 else 'multu1'} {G[rd]}, {G[rs]}, {G[rt]}"
    if fn==40 and sa==16: return f'paddub/padduw {G[rd]}, {G[rs]}, {G[rt]}'
    if fn==41 and sa==18: return f'por {G[rd]}, {G[rs]}, {G[rt]}'
    return f'mmi {fn}/{sa} {G[rd]}, {G[rs]}, {G[rt]}'
  if op==18: return f'cop2 {i:#010x}'
  return f'?? {i:#010x}'
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
