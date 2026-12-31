"""Read the types and function signatures out of the PS2 E3 prototype's DWARF 1 debug data (the .debug section).
Used by ps2_types.py; it has no command of its own. Result: a list of units, and one dictionary of entries by file position.
An entry: tag, parent, kids, and its attributes by name. A type reference is ('f',code) for a basic type, ('u',position) for a
type described elsewhere, or ('p',ref), ('r',ref), ('c',ref), ('v',ref) for pointer to, reference to, const, volatile."""
import struct
TAG={0x11:'unit',6:'func',0x14:'sfunc',5:'param',0xb:'block',7:'gvar',0xc:'lvar',0x13:'struct',0xd:'member',1:'array',0x17:'union',4:'enum',0x15:'subtype'}
AT={0x1:'sib',0x3:'name',0x5:'ft',0x6:'mft',0x7:'udt',0x8:'mudt',0xb:'size',0xa:'subscr',0xf:'elems',0x11:'lo',0x12:'hi',0xc:'bitoff',0xd:'bitsize',0x2:'loc'}
MOD={1:'p',2:'r',3:'c',4:'v'}
class Dwarf:
  def __init__(s,path):
    s.b=b=open(path,'rb').read(); u=lambda f,o:struct.unpack_from('<'+f,b,o); s.u=u
    sho=u('I',32)[0]; n,sx=u('HH',48); S=[u('10I',sho+40*i) for i in range(n)]
    cs=lambda o:b[o:b.index(b'\0',o)].decode('latin1')
    sec={cs(S[sx][4]+x[0]):x for x in S}; base=sec['.debug'][4]; end=base+sec['.debug'][5]
    s.E=E={}; s.units=[]; stack=[]; o=base   # stack: (entry, position where its kids end)
    while o<end:
      L=u('I',o)[0]; pos=o-base
      if L<8:   # a null entry closes the current list of kids
        o+=max(L,4); continue
      e={'pos':pos,'tag':TAG.get(u('H',o+4)[0],hex(u('H',o+4)[0])),'kids':[]}; p=o+6
      while p<o+L:
        a=u('H',p)[0]; p+=2; f=a&15; k=AT.get(a>>4)
        if f in(1,2,6): v=u('I',p)[0]; p+=4
        elif f==5: v=u('H',p)[0]; p+=2
        elif f==7: v=u('Q',p)[0]; p+=8
        elif f in(3,4):
          h=2 if f==3 else 4; m=u('H' if f==3 else 'I',p)[0]; v=b[p+h:p+h+m]; p+=h+m
        elif f==8: v=cs(p); p=b.index(b'\0',p)+1
        else: raise SystemExit(f'unknown form at {pos:#x}')
        if k: e[k]=v
      e['type']=s.ref(e); E[pos]=e
      while stack and pos>=stack[-1][1]: stack.pop()
      if e['tag']=='unit': s.units.append(e); stack=[]; e['parent']=None
      else: e['parent']=stack[-1][0] if stack else None; stack and stack[-1][0]['kids'].append(e)
      sib=e.get('sib',0)
      if sib>pos+L: stack.append((e,sib))   # it has kids when the next brother is not right behind it
      o+=L
  def ref(s,e):
    if 'ft' in e: return ('f',e['ft'])
    if 'udt' in e: return ('u',e['udt'])
    if 'mft' in e: m=e['mft']; r=('f',struct.unpack('<H',m[-2:])[0]); mods=m[:-2]
    elif 'mudt' in e: m=e['mudt']; r=('u',struct.unpack('<I',m[-4:])[0]); mods=m[:-4]
    else: return None
    for x in reversed(mods): r=(MOD[x],r)
    return r
  def dims(s,e):
    """An array's (dimensions, element type)."""
    d=e['subscr']; p=0; D=[]
    while p<len(d):
      f=d[p]; p+=1
      if f==8:   # the element type, as an attribute
        a=struct.unpack_from('<H',d,p)[0]; p+=2; k=AT.get(a>>4)
        if a&15==5: x={k:struct.unpack_from('<H',d,p)[0]}
        elif a&15==2: x={k:struct.unpack_from('<I',d,p)[0]}
        else: n=struct.unpack_from('<H',d,p)[0]; x={k:d[p+2:p+2+n]}
        return D,s.ref(x)
      if f!=0: raise SystemExit(f'unknown subscript {f} at {e["pos"]:#x}')
      ft,lo,hi=struct.unpack_from('<Hii',d,p); p+=10; D.append(hi-lo+1)
    raise SystemExit('array without element type')
  def enum(s,e):
    d=e['elems']; n=e['size']; p=0; out=[]
    while p<len(d): v=int.from_bytes(d[p:p+n],'little',signed=True); p+=n; q=d.index(b'\0',p); out.append((d[p:q].decode('latin1'),v)); p=q+1
    return out
  def loc(s,x):
    """A location: ('reg',n), ('mem',address) or ('off',n) from a base register or a structure's start."""
    a=x['loc'] if 'loc' in x else b''
    if a[:1]==b'\1': return ('reg',struct.unpack_from('<I',a,1)[0]&0x7fffffff)
    if a[:1]==b'\3': return ('mem',struct.unpack_from('<I',a,1)[0])
    if a[:1]==b'\4': return ('off',struct.unpack_from('<i',a,1)[0])
    if a[:1]==b'\2': return ('breg',struct.unpack_from('<I',a,1)[0]&0x7fffffff,struct.unpack_from('<i',a,6)[0] if len(a)>=10 and a[5]==4 else 0)
    return None
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
