"""The machine of the behaviour tests: the Xbox program laid out in memory as its headers say, in the processor emulator Unicorn, with everything that
is not game code as a stop. Nothing here knows a function of the game; behave.py does. Needs toolchain/unicorn-venv (docs/xbox/behaviour-tests.md).

Memory:   0x00010000  the program: header and sections of original/xbox-us/default.xbe, .data's zero part too
          0x02000000  stack (1 MB), filled with one pattern before each run, so that a read of a local nobody has set gives both sides the same
          0x03000000  heap (4 MB): what a test lays out for its function
          0x04000000  our compiled function with its tables and constants (1 MB; never compared)
          0x05000000  stops: the return address of the run, one stop for each kernel function, answers with a float
Microsoft's sections (D3D, D3DX, XGRPH, DSOUND, XMV, XPP) cannot be executed: a call into them ends the emulation at the called address, is logged with
its arguments and answered. Microsoft's C library behind the game's code in .text runs as it is; what it asks of the kernel is a stop."""
import sys, os, re, struct, ctypes, pathlib
os.environ.setdefault('UC_IGNORE_REG_BREAK', '1')
from unicorn import Uc, UcError, UC_ARCH_X86, UC_MODE_32, UC_PROT_ALL, UC_PROT_READ, UC_PROT_WRITE, UC_HOOK_BLOCK, UC_ERR_FETCH_PROT, UC_ERR_READ_UNMAPPED, UC_ERR_WRITE_UNMAPPED, UC_ERR_FETCH_UNMAPPED
import unicorn.x86_const as x86                                  # before tools/xbox is on the path: its dis.py has the name of a module of Python's that this one loads
R = pathlib.Path(__file__).resolve().parent.parent.parent.parent; sys.path.insert(0, str(R / 'tools/xbox'))
from xbe import Xbe
IMG, IMG_END = 0x10000, 0xfc4000
STACK, STACK_SIZE = 0x02000000, 0x100000
HEAP, HEAP_SIZE = 0x03000000, 0x400000
OURS, OURS_SIZE = 0x04000000, 0x100000
STOPS, STOPS_SIZE = 0x05000000, 0x4000
RET = STOPS                      # where the function under test returns to
KERNEL = STOPS + 0x1000          # + 4 * ordinal: the kernel's functions
FLOAT = STOPS + 0x2000           # a small piece of code that puts a float on the x87 stack and returns: how a stop answers with a float
TIB = STOPS + 0x3000             # what fs points at
GDT = STOPS + 0x3800
LIB0, LIB1 = 0x17f160, 0x1fc674  # Microsoft's sections, from the start of D3D to the end of XPP
GAME_END = 0x172250
GP = dict(eax=x86.UC_X86_REG_EAX, ebx=x86.UC_X86_REG_EBX, ecx=x86.UC_X86_REG_ECX, edx=x86.UC_X86_REG_EDX, esi=x86.UC_X86_REG_ESI, edi=x86.UC_X86_REG_EDI, ebp=x86.UC_X86_REG_EBP, esp=x86.UC_X86_REG_ESP)
XMM = [x86.UC_X86_REG_XMM0 + i for i in range(8)]
_c = ctypes.CDLL(None); _c.memcmp.argtypes = [ctypes.c_void_p, ctypes.c_void_p, ctypes.c_size_t]
u32 = lambda b, o=0: struct.unpack_from('<I', b, o)[0]
f2i = lambda v: struct.unpack('<I', struct.pack('<f', v))[0]
i2f = lambda v: struct.unpack('<f', struct.pack('<I', v & 0xffffffff))[0]
class Buf:
    """a stretch of the emulated memory that Python and the emulator share"""
    def __init__(s, at, size):
        s.at, s.size = at, size; s.raw = ctypes.create_string_buffer(size + 0x4000); s.p = (ctypes.addressof(s.raw) + 0x3fff) & ~0x3fff
        s.view = memoryview((ctypes.c_char * size).from_address(s.p)).cast('B')
class Crash(Exception): pass
class Result:
    """what a run left behind. .end: 'returned' or how it ended otherwise; .regs; .st0 (float register, if one is left), .fpu: how many x87 registers are in use; .xmm0; .log: the stops; .mem: copies of the compared memory"""
    __slots__ = 'end regs st0 fpu xmm0 log mem popped cov edges ms'.split()

class Machine:
    def __init__(s, cw=0x27f):
        x = s.x = Xbe(); uc = s.uc = Uc(UC_ARCH_X86, UC_MODE_32); s.cw = cw
        s.bufs = {n: Buf(a, z) for n, a, z in (('img', IMG, IMG_END - IMG), ('stack', STACK, STACK_SIZE), ('heap', HEAP, HEAP_SIZE), ('ours', OURS, OURS_SIZE), ('stops', STOPS, STOPS_SIZE))}
        for b in s.bufs.values(): uc.mem_map_ptr(b.at, b.size, UC_PROT_ALL, b.p)
        s.w(IMG, x.b[:x.hdr])
        for nm, va, vs, ra, rs, fl in x.sec: s.w(va, x.b[ra:ra + min(rs, vs)])
        s.w(OURS, b'\xcc' * OURS_SIZE); s.w(LIB0, b'\xf4' * (0x180000 - LIB0))             # D3D's first page is shared with .text and stays executable: hlt everywhere in it
        uc.mem_protect(0x180000, 0x1fc000 - 0x180000, UC_PROT_READ | UC_PROT_WRITE); s.w(0x1fc000, b'\xf4' * (LIB1 - 0x1fc000))
        t = x.thunk; s.kernel = {}
        while x.u32(t): n = x.u32(t) & 0xffff; s.kernel[KERNEL + 4 * n] = n; s.w(t, struct.pack('<I', KERNEL + 4 * n)); t += 4
        s.w(STOPS, b'\xf4' * 0x2000); s.w(FLOAT, b'\xd9\x05' + struct.pack('<I', FLOAT + 0x20) + b'\xc3'); s.w(FLOAT + 0x10, b'\x0f\xae\x15' + struct.pack('<I', FLOAT + 0x24) + b'\xf4')
        seg = lambda base, limit, acc, fl: struct.pack('<Q', limit & 0xffff | (base & 0xffffff) << 16 | acc << 40 | (limit >> 16 & 0xf) << 48 | fl << 52 | (base >> 24 & 0xff) << 56)
        s.w(GDT, bytes(8) + seg(0, 0xfffff, 0x9b, 0xc) + seg(0, 0xfffff, 0x93, 0xc) + seg(TIB, 0x7ff, 0x93, 4)); s.w(TIB, struct.pack('<I', 0xffffffff))
        uc.reg_write(x86.UC_X86_REG_GDTR, (0, GDT, 0x1f, 0)); uc.reg_write(x86.UC_X86_REG_CS, 8); uc.reg_write(x86.UC_X86_REG_FS, 0x18)
        for r in (x86.UC_X86_REG_SS, x86.UC_X86_REG_DS, x86.UC_X86_REG_ES): uc.reg_write(r, 0x10)
        s.set_mxcsr(0x1f80); s.fresh = uc.context_save()
        s.stops = {}             # address -> Stop: functions that do not run but are logged and answered
        s.ranges = {}            # name -> (start, end): whose blocks are counted
        s.hooks = []; s.cov = {}; s.edges = {}; s.last = {}
        s.answers = {}; s.fill = 0xcd; s.limit = 20_000_000      # instructions from one stop to the next: by count and not by the clock, so a run ends at the same place each time, however busy the computer is
        s.base = {}              # what 'img' and 'heap' hold before a test writes its own values: compared and put back page by page
        for n in ('img', 'heap'): b = s.bufs[n]; s.base[n] = Buf(b.at, b.size); s.base[n].view[:] = b.view
    # ---- memory
    def buf(s, a, n=1):
        for b in s.bufs.values():
            if b.at <= a and a + n <= b.at + b.size: return b
        raise Crash(f'{a:#x} is not in memory')
    def w(s, a, d): b = s.buf(a, len(d)); o = a - b.at; b.view[o:o + len(d)] = d
    def r(s, a, n): b = s.buf(a, n); o = a - b.at; return bytes(b.view[o:o + n])
    def w32(s, a, *v): s.w(a, struct.pack(f'<{len(v)}I', *(q & 0xffffffff for q in v)))
    def w16(s, a, *v): s.w(a, struct.pack(f'<{len(v)}H', *(q & 0xffff for q in v)))
    def w8(s, a, *v): s.w(a, bytes(q & 0xff for q in v))
    def wf(s, a, *v): s.w(a, struct.pack(f'<{len(v)}f', *v))
    def r32(s, a): return u32(s.r(a, 4))
    def rf(s, a): return struct.unpack('<f', s.r(a, 4))[0]
    def patch(s, a, d):
        """changes the program for good (all runs): only for stops"""
        s.w(a, d); s.base['img'].view[a - IMG:a - IMG + len(d)] = d; s.flush()
    def flush(s): s.uc.ctl_flush_tb()
    def set_mxcsr(s, v): s.w32(FLOAT + 0x24, v); s.uc.emu_start(FLOAT + 0x10, RET)
    # ---- counting what was run
    def count(s, name, a, b):
        """count the blocks run in [a, b)"""
        s.ranges[name] = (a, b); s.cov[name] = {}; s.edges[name] = set(); s.last[name] = 0
        def hook(uc, at, size, data, cov=s.cov[name], edges=s.edges[name], last=s.last, n=name): cov[at] = max(size, cov.get(at, 0)); edges.add((last[n], at)); last[n] = at
        s.hooks.append(s.uc.hook_add(UC_HOOK_BLOCK, hook, begin=a, end=b - 1))
    def uncount(s):
        for h in s.hooks: s.uc.hook_del(h)
        s.hooks = []; s.ranges = {}; s.cov = {}; s.edges = {}; s.last = {}
    # ---- running
    def delta(s):
        """every page of the program and the heap that differs from the state before the test: {address: bytes}"""
        out = {}
        for n in ('img', 'heap'):
            b, c = s.bufs[n], s.base[n]
            for o in range(0, b.size, 0x20000):
                z = min(0x20000, b.size - o)
                if _c.memcmp(b.p + o, c.p + o, z):
                    for q in range(o, o + z, 0x1000):
                        if _c.memcmp(b.p + q, c.p + q, 0x1000): out[b.at + q] = bytes(b.view[q:q + 0x1000])
        return out
    def reset(s, changed=None):
        """back to the state before the test. changed: the pages to put back (from delta); without it: all"""
        if changed is None:
            for n in ('img', 'heap'): ctypes.memmove(s.bufs[n].p, s.base[n].p, s.bufs[n].size)
        else:
            for a in changed: b = s.buf(a); ctypes.memmove(b.p + a - b.at, s.base['img' if b.at == IMG else 'heap'].p + a - b.at, 0x1000)
        b = s.bufs['stack']; ctypes.memset(b.p, s.fill, b.size); s.w(TIB, struct.pack('<I', 0xffffffff) + bytes(0x7fc))
    def call(s, at, args=b'', regs=None, answers=None, limit=None):
        """runs the function at an address: args: the bytes on the stack behind the return address. Memory must have been set before (reset, then the test's own)"""
        uc = s.uc; uc.context_restore(s.fresh); uc.reg_write(x86.UC_X86_REG_FPCW, s.cw)
        esp = STACK + STACK_SIZE - 0x1000; s.w(esp, args); esp -= 4; s.w32(esp, RET); s.log = []; s.answers = {k: list(v) if isinstance(v, (list, tuple)) else v for k, v in (answers or {}).items()}
        g = dict(eax=0xa1a1a1a1, ebx=0xb1b1b1b1, ecx=0xc1c1c1c1, edx=0xd1d1d1d1, esi=0xe1e1e1e1, edi=0xf1f1f1f1, ebp=0x91919191, **{}); g.update(regs or {}); g['esp'] = esp
        for k, v in g.items(): uc.reg_write(GP[k], v & 0xffffffff)
        uc.reg_write(x86.UC_X86_REG_EFLAGS, 0x202)
        for r in XMM: uc.reg_write(r, int.from_bytes(bytes([0xc2]) * 16, 'little'))
        for n in s.last: s.last[n] = 0
        res = Result(); pc = at; end = None; steps = 0
        while end is None:
            err = None
            try: uc.emu_start(pc, RET, count=limit or s.limit)
            except UcError as e: err = e
            pc = uc.reg_read(x86.UC_X86_REG_EIP); steps += 1
            if err is None and pc == RET: end = 'returned'; break
            if steps > 200000: end = 'too many stops'; break
            if err is not None and err.errno == UC_ERR_FETCH_PROT: to = pc
            elif err is None and s.is_stop(pc - 1): to = pc - 1
            elif err is None: end = 'did not end'; break
            else: end = f'{err} ' + ('in the function itself' if any(a <= pc < b for a, b in s.ranges.values()) or OURS <= pc < OURS + OURS_SIZE else f'at {pc:#x}'); break
            try: pc = s.stop(to)
            except Crash as c: end = f'{c}'; break
        res.end = end; res.log = s.log; res.regs = {k: uc.reg_read(v) for k, v in GP.items()}; res.popped = res.regs['esp'] - (esp + 4)
        sw = uc.reg_read(x86.UC_X86_REG_FPSW); res.fpu = -(sw >> 11 & 7) & 7; res.st0 = uc.reg_read(x86.UC_X86_REG_FP0 + (sw >> 11 & 7)) if res.fpu else None; res.xmm0 = uc.reg_read(x86.UC_X86_REG_XMM0) & 0xffffffff
        return res
    def is_stop(s, a): return s.r(a, 1) == b'\xf4' and (a in s.stops or a in s.kernel or STOPS <= a < STOPS + STOPS_SIZE or LIB0 <= a < LIB1)      # a hlt of ours, and not a run that was cut off behind a byte F4
    def stop(s, to):
        """a call of something that does not run: log it, answer it -> where to go on"""
        uc = s.uc; esp = uc.reg_read(GP['esp']); back = s.r32(esp); st = s.stops.get(to)
        if st is None:
            if to in s.kernel: raise Crash(f'the kernel\'s function {s.kernel[to]} was called (from {back:#x}), which has no answer here')
            raise Crash(f'{to:#x} was called (from {back:#x}), which has no answer here')
        raw = s.r(esp + 4, st.nargs); regs = {k: uc.reg_read(v) for k, v in GP.items()}
        args = st.read(s, raw, regs); s.log.append((st.name, *args)); v = st.answer
        if st.name in s.answers: v = s.answers[st.name]
        if isinstance(v, list): v = v.pop(0) if v else 0
        if callable(v): v = v(s, raw, regs)
        for k in ('ecx', 'edx'): uc.reg_write(GP[k], 0x7e7e7e7e)          # what a called function may destroy is destroyed
        for r in XMM: uc.reg_write(r, int.from_bytes(bytes([0x7d]) * 16, 'little'))
        if st.ret == 'f':                                                  # the answer in st0: through a piece of code that loads it and returns
            s.wf(FLOAT + 0x20, float(v or 0.0)); uc.reg_write(GP['eax'], 0x7e7e7e7e)
            if st.pop: s.w32(esp + st.pop, back); uc.reg_write(GP['esp'], esp + st.pop)
            return FLOAT
        v = int(v or 0); uc.reg_write(GP['eax'], v & 0xffffffff)
        if st.ret == 'q': uc.reg_write(GP['edx'], v >> 32 & 0xffffffff)
        if st.ret == 'v': uc.reg_write(GP['eax'], 0x7e7e7e7e)
        uc.reg_write(GP['esp'], esp + 4 + st.pop); return back

class Stop:
    """A function that is not run. kinds: its parameters, one letter each: i whole number or address that is compared as it is, f float, q 8 bytes, d double,
    p address: compared as it is, or, when it points into the stack, by the 16 bytes there; pN: address and N bytes there; PN: the N bytes there alone;
    o: address the called function writes to: where it points, not what lies there; x: not compared; vN: a structure of N bytes by value. In front of a letter: < it comes in ecx, > in edx (fastcall).
    ret: i whole number, f float in st0, q in edx:eax, v nothing. pop: does the callee clear the stack (stdcall, fastcall)?"""
    def __init__(s, name, kinds='', ret='i', callee_pops=False, answer=0):
        s.name = name; s.kinds = [(a, b, int(c or 0)) for a, b, c in re.findall(r'([<>]?)([a-zP])(\d*)', kinds)]; s.ret = ret; s.answer = answer
        s.size = lambda k: 8 if k[1] in 'qd' else k[2] if k[1] == 'v' else 4
        s.nargs = sum(s.size(k) for k in s.kinds if not k[0]); s.pop = s.nargs if callee_pops else 0
    def read(s, m, raw, regs):
        o = 0; out = []
        for k in s.kinds:
            reg, c, size = k; n = s.size(k)
            if reg: d = struct.pack('<I', regs['ecx' if reg == '<' else 'edx'])
            else: d = raw[o:o + n]; o += n
            if c in 'if': out.append(u32(d)); continue
            if c in 'qdv': out.append(d.hex()); continue
            if c == 'x': continue
            v = u32(d); n = size or 16
            if c == 'o': out.append('stack' if STACK <= v < STACK + STACK_SIZE else v); continue
            try: there = m.r(v, n).hex()
            except Crash: there = '?'
            if c == 'P': out.append(there)
            elif STACK <= v < STACK + STACK_SIZE: out.append('stack:' + there)
            elif size: out.append(f'{v:#x}:' + there)
            else: out.append(v)
        return out
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
