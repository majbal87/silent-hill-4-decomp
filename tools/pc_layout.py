"""Shared parts for check_types.py: lay the prototype's structures out by the rules of a compiler, and find what sits at an offset.
Layouts: 'ps2' = the prototype's own offsets; 'pc' = the same fields by Microsoft's rules, plain (enums take 4 bytes, nothing is
moved up to a multiple of 16); 'pc16' = the same, keeping the places where the prototype moved a field up to a multiple of 16,
except in the structures listed in 'plain'."""
import functools
from ps2_types import FS,body,tsize
AL={'__int64':8,'unsigned __int64':8,'double':8,'u128':16}
class Layout:
  def __init__(s,types,kind,plain=()): s.T=types; s.k=kind; s.C={}; s.plain=set(plain)
  def al(s,t):   # what the type itself asks for
    k=t[0]
    if k=='f': return AL.get(t[1],max(FS[t[1]],1)) if not(t[1]=='u128' and s.k=='pc') else 4
    if k=='t':
      x=s.T[t[1]]
      if x['kind']=='enum': return x['size'] if s.k=='ps2' else 4
      return s.lay(t[1])[1]
    return s.al(t[2]) if k=='a' else 4
  def sz(s,t):
    k=t[0]
    if k=='f': return FS[t[1]]
    if k=='t':
      x=s.T[t[1]]
      if x['kind']=='enum': return x['size'] if s.k=='ps2' else 4
      return s.lay(t[1])[0]
    return t[1]*s.sz(t[2]) if k=='a' else 4
  def lay(s,n):
    """(size, alignment, [(offset, member)]) of one structure."""
    if n in s.C: return s.C[n]
    x=s.T[n]; M=x['members']; P=Layout.ps2al(s.T,n); up=s.k=='pc16' and n not in s.plain
    if s.k=='ps2': r=(x['size'],P[1],[(m[0],m) for m in M])
    else:
      out=[]; end=0; A=1; prev=None
      B=body(s.T,n) if x['kind']!='union' else [('u',0,x['size'],[[m] for m in M])]
      for b in B:
        if b[0]=='m':
          m=b[1]; a=s.al(m[2]); z=s.sz(m[2])
          if len(m)>3:   # bit fields: new unit when the unit of the PS2 layout is new
            unit=(m[0],z)
            if unit!=prev: o=(end+a-1)//a*a; end=o+z; prev=unit
            out.append((o,m)); A=max(A,a); continue
          prev=None
          if up and m[0] in P[0]: a=max(a,16)
          o=(end+a-1)//a*a; out.append((o,m)); end=o+z; A=max(A,a)
        else:
          prev=None; a=max(s.al(m[2]) for arm in b[3] for m in arm)
          if up and b[1] in P[0]: a=max(a,16)
          o=(end+a-1)//a*a; hi=o
          for arm in b[3]:
            q=o
            for m in arm: y=s.al(m[2]); q=(q+y-1)//y*y; out.append((q,m)); q+=s.sz(m[2])
            hi=max(hi,q)
          end=hi; A=max(A,a)
      if up and P[1]>=16: A=max(A,16)
      r=((end+A-1)//A*A,A,out)
    s.C[n]=r; return r
  _al={}
  @staticmethod
  def ps2al(types,n):
    """(offsets the PS2 build put at a multiple of 16 without the basic type asking for it, alignment of the whole)."""
    key=(id(types),n)
    if key in Layout._al: return Layout._al[key]
    x=types[n]; end=0; up=set(); A=1
    def al(t):
      if t[0]=='f': return AL.get(t[1],max(FS[t[1]],1))
      if t[0]=='t': return types[t[1]]['size'] if types[t[1]]['kind']=='enum' else Layout.ps2al(types,t[1])[1]
      return al(t[2]) if t[0]=='a' else 4
    for m in x['members']:
      a=al(m[2]); A=max(A,a)
      if len(m)==3 and m[0]>=end:
        if m[0]%16==0 and ((end+a-1)//a*a!=m[0] or vec(m[2])): up.add(m[0]); A=max(A,16)
      end=max(end,m[0]+tsize(types,m[2]))
    if (end+A-1)//A*A!=x['size'] and x['size']%16==0: A=max(A,16)
    Layout._al[key]=(up,A); return up,A
  def leaves(s,n):
    """All smallest parts: {offset: [(size, kind, dotted name, type)]}; an array shows each element (first 4096 at most)."""
    L={}
    def go(t,o,nm,d):
      if t[0]=='a':
        z=s.sz(t[2])
        for i in range(min(t[1],4096)): go(t[2],o+i*z,f'{nm}[{i}]',d)
      elif t[0]=='t' and s.T[t[1]]['kind']!='enum': [go(m[2],o+q,nm+'.'+m[1] if nm else m[1],d+1) for q,m in s.lay(t[1])[2]]
      else: L.setdefault(o,[]).append((s.sz(t),'p' if t[0] in('p','fn') else 'f' if t[1] in('float','double') and t[0]=='f' else 'i',nm,t))
    go(['t',n],0,'',0); return L
def vec(t):
  """Is it a 4-float vector, or a matrix or list of them? (585 of the prototype's 589 fields of that type sit at a multiple of 16.)"""
  while t[0]=='a' and t[2][0]=='a': t=t[2]
  return t==['a',4,['f','float']]
def strip(t): return t[1] if t[0]=='p' else t[2] if t[0]=='a' else None
def target(t):
  """The structure a pointer (or array) parameter leads to, or None."""
  q=strip(t)
  while q and q[0]=='a': q=q[2]
  return q[1] if q and q[0]=='t' else None
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
