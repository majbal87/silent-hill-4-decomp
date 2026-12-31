"""Name Microsoft's library functions inside the Xbox program, with open-source code alone. Writes work/xbox/libnames.tsv.
Nothing of Microsoft's kit is used or fetched. Two open projects are, and each names functions its own way:
  signature  XbSymbolDatabase (Cxbx-Reloaded project, MIT licence): byte patterns of known library functions, tried on the program's code.
             The patterns and their names were written by that project's people. Its tool XbSymbolDatabaseCLI is built here from source.
  xtlid      The program's own section .XTLID is a list of pairs (number, address): one per library function the linker put in.
             The project XboxDev/xtlid (MIT licence) has a table from these numbers to names (src/xtlid.xml). The table says nothing of how it was made.
Both are fetched once into toolchain/downloads/ (not tracked by git) at the commits named below, with a plain anonymous git clone.
Columns of the result: address, name, library, how found, section, kind, detail (the signature tool's line: calling convention and arguments).
  how found = "signature", "xtlid 0x<number>", or both when both give the same name for the address. Where the two spell a name differently,
  the address has two rows. A row of kind "offset" is no address: it is a number the signature tool worked out (a place inside an object).
Then it checks the names against the program: how many of the game's call targets (work/xbox/calls.tsv, from tools/xbox/calls.py) got a name,
whether the two ways agree where both name an address, and whether each named function gives back as many stack bytes ("ret N") as its arguments say.
Usage: python3 -I tools/xbox/libnames.py [--kernel] [--targets]
       --kernel    also check the names tools/xbox/kernel.py prints against the open kernel list of the nxdk project (fetched once, CC0 licence)
       --targets   list every call target of the game in the library sections with its name"""
import sys, re, struct, subprocess, pathlib, collections, ast
R = pathlib.Path(__file__).resolve().parent.parent.parent; sys.path.insert(0, str(R / 'tools/xbox'))
from xbe import Xbe, DEFAULT
import importlib.util
_a = sys.argv; sys.argv = [_a[0], '0']   # dis.py wants an argument when it is loaded (as tools/xbox/calls.py does it)
_s = importlib.util.spec_from_file_location('xbox_dis', R / 'tools/xbox/dis.py'); _m = importlib.util.module_from_spec(_s); _s.loader.exec_module(_m); dis = _m.dis; sys.argv = _a
DL = R / 'toolchain/downloads'
SDB = (DL / 'xbsymboldatabase', 'https://github.com/Cxbx-Reloaded/XbSymbolDatabase.git', '20eced544726f5558c5a408458f38a086cc4e543')
XTL = (DL / 'xtlid', 'https://github.com/XboxDev/xtlid.git', '4c76295326efd4fa16c3298635909c9767c180f2')
NXDK = (DL / 'nxdk-xboxkrnl/xboxkrnl.exe.def', 'https://raw.githubusercontent.com/XboxDev/nxdk/master/lib/xboxkrnl/xboxkrnl.exe.def')
LIBS = 0x172251   # game code stands below this address (see tools/xbox/calls.py)
run = lambda *c, **k: subprocess.run(list(map(str, c)), capture_output=True, text=True, **k)

def fetch(where, url, commit):
    """the open project at one fixed commit, in <where>/src; nothing is sent but the request for the public repository"""
    src = where / 'src'
    if not (src / '.git').exists():
        where.mkdir(parents=True, exist_ok=True); print(f'fetching {url} into {src}')
        r = run('git', '-c', 'credential.helper=', 'clone', '-q', url, src, env={'GIT_TERMINAL_PROMPT': '0', 'PATH': '/usr/bin:/bin'})
        if r.returncode: sys.exit(r.stderr)
    r = run('git', '-C', src, 'rev-parse', 'HEAD')
    if r.stdout.strip() != commit:
        r = run('git', '-C', src, 'checkout', '-q', commit)
        if r.returncode: sys.exit(f'{src}: cannot go to commit {commit}: {r.stderr}')
    return src

def build(src, where):
    """XbSymbolDatabaseCLI from source with the system's C compiler. The project builds with CMake; these are the same files and settings
    (its CMake files ask for C11 with the compiler's extensions, which is -std=gnu11; plain -std=c11 fails in its macros)."""
    exe = where / 'build/XbSymbolDatabaseCLI'
    if not exe.exists():
        exe.parent.mkdir(parents=True, exist_ok=True); print(f'building {exe}')
        r = run('cc', '-std=gnu11', '-O2', '-w', '-I', src / 'include', '-I', src / 'src/OOVPADatabase', src / 'src/lib/libXbSymbolDatabase.c',
                *sorted((src / 'src/OOVPADatabase').glob('*.c')), src / 'src/cli/main.c', '-o', exe, '-lpthread')
        if r.returncode: sys.exit(r.stderr[-3000:])
    return exe

def signatures(exe, xbe):
    """[(address, library, kind, name, detail)] from the tool's own output; -e adds calling convention and arguments"""
    r = run(exe, xbe, '-e')
    if r.returncode: sys.exit(f'{exe} failed: {r.stderr[-2000:]}')
    out = []
    for l in r.stdout.split('\n'):
        m = re.match(r'(\w+?)__(FUN|VAR|UNK)__(.*) = 0x([0-9a-f]+)$', l.strip())
        if not m:
            if l.strip(): print('not understood:', l)
            continue
        lib, k, rest, a = m[1], m[2], m[3], int(m[4], 16)
        if k == 'FUN': conv, rest = rest.split('__', 1); name, args = rest.split('(', 1); out.append((a, lib, 'function', name, f'{conv}({args}'))
        else: out.append((a, lib, 'variable', rest, ''))
    return out

def xtlid_table(src):
    T = {}; lib = None
    for l in (src / 'src/xtlid.xml').read_text().split('\n'):
        m = re.search(r'<lib name="([^"]+)"', l)
        if m: lib = m[1]
        m = re.search(r'<func id="0x([0-9a-f]+)" name="([^"]+)"', l)
        if m: T[int(m[1], 16)] = (lib, m[2])
    return T

SECT = {'XAPILIB': ('.text', 'XPP', '.data', '.rdata'), 'D3D': ('D3D',), 'D3DX8': ('D3DX',), 'XGRAPHICS': ('XGRPH',), 'DSOUND': ('DSOUND',), 'XMV': ('XMV',)}   # where each library's code and data stand in this program
HEADER_NAME = {'D3D': 'D3D8', 'XGRAPHICS': 'XGRAPHC'}   # the xtlid table's library names -> the names in the program's header
ALIAS = {'D3D_g_pDevice': 'D3D__pDevice', 'g_DeviceType_Gamepad': 'XDEVICE_TYPE_GAMEPAD_TABLE', 'g_DeviceType_IRDongle': 'XDEVICE_TYPE_IR_REMOTE_TABLE'}
def same(sig, xt):
    """do the two projects mean one name? They spell a few differently: the signature tool adds _<stack bytes> or __r<n> to some names
    and writes D3D_ where the table writes Direct3D_. Three variables have another name in each project (ALIAS); that these mean the same
    thing is judged from the names, and each such pair is printed."""
    s = re.sub(r'(__r\d+|_\d+)$', '', sig)
    return s == xt or s.replace('D3D_', 'Direct3D_', 1) == xt or ALIAS.get(sig) == xt

def ret_bytes(x, a):
    """the number after the first 'ret' of the function at a (0 for a plain ret), or None when it jumps on or no ret comes in 0x300 bytes"""
    for at, s in dis(x.rd(a, 0x300), a):
        m = re.match(r'ret[nl]?\s*(0x[0-9a-f]+|\d+)?$', s)
        if m: return int(m[1], 0) if m[1] else 0
        if s.startswith('jmp') and at == a: return None
        if s.startswith('int3'): return None
    return None

def kernel_check():
    f, url = NXDK
    if not f.exists():
        f.parent.mkdir(parents=True, exist_ok=True); print(f'fetching {url}')
        r = run('curl', '-sfL', '-o', f, url)
        if r.returncode: sys.exit('could not fetch the kernel list')
    L = {}
    for l in f.read_text().split('\n'):
        m = re.match(r'\s+@?(\w+?)(@\d+)?\s+@\s*(\d+)\s+NONAME( DATA)?', l)
        if m: L[int(m[3])] = (m[1], bool(m[4]))
    src = (R / 'tools/xbox/kernel.py').read_text(); N = ast.literal_eval(re.search(r'NAMES = (\{.*?\})', src, re.S)[1])
    x = Xbe(); a = x.thunk; imp = []
    while x.u32(a): imp.append(x.u32(a) & 0x7fffffff); a += 4
    bad = [(n, N.get(n), L.get(n)) for n in sorted(imp) if n not in N or n not in L or (N[n].rstrip('*'), N[n].endswith('*')) != L[n]]
    print(f'kernel: the program imports {len(imp)} numbers; the nxdk list has {len(L)} (numbers {min(L)} to {max(L)}); kernel.py names {len(N)}')
    print(f'kernel: {len(imp) - len(bad)} of {len(imp)} imports have the nxdk list\'s name and kind (function or variable) in kernel.py; {len(bad)} differ')
    for n, ours, theirs in bad: print(f'  {n}: kernel.py {ours}, list {theirs}')

if __name__ == '__main__':
    if not DEFAULT.is_file(): sys.exit(__doc__)
    x = Xbe(); sdb = fetch(*SDB); xtl = fetch(*XTL); exe = build(sdb, SDB[0])
    G = signatures(exe, DEFAULT); T = xtlid_table(xtl)
    nm, va, vs, ra, rs, fl = next(s for s in x.sec if s[0] == '.XTLID'); d = x.rd(va, vs)
    P = [struct.unpack_from('<II', d, 8 * i) for i in range(len(d) // 8)]
    first, P = P[0], P[1:]   # the first pair is (0, the kit's build number)
    unknown = [(i, a) for i, a in P if i not in T]
    rows = {}   # (address, name) -> [library, how, kind, detail]
    called = set()   # every place a call instruction (E8) leads to, from any section with code; the xtlid table does not say what is a function
    for snm, sva, svs, sra, srs, sfl in x.sec:
        if not sfl & 4: continue
        b = x.b[sra:sra + srs]; q = b.find(b'\xe8')
        while q >= 0 and q + 5 <= len(b): called.add((sva + q + 5 + struct.unpack_from('<i', b, q + 1)[0]) & 0xffffffff); q = b.find(b'\xe8', q + 1)
    for a, lib, kind, name, detail in G:
        if x.where(a) is None: kind = 'offset'
        rows.setdefault((a, name), [lib, 'signature', kind, detail])
    agree = differ = 0; spelled = []
    sig_at = collections.defaultdict(list)
    for a, lib, kind, name, detail in G: sig_at[a].append((name, kind, detail, lib))
    for i, a in P:
        if i not in T: continue
        lib, name = T[i]; lib = HEADER_NAME.get(lib, lib); hit = [s for s in sig_at.get(a, []) if same(s[0], name)]
        if hit:
            agree += 1; rows.pop((a, hit[0][0]), None)
            if hit[0][0] != name: spelled.append((a, name, hit[0][0]))
            old = rows.get((a, name)); how = f'xtlid {i:#x}' if not old else old[1].replace(', signature', '') + f', {i:#x}'
            rows[(a, name)] = [lib, how + ', signature', hit[0][1], hit[0][2]]
        else:
            if a in sig_at: differ += 1; spelled.append((a, name, ' / '.join(s[0] for s in sig_at[a]) + '   <- not the same name'))
            old = rows.get((a, name))
            rows[(a, name)] = [lib, (old[1] + f', {i:#x}') if old else f'xtlid {i:#x}', 'function' if a in called else 'not known', '']
    out = R / 'work/xbox/libnames.tsv'; out.parent.mkdir(parents=True, exist_ok=True)
    out.write_text('address\tname\tlibrary\thow found\tsection\tkind\tdetail\n' + ''.join(
        f'{a:#x}\t{n}\t{v[0]}\t{v[1]}\t{x.where(a) or "-"}\t{v[2]}\t{v[3]}\n' for (a, n), v in sorted(rows.items())))
    named = collections.defaultdict(list)
    for (a, n), v in sorted(rows.items()):
        if v[2] != 'offset': named[a].append((n, v[1]))
    c = collections.Counter('both' if 'xtlid' in v[1] and 'signature' in v[1] else v[1].split()[0] for v in rows.values())
    print(f'{out.relative_to(R)}: {len(rows)} rows, {len(named)} different addresses; by both ways {c["both"]}, signature only {c["signature"]}, xtlid only {c["xtlid"]}')
    print(f'signature tool: {len(G)} lines ({sum(k == "function" for _, _, k, _, _ in G)} functions). .XTLID: first pair {first[0]:#x}, {first[1]} (the kit\'s build number), '
          f'then {len(P)} pairs for {len({a for i, a in P})} different addresses; {len(unknown)} numbers the table does not know')
    wrong = [(i, a) for i, a in P if i in T and x.where(a) not in SECT.get(T[i][0], ())]
    print(f'.XTLID against the program: {len(P) - len(wrong) - len(unknown)} of {len(P)} addresses lie in the section of the library the table names for the number; {len(wrong)} do not')
    both = len({a for i, a in P} & set(sig_at))
    print(f'the two ways against each other: {both} addresses are named by both; the same name at {agree} pairs, another name at {differ}; spelled differently by the two projects:')
    for a, n, s in spelled: print(f'    {a:#x}  xtlid {n}   signature {s}')
    # the game's call targets
    f = R / 'work/xbox/calls.tsv'
    if not f.exists(): sys.exit('work/xbox/calls.tsv is missing: run python3 -I tools/xbox/calls.py first')
    tg = collections.defaultdict(set)
    for l in f.read_text().split('\n')[1:]:
        q = l.split('\t')
        if len(q) > 5 and int(q[0], 16) < LIBS and (q[5] != '.text' or int(q[4], 16) >= LIBS): tg[q[5]].add(int(q[4], 16))
    how = lambda a, w: any(w in h for n, h in named.get(a, []))
    print('the game\'s call targets (direct calls and jumps from game code, tools/xbox/calls.py):')
    print('  section   targets   named   by xtlid   by signature   not named')
    for s in ('D3D', 'DSOUND', 'XMV', 'XPP', 'D3DX', 'XGRPH', '.text'):
        t = tg.get(s, set()); no = sorted(a for a in t if a not in named)
        print(f'  {s:8} {len(t):6} {sum(a in named for a in t):8} {sum(how(a, "xtlid") for a in t):8} {sum(how(a, "signature") for a in t):12}      ' + ' '.join(f'{a:#x}' for a in no[:30]) + (' ...' if len(no) > 30 else ''))
    four = set().union(*(tg.get(s, set()) for s in ('D3D', 'DSOUND', 'XMV', 'XPP')))
    print(f'  D3D + DSOUND + XMV + XPP: {sum(a in named for a in four)} of {len(four)} named')
    # stack bytes given back against the arguments the signature tool states
    ok = bad = skip = 0; badl = []
    for a, lib, kind, name, detail in G:
        if kind != 'function' or x.where(a) is None: continue
        conv, args = detail.split('(', 1); A = [p.split()[0] for p in args.rstrip(')').split(', ') if p.strip()]
        want = sum(4 if p == 'psh' else 8 if p == 'psh2' else 0 for p in A) if conv in ('stdcall', 'thiscall', 'fastcall') else 0
        if any(p == 'unk' for p in A): skip += 1; continue
        got = ret_bytes(x, a)
        if got is None: skip += 1
        elif got == want: ok += 1
        else: bad += 1; badl.append(f'    {a:#x} {name}: {detail} wants ret {want}, the function has ret {got}')
    print(f'stack bytes given back against the stated arguments (signature rows that are functions): {ok} fit, {bad} do not, {skip} cannot be told (the function jumps on, has no ret near, or an argument is unknown)')
    for l in badl: print(l)
    if '--targets' in sys.argv:
        for s in ('D3D', 'DSOUND', 'XMV', 'XPP', 'D3DX', 'XGRPH', '.text'):
            for a in sorted(tg.get(s, ())): print(f'{s}\t{a:#x}\t' + (' | '.join(f'{n} ({h})' for n, h in named[a]) if a in named else '?'))
    if '--kernel' in sys.argv: kernel_check()
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
