"""Turns Ghidra's text of one function into a file the 2002 compiler accepts, saying what the text means and Ghidra writes loosely.
Reads the texts made by tools/ghidra/AutoExport.java (work/auto/text)."""
import re,pathlib
from game import *
import ctree
from floats import *
PRE='''typedef unsigned char undefined,undefined1,byte,uchar; typedef unsigned short undefined2,ushort,word,wchar16; typedef unsigned int undefined4,uint,dword; typedef unsigned long ulong;
typedef unsigned __int64 undefined8,ulonglong; typedef __int64 longlong,int8; typedef signed char sbyte; typedef %(F10)s float10; typedef unsigned int undefined3; typedef int int3;
typedef int (code)(); typedef float (codef)(); typedef int (__stdcall codes)(); typedef float (__stdcall codesf)(); typedef code *PTRCODE;
typedef void *HMODULE,*HWND,*HANDLE,*HINSTANCE,*HMENU,*HKEY,*HGLOBAL,*HRSRC,*LPVOID,*HDC,*HICON,*FARPROC,*LPSECURITY_ATTRIBUTES; typedef uint DWORD,UINT,size_t; typedef int BOOL,LSTATUS,INT; typedef char CHAR,*LPSTR; typedef const char *LPCSTR; typedef ushort *LPWSTR,*LPCWSTR,WCHAR; typedef DWORD *LPDWORD; typedef struct tagRECT{int left,top,right,bottom;} RECT,*LPRECT; typedef struct tagPOINT{int x,y;} POINT; typedef struct {uint LowPart; int HighPart;} LARGE_INTEGER;
#define bool %(BOOL)s
#define true 1
#define false 0
#define SUB41(x,n) (*((unsigned char*)&(x)+(n)))
#define SUB42(x,n) (*(unsigned short*)((char*)&(x)+(n)))
#define SUB21(x,n) (*((unsigned char*)&(x)+(n)))
#define ZEXT14(x) ((unsigned int)(unsigned char)(x))
#define ZEXT24(x) ((unsigned int)(unsigned short)(x))
#define SBORROW4(a,b) (0)
#define CONCAT44(a,b) (((unsigned __int64)(unsigned int)(a)<<32)|(unsigned int)(b))
#define CONCAT22(a,b) (((unsigned int)(unsigned short)(a)<<16)|(unsigned short)(b))
#define CONCAT31(a,b) (((unsigned int)(a)<<8)|(unsigned char)(b))
#define CONCAT13(a,b) (((unsigned int)(unsigned char)(a)<<24)|(b))
#define CONCAT21(a,b) (((unsigned int)(unsigned short)(a)<<8)|(unsigned char)(b))
#define CONCAT12(a,b) (((unsigned int)(unsigned char)(a)<<16)|(unsigned short)(b))
#define CONCAT11(a,b) ((unsigned short)(((unsigned char)(a)<<8)|(unsigned char)(b)))
%(EC)sdouble __cdecl fabs(double); double __cdecl sqrt(double); double __cdecl sin(double); double __cdecl cos(double); double __cdecl tan(double); double __cdecl atan(double); double __cdecl atan2(double,double); double __cdecl exp(double); double __cdecl log(double); double __cdecl pow(double,double);
void * __cdecl memcpy(void*,const void*,unsigned); void * __cdecl memset(void*,int,unsigned); unsigned __cdecl strlen(const char*); int __cdecl strcmp(const char*,const char*); char* __cdecl strcpy(char*,const char*); char* __cdecl strcat(char*,const char*); int __cdecl memcmp(const void*,const void*,unsigned); int __cdecl abs(int);%(ECE)s
#pragma intrinsic(fabs,sqrt,sin,cos,tan,atan,atan2,exp,log,pow,memcpy,memset,strlen,strcmp,strcpy,strcat,memcmp,abs)
#define ABS(x) fabs(x)
typedef struct { undefined4 x,y,z,w; } VEC4;
#define NAN(x) ((x)!=(x))
#define log2(x) (log(x)/0.693147180559945309417)
#define fcos(x) cos(x)
#define fsin(x) sin(x)
#define fptan(x) tan(x)
#define fpatan(y,x) atan2(y,x)
static __inline int ROUND(float f){int r; __asm{fld f} __asm{fistp r} return r;}
extern float HALF_00654180; static __inline int ROUND_HALF(float f){int r; __asm{fld f} __asm{fsub HALF_00654180} __asm{fistp r} return r;}
extern float HALF_00654184; static __inline int ROUND_HALF4(float f){int r; __asm{fld f} __asm{fsub HALF_00654184} __asm{fistp r} return r;}
#define crt_ftol2(x) ((int)(x))
#define crt_CIpow(x,y) pow(x,y)
static __inline float SQRT(float f){float r; __asm{fld f} __asm{fsqrt} __asm{fstp r} return r;}
'''
KW={'if','while','for','switch','return','sizeof','ABS','SQRT','ROUND','ROUND_HALF','ROUND_HALF4','fcos','fsin','fptan','fpatan','sin','cos','tan','atan','atan2','exp','log','sqrt','fabs','memcpy','memset','strlen','strcmp','strcpy','strcat','memcmp','abs','SUB41','SUB42','SUB21','ZEXT14','ZEXT24','SBORROW4','CONCAT44','CONCAT22','CONCAT31','CONCAT13','CONCAT21','CONCAT12','CONCAT11','pow','NAN','log2','crt_ftol2','crt_CIpow','code'}
SIG=re.compile(r'\s*(.*?)\b([A-Za-z_][\w:]*)\s*\((.*?)\)\s*\{(.*)\}\s*$',re.S)
class Src:
  "one export of Ghidra's texts"
  def __init__(s,d): s.d=pathlib.Path(d); s.c={}
  def __call__(s,ad):
    if ad not in s.c:
      f=s.d/(ad+'.c')
      if not f.exists(): s.c[ad]=None; return None
      t=re.sub(r'\bthk_([0-9a-f]{8})',r'FUN_\1',f.read_text(encoding='latin1')); h=[l[2:].replace('G ','G',1).replace('P ','P',1).replace('C ','C',1).replace('R ','R',1).replace('V ','V',1).split('\t') for l in t.splitlines() if re.match(r'//[GPRCV] ',l)]
      t=re.sub(r'^//[GPRCV] .*$','',t,flags=re.M); t=re.sub(r'/\*.*?\*/','',t,flags=re.S); m=SIG.match(t)
      if not m: s.c[ad]=None; return None
      pre=m[1].strip(); conv=''.join(re.findall(r'__\w+',pre)); ret=re.sub(r'__\w+','',pre).strip()
      s.c[ad]=dict(ret=ret,conv=conv,name=m[2],params=m[3].strip(),body=m[4],G={x[0][1:]:x[1:] for x in h if x[0].startswith('G')},V=[x for x in h if x[0].startswith('V')],C=next(((x[0][1:],int(x[1])) for x in h if x[0].startswith('C')),('',0)),P=[(x[0][1:],x[1].split(':')[0]) for x in h if x[0].startswith('P')])
    return s.c[ad]
def args(t):
  o=[];d=0;c=''
  for ch in t:
    if ch in '([{': d+=1
    if ch in ')]}': d-=1
    if ch==',' and d==0: o.append(c); c=''
    else: c+=ch
  return o+[c] if c.strip() else o

BASE=re.compile(r'\b(undefined[1-8]?|byte|char|short|int|uint|ushort|float|double|float10|bool|longlong|ulonglong|void|code|long|ulong|uchar|sbyte|word|dword|int3|int8|HMODULE|HWND|HANDLE|HKEY|LPVOID|DWORD|UINT|BOOL|LPCSTR|LPSTR|LPCWSTR|CHAR|size_t|tagRECT|tagPOINT|RECT|POINT|LARGE_INTEGER|HGLOBAL|HINSTANCE)\b')
def gdecl(n,ty):
  "declaration of a global with Ghidra's own type"
  ty=ty.strip(); m=re.match(r'(.*?)((?:\[\d+\])+)$',ty); arr=''
  if m: ty,arr=m[1].strip(),m[2]
  b=ty.rstrip('* ').strip(); p=ty[len(b):].replace(' ','')
  if b in('pointer','addr'): b,p='undefined4','*'+p
  if b in('string','TerminatedCString','ds'): b,arr='char','[]'
  if b in('unicode','TerminatedUnicode','wchar_t'): b,arr='undefined2','[]'
  if not BASE.fullmatch(b): b='undefined4' if not p else 'int'
  if b=='void' and not p: b='undefined4'
  return f'{b} {p}{n}{arr}'
def fix(t):
  t=re.sub(r'\b(tagRECT|tagPOINT)\b',r'struct \1',t); t=re.sub(r'^(\s*)('+LV+r') = -NAN;',lambda m:f'{m[1]}{asfloat(m[2],"int")} = -1;',t,flags=re.M).replace('-NAN','-__nan')
  "Ghidra notations that are not C"
  t=re.sub(r'(?<![\w.>])((?:[A-Za-z_]\w*)(?:\.m\w+)?)\._(\d+)_([1248])_',lambda m:f'(*(undefined{m[3]}*)((char*)&{m[1]}+{m[2]}))',t)
  t=re.sub(r'\b(\w+)\s+\[(\d+)\]\)',r'\1)',t)
  return t
def calls_in(body):
  "every call FUN_x(...): (name, start, end, args)"
  for m in re.finditer(r'\b((?:thunk_)?FUN_[0-9a-f]{8})\(',body):
    d=0;i=m.end()-1
    while i<len(body):
      if body[i]=='(' : d+=1
      elif body[i]==')':
        d-=1
        if d==0: break
      i+=1
    yield m[1],m.start(),i+1,args(body[m.end():i])
def params(p): return [] if p in('','void') else [x.strip() for x in args(p)]
def ptype(p): m=re.match(r'(.*?)(\w+)$',p); return m[1].strip()
def kind(s):
  "how the function takes its parameters: '' (cdecl), std, fast, this, static"
  regs=[r for _,r in s['P'] if not r.lower().startswith('stack')]; n=len(s['P'])-len(regs); model,purge=s['C']
  if not regs: return 'std' if purge and n else ''
  if set(regs)<={'ECX','EDX','CX','DX','CL','DL'} and (purge==4*n):
    if len(regs)==1 and regs[0][0]=='E' and 'C' in regs[0] and n: return 'this'
    if s['P'][0][1] in('ECX','CX','CL'): return 'fast'
  return 'static'
COOKIE=b'\xb8\x2f\x6a\x00'   # address of ___security_cookie, read by every function that /GS protects
def guarded(ad): return COOKIE in rd(int(ad,16),SIZE[ad])
def frame(ad):
  "how the game's function keeps its stack: A = 16-byte aligned locals, E = no such locals but it names an aligned global, '' = neither"
  b=rd(int(ad,16),12)
  if b[:3]!=b'\x55\x8b\xec': return ''
  return 'A' if b'\x83\xe4\xf0' in b[:9] else '8' if b'\x83\xe4\xf8' in b[:9] else 'E'
DECL=re.compile(r'^  (\w+(?: \*+)?|\w+\s*\*+)\s*(\w*?(?:local|Stack)_([0-9a-f]+)(?:_\w+)?)(?:\s*\[(\d+)\])?;\n',re.M)
TS={'undefined':1,'undefined1':1,'byte':1,'char':1,'bool':1,'short':2,'ushort':2,'undefined2':2,'double':8,'undefined8':8,'longlong':8,'float10':10}
def merge(body,fr,mode,ad=None):
  "put stack variables that lie next to each other and are passed by address back into one object (a vector)"
  L=[]
  for m in DECL.finditer(body):
    ty=m[1].strip(); sz=4 if '*' in ty else TS.get(ty,4); L.append(dict(ty=ty,n=m[2],off=int(m[3],16),cnt=int(m[4]) if m[4] else 0,sz=sz,m=m))
  if not L: return body
  L.sort(key=lambda x:-x['off']); by={x['off']:x for x in L}
  if len(by)!=len(L): return body
  for x in L: x['adr']=bool(x['cnt'] or re.search(r'&'+x['n']+r'\b',body))
  heads=[x for x in L if x['adr'] and (x['cnt'] or x['sz']==4)]
  if not heads: return body
  c=collections.Counter(x['off']%16 for x in heads if x['cnt']*x['sz']>=12 or not x['cnt']).most_common(1); c=c[0][0] if c else 0
  out=[];used=set();sub={}
  for i,x in enumerate(L):
    if x['off'] in used: continue
    al=fr=='A' and x['off']%16==c; nxt=min([x['off']-y['off'] for y in L[i+1:] if y['adr']]+[max(4,x['off']-(16 if fr=='A' else 0))]); cap=16 if mode==5 else 4096 if x['adr'] else 16
    if x['cnt']:
      n=x['cnt']*x['sz']
      if al and n%16 and mode!=2: n=max(16,n//16*16) if nxt>=16 else n
      if ad and x['sz']==4 and guarded(ad):   # /GS protects only functions with a byte array
        sub[x['n']]=f"(({x['ty']} *)U_{x['off']:x})"; out.append((x,al,f"{'__declspec(align(16)) ' if al else ''}char U_{x['off']:x} [{n}];")); used.add(x['off']); continue
      if ad and x['sz']<4 and n>=4 and not guarded(ad):
        sub[x['n']]=f"(({x['ty']} *)U_{x['off']:x})"; out.append((x,al,f"{'__declspec(align(16)) ' if al else ''}undefined4 U_{x['off']:x} [{(n+3)//4}];")); used.add(x['off']); continue
      out.append((x,al,f"{'__declspec(align(16)) ' if al else ''}{x['ty']} {x['n']} [{n//x['sz']}];")); used.add(x['off']); continue
    mem=[x]
    if x['adr'] and x['sz']==4 or al:
      k=4
      while k<cap and k<nxt and (y:=by.get(x['off']-k)) and y['sz']==4 and not y['cnt'] and not y['adr']: mem.append(y); k+=4
      if al: size=max(16,min(cap,nxt)//16*16) if x['adr'] else 16
      elif mode==3 or not x['adr']: size=k
      else: size=max(k,min(cap,nxt))
      if al or len(mem)>1 or size>4:
        t=set(y['ty'] for y in mem); parts=[]
        for q in range(0,size,4):
          y=next((y for y in mem if x['off']-y['off']==q),None)
          y2=by.get(x['off']-q) if q and not y and q<nxt else None
          if y2 and y2['sz']==4 and not y2['cnt'] and not y2['adr'] and y2['off'] not in used: y=y2; mem.append(y)
          parts.append((y['ty'] if y else x['ty'])+f' m{q:x}')
        for y in mem: used.add(y['off']); sub[y['n']]=f"S_{x['off']:x}.m{x['off']-y['off']:x}"
        out.append((x,al,f"{'__declspec(align(16)) ' if al else ''}struct {{ {'; '.join(parts)}; }} S_{x['off']:x};")); continue
    used.add(x['off']); out.append((x,al,None))
  b=DECL.sub(lambda m:'' if any(m[2]==y['n'] for y in L) else m[0],body)
  keep=[ (f"{x['ty']} {x['n']};" if t is None else t) for x,al,t in (out if mode!=4 else out[::-1])]
  if sub: b=re.sub(r'&(?=(?:'+'|'.join(k for k in sub if sub[k][0]=='(')+r')\b(?!\s*\[))','',b) if any(z[0]=='(' for z in sub.values()) else b; b=re.sub(r'\b('+'|'.join(sub)+r')\b',lambda m:sub[m[1]],b)
  return '\n  '+'\n  '.join(keep)+b
def flt(x):
  "an integer literal that Ghidra printed for the bits of a float"
  x=x.strip()
  if re.fullmatch(r'0x[0-9a-f]{8}',x):
    f=struct.unpack('<f',struct.pack('<I',int(x,16)))[0]
    if f==f and 1e-9<abs(f)<1e12: return repr(f)+'f'
  if x=='0x80000000': return '-0.0f'
  return x
def results(b):
  "a result Ghidra found only in a register after the call: name it as the call's result"
  for v in sorted(set(re.findall(r'\bextraout_(?:EAX|ST0)(?:_\d+)?\b',b)),key=len,reverse=True):
    u=[m.start() for m in re.finditer(r'\b'+v+r'\b',b)]; u=[x for x in u if not re.match(v+';',b[x:]) or 'return' in b[b.rfind('\n',0,x):x]]
    if not u: continue
    k=b.rfind('\n',0,u[0]); L=b[:k].split('\n')
    for i in range(len(L)-1,-1,-1):
      if re.match(r'\s*FUN_[0-9a-f]{8}\(',L[i]): L[i]=re.sub(r'^(\s*)',r'\g<1>'+v+' = ',L[i],1); b='\n'.join(L)+b[k:]; break
      if L[i].strip() in('}','') or not L[i].strip(): continue
      if 'FUN_' in L[i] or re.search(r'\bif\b|\belse\b|\bdo\b|while',L[i]): break
  return b
def consts(b):
  "v = 240.0; p = F(x); G(p, v): the constant belongs in the call, and so does the call that was made after it"
  for m in list(re.finditer(r'\n\s*(\w+) = (-?\d+\.\d+(?:e-?\d+)?|-?(?:0x[0-9a-f]+|\d+));(?=\n)',b)):
    v=m[1]
    if len(re.findall(r'\b'+v+r'\b',b))!=3 or m[0] not in b: continue
    i=b.index(m[0]); r=b[i+len(m[0]):]; u=re.search(r'\b'+v+r'\b',r)
    if not u or not re.search(r'[(,]\s*$',r[:u.start()]) or r[:u.start()].count('\n')>3 or re.search(r'[{}]',r[:u.start()]): continue
    st=r[:u.start()].split('\n'); r2=r[:u.start()]+m[2]+r[u.end():]
    n=re.match(r'\n\s*(\w+) = ((?:\(\w+ \*+\))?FUN_[0-9a-f]{8}\([^;]*\));\n([^;]*;)',r2)
    if n and len(re.findall(r'\b'+n[1]+r'\b',r2))==2 and re.search(r'\b'+n[1]+r'\b',n[3]): r2='\n'+re.sub(r'\b'+n[1]+r'\b',lambda _:n[2],n[3])+r2[n.end():]
    b=b[:i]+r2
  return b
def halves(b):
  "ROUND(x - a constant): the game's own inline helper, which subtracts and stores in one go"
  o='';i=0
  while (k:=b.find('ROUND(',i))>=0:
    e=ctree._match(b,k+5); x=b[k+6:e-1].strip(); m=re.fullmatch(r'(.*) - (?:\(float10\))?_?DAT_(006[0-9a-f]{5})',x,re.S)
    if m:
      y=m[1].strip()
      o+=b[i:k]+f'RNDH_{m[2]}('+y+')'; i=e
    else: o+=b[i:k+6]; i=k+6
  return o+b[i:]
RN=r'(?:0x[0-9a-f]+|\d+)'
def blocks(d,o):
  "Ghidra spells out a structure copy and a memset as a loop over ints: turn them back"
  T={}
  for x in d:
    m=re.fullmatch(r'(\w+) (\*+)\s*(\w+)',x)
    if m: T[m[3]]=m[1]+m[2]
  num=lambda x:int(x,0); SZ={'undefined1':1,'char':1,'byte':1,'undefined':1,'undefined2':2,'short':2,'ushort':2}
  for L in ctree.walk(o):
    i=0
    while i<len(L):
      x=L[i]; h=x[0]=='for' and re.fullmatch(r'(\w+) = ('+RN+r'); \1 != 0; \1 = \1 \+ -1',x[1])
      if h and all(y[0]=='s' for y in x[2]):
        n=num(h[2]); B=[y[1] for y in x[2]]; w=re.fullmatch(r'\*(\w+) = (.*)',B[0]) if B else None
        inc=set(re.fullmatch(r'(\w+) = \1 \+ 1',b)[1] for b in B[1:] if re.fullmatch(r'(\w+) = \1 \+ 1',b))
        if w and len(inc)==len(B)-1 and w[1] in inc:
          src=re.fullmatch(r'\*(\w+)',w[2]); dst=w[1]; tail=0; k=i+1; e=4
          if src and src[1] in inc and len(inc)==2:
            sn=src[1]
            for q,(ty,step) in enumerate([('undefined2',2),('undefined1',1)]):
              if k<len(L) and L[k][0]=='s' and re.fullmatch(r'\*\('+ty+r' \*\)(?:'+dst+r'|\(\(int\)'+dst+r' \+ 2\)) = \*\('+ty+r' \*\)(?:'+sn+r'|\(\(int\)'+sn+r' \+ 2\))',L[k][1]): tail+=step; k+=1; e=min(e,step)
            z=n*4+tail; t={4:'i',2:'s',1:'c'}[e]; L[i:k]=[['s',f'*(CPY_{t}{z//e} *){dst} = *(CPY_{t}{z//e} *){sn}']]
          elif len(inc)==1 and re.fullmatch(r'(?:\(\w+ \*+\))?('+RN+')|0.0',w[2]):
            v=re.fullmatch(r'(?:\(\w+ \*+\))?('+RN+')|0.0',w[2]); c=num(v[1]) if v[1] else 0; b=c&255
            if c in(0,0xffffffff,b*0x01010101):
              for ty,step in(('undefined2',2),('undefined1',1)):
                if k<len(L) and L[k][0]=='s' and re.fullmatch(r'\*\('+ty+r' \*\)(?:'+dst+r'|\(\(int\)'+dst+r' \+ 2\)) = '+RN,L[k][1]): tail+=step; k+=1
              L[i:k]=[['s',f'memset({dst},{b if c!=0xffffffff else -1},{n*4+tail})']]
      i+=1
  return d,o
def tidy(s):
  "undo what Ghidra shows but nobody wrote: half-used registers, 64-bit division"
  b=re.sub(r'\b_((?:local|param)_\w+)',r'\1',s['body']); ret=s['ret']
  b=re.sub(r'\n\s*\w+(?:\[\w+\])? = (?:DAT_006a2fb8 \^ [^;]*|[^;]*\^ DAT_006a2fb8);','',b); b=re.sub(r'\n\s*__security_check_cookie\([^;]*\);','',b)   # /GS writes these itself
  for v in set(re.findall(r'CONCAT31\(extraout_var\w*,(\w+)\)',b)): b=re.sub(r'\n  (?:bool|byte|char|undefined1|uchar) '+v+';','\n  int '+v+';',b)
  b=re.sub(r'CONCAT31\(extraout_var\w*,(\w+)\)',r'\1',b); b=re.sub(r'CONCAT22\(extraout_var\w*,(\w+)\)',r'\1',b)
  b=re.sub(r'\((?:int|uint)\)\((\w+) ([/%]) \((?:ulonglong|longlong)\)(\w+)\)',r'(\1 \2 \3)',b)
  b=re.sub(r'\((?:int|uint)\)\(\((?:ulonglong|longlong)\)([^()]+|\([^()]*\)) ([/%]) \((?:ulonglong|longlong)\)(\w+)\)',r'(\1 \2 \3)',b)
  X=r'((?:[^()|&!=<>]|\((?:[^()]|\([^()]*\))*\))+)'
  b=re.sub(r'\(!NAN\('+X+r'\) && !NAN\('+X+r'\)\) &&\s*\1 < \2 != \(\1 == \2\)',r'(\1 <= \2)',b)
  b=re.sub(r'\(NAN\('+X+r'\) \|\| NAN\('+X+r'\)\) \|\|\s*\1 < \2 == \(\1 == \2\)',r'(!(\1 <= \2))',b)
  b=re.sub(r'\((?:int|uint)\)ROUND\(','ROUND(',b)
  rs=re.findall(r'\breturn\b\s*([^;]*);',b)
  if rs and all(re.fullmatch(r'extraout_EAX\w*',r) for r in rs): b=re.sub(r'\breturn\s+extraout_EAX\w*;','return;',b); ret='void'; rs=[]
  if rs and ret in('undefined4','int','uint') :
    k={'CONCAT22':'ushort','CONCAT31':'byte'}
    for f,ty in k.items():
      if any(r.startswith(f) for r in rs) and all(r.startswith(f) or re.fullmatch(r'0x\w+|\d+',r) for r in rs):
        def cut(m):
          
          if not m[1].startswith(f): return m[0]
          a=args(m[1][m[1].index('(')+1:-1]); return 'return '+a[-1].strip()+';' if len(a)==2 and m[1].startswith(f) else m[0]
        b=re.sub(r'\breturn\b\s*([^;]*);',cut,b); ret=ty
  b=re.sub(r'<< \(\(byte\)([^&;\n]*?) & 0x1f\)',r'<< (\1)',b); b=re.sub(r'<< \((\w+) & 0x1f\)',r'<< \1',b); b=re.sub(r'>> \(\(byte\)([^&;\n]*?) & 0x1f\)',r'>> (\1)',b)   # the processor does this by itself
  while (m:=re.search(r"(?:\(bool\))?\('\\x01' - (?=\()",b)):   # 1 - (condition) is Ghidra's way to write its opposite
    e=ctree._match(b,m.end()); b=b[:m.start()]+'('+ctree.neg(re.sub(r'\s+',' ',b[m.end()+1:e-1]))+')'+b[e+1:]
  b=re.sub(r'\(int\)\((\w+|[^()\n]*?) \+ \((?:\1|\(int\)\1) >> 0x1f & (0x[0-9a-f]+|\d+)U?\)\) >> (\d+)',lambda m:f'({m[1]}) / {int(m[2],0)+1}' if int(m[2],0)+1==1<<int(m[3],0) else m[0],b)
  b=re.sub(r'\(-\(uint\)\(([^()]*(?:\([^()]*\)[^()]*)*)\) & ('+RN+r')\) \+ ('+RN+')',lambda m:f'(({m[1]}) ? {int(m[2],0)+int(m[3],0)&0xffffffff:#x} : {m[3]})',b)
  b=re.sub(r'-\(uint\)\(([^()]*(?:\([^()]*\)[^()]*)*)\) & ('+RN+r')(?=[;,)])',r'((\1) ? \2 : 0)',b)
  try: b=halves(consts(results(ctree.text(*blocks(*ctree.parse(b))))))
  except Exception: pass
  return dict(s,body=b,ret=ret)
def literal(i,s,txt):
  "a float constant of the game's read-only data, as the number it is"
  m=re.fullmatch(r'_*(?:DAT|FLOAT)_([0-9a-f]{8})',i)
  if not m or not 0x5b7000<=int(m[1],16)<0x5d4302 or re.search(r'&'+i+r'\b|'+i+r'\s*[\[.]|\b'+i+r' = ',txt): return None
  v=[(x[1],int(x[2])) for x in s['V'] if x[0][1:]==m[1]]
  if not v or any(t not in('float','double','float10','undefined4','undefined8') for t,_ in v) or len({n for _,n in v})>1 or not any(t in('float','double') for t,_ in v): return None
  n=v[0][1]; x=struct.unpack('<f' if n==4 else '<d',rd(int(m[1],16),n))[0] if n in(4,8) else None
  if x is None or x!=x or abs(x) in(float('inf'),) : return None
  t=repr(x); t=t if '.' in t or 'e' in t else t+'.0'; t='('+t+('f' if n==4 else '')+')' if x<0 or str(x)[0]=='-' else t+('f' if n==4 else '')
  return t
IMM=None
def imms(ad):
  "the plain numbers in the game's compare instructions"
  global IMM
  if IMM is None:
    if 1:
      IMM={}
      for a,d in zip(GAME,dis_many([rd(int(a,16),SIZE[a]) for a in GAME])):
        r=set()
        for _,x in d:
          m=re.match(r'(?:cmp|test|sub|and) .*, (-?0x[0-9a-f]+|-?\d+)$',x)
          if m: r.add(int(m[1],0)&0xffffffff)
        IMM[a]=r
  return IMM.get(ad,set())
def guide(b,ad):
  "x < 5 or x <= 4: take the form whose number the game's code really has"
  I=imms(ad); N=r'(?:0x[0-9a-f]+|\d+)'
  f=lambda n: hex(n) if n>9 else str(n)
  def one(m):
    op,k=m[1],int(m[2],0); a={'<':('<=',k-1),'<=':('<',k+1),'>':('>=',k+1),'>=':('>',k-1)}[op]
    return f'{a[0]} {f(a[1])}' if (k&0xffffffff) not in I and ((a[1]&0xffffffff) in I or a[1]==0) and a[1]>=0 else m[0]
  def two(m):
    k,op=int(m[1],0),m[2]; a=('<=',k+1) if op=='<' else ('<',k-1)
    return f'{f(a[1])} {a[0]} ' if (k&0xffffffff) not in I and ((a[1]&0xffffffff) in I or a[1]==0) and a[1]>=0 else m[0]
  b=re.sub(r'(?<=[\w)\]] )(<=?|>=?) (-?'+N+r')(?![\w.])',one,b)
  b=re.sub(r'(?<![\w.\])] )(?<![\w.])-1 < (?=[\w(*])',lambda m:'-1 < ' if 0xffffffff in I else '0 <= ',b)
  return re.sub(r'(?<![-\w.])('+N+r') (<=?) ',two,b)
def vtable(b):
  "(**(code **)(*X + n))(X, ...) is a call through a COM object: those are __stdcall"
  i=0
  while (k:=b.find('(**(code **)(',i))>=0:
    i=k+5
    try: e=ctree._match(b,k+12-1+1); f=ctree._match(b,k)
    except ValueError: continue
    x=re.fullmatch(r'\*(.*?)(?: \+ (?:0x)?[0-9a-f]+)?',b[k+13:e-1],re.S)
    if x and b[f:f+1]=='(':
      a=args(b[f+1:ctree._match(b,f)-1]); y=lambda z:re.sub(r'\s|^\(\w+ ?\*+\)','',z)
      if a and y(a[0])==y(x[1]): b=b[:k]+b[k:].replace('(code **)','(codes **)',1)
  return b
class Unit:
  def __init__(u,src,ad,o):
    u.src,u.ad,u.o=src,ad,o; u.G={}; u.dec={}; u.defs=[]; u.seen={ad}; u.mis=set(); u.cpp=False; u.al=o.get('al',frame(ad) in('E','A'))
  def okparams(u,s): return [p if BASE.match(p) else 'int '+re.sub(r'.*?(\w+)$',r'\1',p) for p in params(s['params'])]
  def order(u,s,ps):
    k=u.o.get('perm',0); regs=[i for i,(_,r) in enumerate(s['P']) if not r.lower().startswith('stack')]; st=[i for i in range(len(ps)) if i not in regs]
    regs.sort(key=lambda i:'CX DX AX SI DI BX'.find(s['P'][i][1][-2:]))
    L=[regs+st,regs[::-1]+st,st+regs,st+regs[::-1],regs[:1]+st+regs[1:],regs[::-1][:1]+st+regs[::-1][1:]][k%6]
    return [ps[i] for i in L],L
  def visit(u,name,s,depth):
    "collect declarations for one function's text; returns its (possibly rewritten) text"
    o=u.o; body=merge(s['body'],frame(name[-8:]),o.get('merge',1),name[-8:]) if o.get('merge',1) else s['body'];
    txt=re.sub(r'"(\\.|[^"])*"','""',body+' '+s['params']); ids=set(re.findall(r'\b[A-Za-z_]\w*\b',txt)); cl=list(calls_in(body))
    loc=set(re.findall(r'^\s+(?!return|goto)(?:\w+\s+)+\**(\w+)(?:\s*\[\w+\])*;',body,re.M))|{re.sub(r'.*?(\w+)$',r'\1',p) for p in params(s['params'])}
    if o.get('litc',1):
      for i in ids-loc:
        if (q:=literal(i,s,body)): body=re.sub(r'\b'+i+r'\b',q,body)
      txt=re.sub(r'"(\\.|[^"])*"','""',body+' '+s['params']); ids=set(re.findall(r'\b[A-Za-z_]\w*\b',txt)); cl=list(calls_in(body))
    for i in ids:
      if (m:=re.fullmatch(r'CPY_([isc])(\d+)',i)): u.G[i]=f"typedef struct {{ {dict(i='int',s='short',c='char')[m[1]]} a[{m[2]}]; }} {i};"
      if i.startswith('RNDH_'): h=i[5:]; u.G[i]=f'extern float HALF_{h}; static __inline int {i}(float f){{int r; __asm{{fld f}} __asm{{fsub HALF_{h}}} __asm{{fistp r}} return r;}}'
    if o.get('ft',1):
      dd,oo=ctree.parse(body); ex={}
      for i in ids-loc:
        m=re.fullmatch(r'_*(?:DAT|FLOAT)_([0-9a-f]{8})',i)
        if m: v=sorted([(int(x[2]),x[1]) for x in s['V'] if x[0][1:]==m[1]],reverse=True); ex[i]=(v[0][1] if v and v[0][0]==4 else '').replace(' ','')
      rets={n:(u.src(n[-8:]) or {}).get('ret','') for n in ids if re.match(r'FUN_[0-9a-f]{8}$',n)}
      b2,T=fixtypes(ctree.text([],oo),dd,params(s['params']),ex,rets,s['ret'])
      if o.get('f10',1): # float10 is only the width of the register, not something the source asked for
        def f1(m): return m[2] if typ(m[2],T,rets) in FT or re.match(r'\d',m[2]) else m[0]
        b2=re.sub(r'\(float10\)()(-?\d+\.\d*(?:e-?\d+)?f|'+LV+r'|\w+\((?:[^()]|\([^()]*\))*\))',f1,b2)
      body='\n'+''.join('  '+x+';\n' for x in dd)+b2; cl=list(calls_in(body))
      s=dict(s,T=T,rets=rets)
    for i in ids-loc:
      if i in s['G']: u.G.setdefault(i,'extern '+gdecl(i,s['G'][i][0])+';')
      elif re.match(r'_*(LAB|switchD)_',i): u.G.setdefault(i,f'extern undefined1 {i};')
      elif m:=re.match(r'_*(?:DAT|PTR|FLOAT|INT|UINT|PTR_\w+|s_\w+)_([0-9a-f]{8})$',i):
        v=sorted([(int(x[2]),x[1]) for x in s['V'] if x[0][1:]==m[1]],reverse=True); u.G.setdefault(i,'extern '+gdecl(i,v[0][1] if v else 'float' if i.startswith('FLOAT') else 'undefined4')+';')
      elif i.startswith('s_'): u.G.setdefault(i,f'extern char {i}[];')
    edits=[]
    for n in sorted({i for i in ids if re.match(r'(thunk_)?FUN_[0-9a-f]{8}$',i)}):
      c=u.src(n[-8:]); mine=[x for x in cl if x[0]==n]; kd=kind(c) if c else ''
      if n==name or n=='FUN_'+u.ad: continue
      if not c: u.dec.setdefault(n,f'int {n}();'); continue
      used=re.search(r'(=|return|[-+*/<>&|(,!])\s*(\(\w+[ *]*\)\s*)*'+n+r'\(',body); ret=c['ret'] or 'int'
      if not BASE.fullmatch(ret.rstrip('* ').strip()): ret='int'
      if ret in('bool','byte','undefined1','char') and (o.get('bool')=='int' and ret=='bool' or re.search(r'extraout_var',s['raw'])): ret='int'
      if re.search(r'extraout_EAX\w* = '+n+r'\(',body): ret='int'
      if ret=='void' and used: ret='float10' if re.search(r'\(float10\)\s*'+n,body) else 'int'
      if not used and ret in('float','double','float10') and mine and kd!='static' and not o.get('keepf'): ret='void'
      if ret.replace(' ','')=='float10': ret='float' if o.get('fret',1) else 'double'
      ps=u.okparams(c); bad=any(len(x[3])!=len(ps) for x in mine)
      if o.get('ft',1) and 'T' in s and not bad:
        for k,p in enumerate(ps):
          m=re.fullmatch(r'undefined4 (\w+)',p)
          if m and (any(typ(x[3][k],s['T'],s['rets']) in FT for x in mine) or o.get('pfloat') and any(re.fullmatch(LV,x[3][k].strip()) for x in mine)): ps=ps[:k]+['float '+m[1]]+ps[k+1:]
          tiny=lambda z: re.fullmatch(r'-?\d+(?:\.\d+)?e-(?:39|4[0-5])f?',z.strip())
          if re.match(r'float (\w+)',ps[k]) and any(tiny(x[3][k]) for x in mine):   # small whole numbers that Ghidra shows as floats
            ps=ps[:k]+['int '+ps[k].split()[-1]]+ps[k+1:]
            for x in mine: x[3][k]=str(struct.unpack('<i',struct.pack('<f',float(x[3][k].strip().rstrip('f'))))[0]) if re.fullmatch(r'-?\d+\.?\d*(?:e-?\d+)?f?',x[3][k].strip()) else x[3][k]; edits.append((x[1],x[2],None,x))
          if re.match(r'float (\w+)',ps[k]):
            for x in mine:
              if typ(x[3][k],s['T'],s['rets']) in UT and re.fullmatch(LV,x[3][k].strip()): x[3][k]=asfloat(x[3][k]); edits.append((x[1],x[2],None,x))
      if kd=='static' and o.get('static',1) and not bad and depth<4 and n[:3]=='FUN':
        f=u.src.found.get(n[4:]); mainopts=u.o   # a static function that is proven already: use the version that was proven, its registers are right
        if f: c=dict(c,**f['s']); u.o=f['o']; ps=u.okparams(c)
        q,L=u.order(c,ps); edits+=[(x[1],x[2],f"{n}({','.join(x[3][i] for i in L)})") for x in mine]
        if n[4:] not in u.seen: u.seen.add(n[4:]); t=u.visit(n,c,depth+1); u.dec[n]=f'static {ret} {n}({", ".join(q) or "void"});'; u.defs.append(f'__declspec(noinline) static {ret} {n}({", ".join(q) or "void"})\n{{{t}}}\n')
        u.o=mainopts; continue
      if kd=='this' and not bad and ps:
        u.cpp=True; u.dec.setdefault(n,f'struct K{n} {{ {ret} {n}({",".join(ps[1:])}); }};'); edits+=[(x[1],x[2],f'((K{n}*)({x[3][0]}))->{n}({",".join(x[3][1:])})') for x in mine]; continue
      cv={'std':'__stdcall','fast':'__fastcall','this':'__fastcall'}.get(kd,'')
      if not bad and o.get('lit',1):
        for x in mine:
          if any('float' in p and '*' not in p and flt(q)!=q.strip() for p,q in zip(ps,x[3])): edits.append((x[1],x[2],f"{n}({','.join(flt(q) if 'float' in p and '*' not in p else q for p,q in zip(ps,x[3]))})"))
      if n in u.dec: continue
      if (o.get('decl')=='kr' or bad): u.mis|={n} if bad else set(); u.dec[n]=f'{ret} {cv if cv!="__fastcall" else ""} {n}();'
      else: u.dec[n]=f'{ret} {cv} {n}({",".join(ps) or "void"});'
    E={}
    for e in edits:
      if e[2] is None: E.setdefault((e[0],e[1]),f"{e[3][0]}({','.join(e[3][3])})")
      else: E[(e[0],e[1])]=e[2]
    edits=[(a,b,t) for (a,b),t in E.items()]
    for a,b,t in sorted(edits,reverse=True):
      if any(a<x<b for x,_,_ in edits if x!=a): # nested call inside an edited one: redo inner text later
        pass
      body=body[:a]+t+body[b:]
    for c in sorted(set(re.findall(r'\b([A-Za-z_]\w*)\s*\(',re.sub(r'"(\\.|[^"])*"','""',body)))-KW-loc):
      if c in u.dec or c in u.G or c==name or BASE.fullmatch(c) or re.match(r'(CPY|RNDH|FUN|thunk|KFUN|K)_?',c) or c in('PTRCODE','codes','__declspec','align'): continue
      if c in IAT: u.dec[c]=f'__declspec(dllimport) int __stdcall {c}();'
      else: u.dec[c]=f'int {c}();'
    com=o.get('com',1); S='s' if com==2 else ''
    if com==1: body=re.sub(r'\(\*\*\(code \*\*\)(\(\*(?:\(int \*\))?(\(?[\w\[\]]+(?:\([^()]*\))?\)?) \+ \w+\)|\*(\w+))\)\((?=\2|\3)',lambda m:m[0].replace('(code **)','(codes **)'),body)
    if com==2: body=body.replace('(code **)','(codes **)')
    if com==1: body=vtable(body)
    body=re.sub(r'(\(float10\)|\(float\))\(\*\*\((codes?) \*\*\)',r'\1(**(\2f **)',body)
    body=re.sub(r'\(\*((?:DAT|param|local|\w*Var\d|PTR)\w*)\)\(',lambda m:f'(*(code{S} *){m[1]})(',body)
    body=re.sub(r'(\(float10\)|\(float\))\(\*\((codes?) \*\)',r'\1(*(\2f *)',body)
    return fix(body)
  def text(u):
    s=u.src(u.ad)
    if not s: return None
    o=u.o; me='FUN_'+u.ad; kd=kind(s); body=u.visit(me,s,0); ps=params(s['params']); ret=s['ret'] or 'int'; tail=''
    if not kd and s['C'][1] and not s['P']: kd='std'; ps=[f'int unused{i}' for i in range(s['C'][1]//4)]
    if ret.replace(' ','')=='float10': ret='float' if o.get('fret',1) else 'double'
    if ret=='bool' and o.get('rint',1): ret='int'
    if o.get('ret'): ret=o['ret']
    if kd=='fast' and o.get('asstatic'): kd='static'
    if kd=='static':
      ps,_=u.order(s,ps); sig=f'__declspec(noinline) static {ret} {me}({", ".join(ps) or "void"})'
      call=f'{me}({", ".join(f"*({ptype(p)}*)&zz[{i}]" for i,p in enumerate(ps))})'; tail=f'extern int zz[]; void zz_caller(void)\n{{ {call}; zz[9]=1; {call}; }}\n'
    elif kd=='this' and u.cpp:
      m=re.match(r'(.*?)(\w+)$',ps[0]); u.dec[me]=f'struct K{me} {{ {ret} {me}({", ".join(ps[1:])}); }};'; sig=f'{ret} K{me}::{me}({", ".join(ps[1:])})'; body=f'\n  {ps[0]} = ({m[1]})this;'+body
    else:
      if kd=='this': ps=ps[:1]+['int unused_edx']+ps[1:]
      if kd=='fast' and len(s['P'])>1 and s['P'][1][1].lower().startswith('stack'): ps=ps[:1]+['int unused_edx']+ps[1:]
      sig=f'{ret} {({"std":"__stdcall","fast":"__fastcall","this":"__fastcall"}.get(kd,""))} {me}({", ".join(ps) or "void"})'
    G=[]
    for i,g in sorted(u.G.items(),key=lambda x:not x[1].startswith('typedef')):
      if i in u.dec: continue
      a=address('_'+i); a=min(a) if a else 0; m=re.match(r'extern (.*)\b'+i+r'((?:\[\d+\])*);$',g)
      if u.al and m and 0x5d5000<=a and not i.startswith('s_'): G+=[f'extern __declspec(align(16)) int AL_{a&~15:08x}[4]; typedef {m[1]}T_{i}{m[2]};\n#define {i} (*(T_{i}*)((char*)AL_{a&~15:08x}+{a&15}))']
      else: G.append(g)
    pre=PRE%dict(F10=o.get('t10','float'),BOOL=o.get('bool','char'),EC='extern "C" {' if u.cpp else '',ECE='}' if u.cpp else '')
    X=('extern "C" {\n','}\n') if u.cpp else ('','')
    dec=[d for d in u.dec.values()]
    return pre+X[0]+'\n'.join(dec+G)+'\n'+X[1]+'\n'+''.join(u.defs)+sig+'\n{'+body+'}\n'+tail
def ghost(s,ad):
  "the game lines the stack up for a vector that no instruction uses any more: put one back"
  if 'align(16)' in merge(s['body'],'A',1,ad): return s
  d,o=ctree.parse(s['body']); return dict(s,body=ctree.text(['__declspec(align(16)) float ghost[4]']+d,[['s','ghost[0] = 0']]+o))
class Tidy:
  def __init__(s,src): s.s=src; s.c={}; s.over={}; s.found={}
  def __call__(s,ad):
    if ad in s.over: return s.over[ad]
    if ad not in s.c:
      x=s.s(ad); s.c[ad]=x and dict(tidy(dict(x,body=guide(x['body'],ad))),raw=x['body'])
      if x and frame(ad)=='A': s.c[ad]=ghost(s.c[ad],ad)
    return s.c[ad]
def emit(src,ad,o):
  u=Unit(src,ad,o); t=u.text()
  if t is None: return None,'c'
  return t,'cpp' if u.cpp else 'c'
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
