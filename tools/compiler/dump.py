"""dump.py: build a variant of a real source file with the logging copy of the compiler (bin_dump) and give back the scheduler's regions.
regions(file, fn, reps) -> list of regions, each a list of dicts (cycle, seq, op, unit, prio, ready, height, succ, lat, flags, busy0, busy2)."""
import sys,re,subprocess,pathlib,os
R=pathlib.Path(__file__).resolve().parent.parent.parent; D=R/'work/try'; D.mkdir(parents=True,exist_ok=True)
sys.path.insert(0,str(R/'tools/compiler'))
if not (R/'toolchain/patched/bin_dump/C2.DLL').exists(): raise SystemExit('toolchain/patched is not there: python3 -I tools/compiler/make.py makes it')
NAMES=None
def opname(op):
    global NAMES
    if NAMES is None:
        import c2ops; NAMES=c2ops.names
    return NAMES[op] if 0<=op<len(NAMES) else hex(op)
def run_dump(src_text,suffix='.c',extra=()):
    c=D/f'dump-{os.getpid()}{suffix}'; c.write_text(src_text); o=c.with_suffix('.obj')
    p=subprocess.run([R/'toolchain/wibo/wibo','toolchain/patched/bin_dump/CL.EXE','/nologo','/c','/O2','/GS',*extra,'/Iinclude','/Itoolchain/msvc7.0/Include',f'/Fo{o.relative_to(R)}',str(c.relative_to(R))],cwd=R,capture_output=True,text=True,errors='replace')
    c.unlink(); o.unlink(missing_ok=True)
    regs=[]; cur=None; last=0
    for l in (p.stdout+p.stderr).split('\n'):
        if not l.startswith('@'): continue
        v=l[1:].split()
        d=dict(cycle=int(v[0]),seq=int(v[1]),op=int(v[2],16) if v[2]!='ffffffff' else -1,unit=int(v[3]),prio=int(v[4],16),ready=int(v[5]),height=int(v[6]),succ=int(v[7]),lat=int(v[8]),flags=int(v[9],16),busy0=int(v[10]),busy2=int(v[11]))
        if cur is None or d['cycle']<last: cur=[]; regs.append(cur)
        last=d['cycle']
        if cur is not None: cur.append(d)
    return regs
def variant(file,fn,reps):
    s=(R/file).read_text()
    m=re.search(r'// PC[^\n]*\n[^\n(]*?\b'+fn+r'\s*\(',s); i=m.start(); j=s.find('\n// PC ',i+5); j=len(s) if j<0 else j
    g=s[i:j]
    for a,b in reps:
        assert a in g,a; g=g.replace(a,b,1)
    return s[:i]+g+s[j:]
def show(reg,only=None):
    for d in reg:
        if d['seq']<0: continue
        if only and opname(d['op']) not in only: continue
        print(f"  c{d['cycle']:3} #{d['seq']:3} {opname(d['op']):8} u{d['unit']} prio {d['prio']:7x} ready {d['ready']:3} height {d['height']:3} succ {d['succ']:2} lat {d['lat']} fl {d['flags']:2x} busy {d['busy0']},{d['busy2']}")
def find(regs,ops):
    """regions that contain all the opcode names in ops (with multiplicity)"""
    out=[]
    for r in regs:
        names=[opname(d['op']) for d in r if d['seq']>=0]
        if all(names.count(o)>=ops.count(o) for o in set(ops)): out.append(r)
    return out
if __name__=='__main__':
    FILE='src/sh4/game/event/building0/ev_building0_etc.c'
    regs=run_dump(variant(FILE,'ev_building0_bd12_elv_set_floor',[]))
    for r in find(regs,['idiv','idiv','fst','fst','fst','fstp']):
        show(r[-22:])

def presched(src_text,fn,suffix='.c',extra=(),bindir='bin_nosched'):
    """the instructions of function fn in the order BEFORE scheduling (built with the copy of the compiler whose scheduler is off)"""
    c=D/f'pre-{os.getpid()}{suffix}'; c.write_text(src_text); o=c.with_suffix('.obj')
    p=subprocess.run([R/'toolchain/wibo/wibo',f'toolchain/patched/{bindir}/CL.EXE','/nologo','/c','/O2','/GS',*extra,'/Iinclude','/Itoolchain/msvc7.0/Include',f'/Fo{o.relative_to(R)}',str(c.relative_to(R))],cwd=R,capture_output=True,text=True,errors='replace')
    c.unlink()
    if not o.exists(): print(p.stdout[-800:]); return None
    t=subprocess.run(['xcrun','llvm-objdump','-d','--x86-asm-syntax=intel',str(o)],capture_output=True,text=True).stdout; o.unlink()
    out=[];on=False
    for l in t.split('\n'):
        m=re.match(r'[0-9a-f]+ <(.*)>:',l)
        if m: on=(m[1].split('@')[0].lstrip('_')==fn) if not m[1].startswith('$') else on; continue
        m=re.match(r'\s+([0-9a-f]+): ((?:[0-9a-f]{2} )+)\s*(.*)',l)
        if m and on: out.append(re.sub(r'\s+',' ',m[3].replace('dword ptr ','').replace('byte ptr ','b ')))
    return out
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
