"""Which of several identical functions is called? The linker made functions with the same bytes one, so the program shows that one of them is called at
a place, and not which. The PS2 prototype has them apart. This tool asks it: does its function of the same name call the same one as ours?
Usage: python3 -I tools/same_bytes_calls.py        the counts, and every call where the prototype speaks for another function
       python3 -I tools/same_bytes_calls.py -v     all calls that the prototype does not confirm, one by one
Needs the objects of the last build (python3 -I tools/link/build.py) and the prototype (docs/setting-up.md). It changes nothing.

This is evidence and not proof. The prototype is three months older than the game and made for another machine, so its function can call another one than
the PC's did. And it is compared function by function: that our function and the prototype's both call X, not that they do so at the same line.

How: the prototype's file still has its list of relocations, which names the target of every call, for the levels' functions too, whose code is not in
the file. A function of ours is compared with the prototype's of the same name, in the file of the same name where there are several. WinMain is compared with
the four functions of the prototype's main.c whose work it does (RENAMED below).
What counts as a call: a call or jump from one of our functions to a place where two or more functions of ours have the bytes. One that nothing in our source
calls counts too: perhaps nothing calls it because we named its twin. Not looked at: tables that hold the
address of such a function, and inline functions of headers.

The kinds:
  same       the prototype's function calls the function that we name
  another    it does not, but it calls another one of the same identical group, more often than ours does: the list to look at. At the place of the empty functions (0x401000),
             where over a hundred of ours have the bytes, this says little: the prototype's function calls several of them.
  through    it calls the one we name through a function in between. On the PC that one is part of its caller: the compiler put it there, or the source has
             it no longer
  otherwise  it does something else there. Read one by one and written down in READ below, with the reason
  nobody     the prototype has no function of the caller's name"""
import sys, struct, csv, bisect, collections, pathlib
R = pathlib.Path(__file__).resolve().parent.parent; sys.path[:0] = [str(R / 'tools/link'), str(R / 'tools')]
PROTO = 'original/ps2-e3-prototype/SLUS_208.73'; EMPTY = 0x401000
RENAMED = {'WinMain': ['main', 'ColdInit', 'WarmInit', 'MainLoop']}
# What the prototype does where it calls neither the function we name nor another of its group. {name we use, or (name, caller): (reason, names)}: it counts
# only if the prototype's caller calls one of `names`. None: the prototype has no function of the name we use. (): nothing is asked. A name that is new here has to be read first
VEC = 'four numbers copied: the PS2 does it in line, with one load and one store of 16 bytes', ()
TEX = 'a texture: the PS2 takes it from its own store of textures (sgStaticTexture, sgTexManageTexture)', ('sgStaticTexture', 'sgTexManageTexture', 'GetTEX0')
UNIT = 'the prototype goes through EventUnitReset, and there through a pointer to the function we name', ('EventUnitReset', 'CancelActionCreate', 'SubwayEscalatorMoveCreate')
READ = {
    'sgVectorCopy': VEC, 'sgQuatCopy': VEC, 'sgTexArcGetTexture': TEX, 'sgAnmDataNth': TEX, 'CancelActionReset': UNIT, 'SubwayEscalatorMoveTimerReset': UNIT, 'CMStandTimerReset': UNIT,
    'sgQuatSlerp': ('the prototype calls sgVu0QuatSlerp, the same for the PS2\'s vector unit; so it is with sgQuatMul and sgQuatMulVector, everywhere', ('sgVu0QuatSlerp',)),
    'sfPrintfEXT': ('the prototype calls scePrintf: a message, and on the PC messages do nothing', ('scePrintf',)),
    'sgEMRenderDrawVU1PartWait': ('the prototype calls sgEMRenderDrawVU1PartPrepare, which our source does not have: perhaps that one is meant, empty on the PC', ('sgEMRenderDrawVU1PartPrepare',)),
    ('GameObjGetWorkEvent', 'ev_forest0_fr20_walk_jasper_exec'): ('the prototype has this in ev_forest0_fr20_walk_jasper_moveevhit, and calls GameObjGetWorkTEvent there, which has the same bytes too', ('ev_forest0_fr20_walk_jasper_moveevhit',)),
    ('sgDmaDrawPathWait', 'draw_rights'): ('the prototype calls nothing here: which of the empty functions it is, is not known (docs/stand-ins.md)', ()),
    **{n: ('the PC\'s own code: the prototype has nothing like it at this place', None) for n in 'sysError pcEmpty deviceEmpty pcSoundSetOutput saveMakeFile xbSaveOpen xbSaveHasDrive xbSaveGetBlocks xbSaveMakeRoom xbSaveCheckDrive xbSaveVerify'.split()}}

def prototype():
    """-> {(section, address, name): Counter of the names it calls}, {name: [those keys]}, {(address, name): its source file}"""
    b = (R / PROTO).read_bytes(); u = lambda f, o: struct.unpack_from('<' + f, b, o); cs = lambda o: b[o:b.index(b'\0', o)].decode('latin1')
    S = [u('10I', u('I', 32)[0] + 40 * i) for i in range(u('H', 48)[0])]; tab = next(s for s in S if s[1] == 2); st = S[tab[6]][4]; Y = []
    for o in range(tab[4], tab[4] + tab[5], 16): n, v, z, inf, _, sec = u('IIIBBH', o); Y.append((cs(st + n), v, z, inf & 15, sec))      # name, address, size, kind (2: function), section
    C = {}; by = collections.defaultdict(list); there = {(sec, v): n for n, v, z, kind, sec in Y if kind == 2}
    for s in S:
        if s[1] != 9: continue      # a list of relocations; s[7]: the section it is for
        base = S[s[7]][3]; L = []
        for o in range(s[4], s[4] + s[5], 8):
            a, inf = u('II', o)
            if inf & 255 != 4: continue      # 4: the target of a jal or j
            a += 0 if a >= base else base; n, v, z, kind, sec = Y[inf >> 8]
            if kind != 2: n = there.get((s[7], (u('I', S[s[7]][4] + a - base)[0] & 0x3ffffff) << 2), '?') if S[s[7]][5] else '?'      # a file without debug data names only its section: the code says where the call goes
            L.append((a, n))
        L.sort(); at = [x[0] for x in L]
        for n, v, z, kind, sec in Y:
            if kind == 2 and sec == s[7] and (sec, v, n) not in C:
                C[sec, v, n] = collections.Counter(x[1] for x in L[bisect.bisect_left(at, v):bisect.bisect_left(at, v + z)]); by[n].append((sec, v, n))
    return C, by, {(int(r['address'], 16), r['name']): r['file'].split('\\')[-1].lower() for r in csv.DictReader(open(R / 'work/ps2/functions.tsv'), delimiter='\t', quoting=3)}

def ours():
    """-> [(file, caller, place, name)] for each call that leads to a merged place, {place: the names of ours that have its bytes}, the places that only one of them is at because nothing calls the others, {caller: Counter of the names it calls}"""
    from model import Model, plain
    M = Model(); G = collections.defaultdict(set); calls = []; does = {}; size = collections.defaultdict(set); alone = set()
    P = [(un, p) for un in M.units for p in un.pieces if p.kind == '.text' and p.addr is not None and p.funcs and p.comdat != 2]
    for un, p in P:
        size[p.size].add(p.addr)
        for y in p.funcs: G[p.addr + y.value].add(plain(y.name))
    for un in M.units:      # functions of ours that are not in the program: whose bytes do they have?
        for p in un.pieces:
            if p.kind == '.text' and p.addr is None and p.funcs and p.comdat != 2:
                for a in size[p.size]:
                    if M.is_same(p, a) and (not p.relocs or M.links_agree(p, a) and M.tells(p, a)):
                        if len(G[a] | {plain(p.funcs[0].name)}) > len(G[a]) == 1: alone.add(a)
                        G[a].add(plain(p.funcs[0].name))
    for un in M.units:
        for p in un.pieces:
            if p.kind == '.text' and p.funcs: does.setdefault(plain(p.funcs[0].name), collections.Counter(plain(un.obj.symbols[k].name) for off, k, t in p.relocs if t == 0x14))
    for un, p in P:
        for off, k, t in sorted(p.relocs):
            a = M.addr_of(un, un.obj.symbols[k]) if t == 0x14 else None
            if len(G.get(a, ())) > 1: calls.append((un.rel, plain(p.funcs[0].name), a, plain(un.obj.symbols[k].name)))
    return calls, G, does, alone

def main():
    if set(sys.argv[1:]) - {'-v'}: print(__doc__); return 2
    from setup import need; need(PROTO, 'work/ps2/functions.tsv')
    C, by, file = prototype(); calls, G, does, alone = ours(); kinds = collections.defaultdict(list)
    def through(k, caller, n):
        """a function that the prototype's caller calls, more often than ours does, and that calls n or calls one that does"""
        calls_ = lambda f: any(C[q][n] for q in by[f]) and (f not in does or does[f][n] > 0)      # in the prototype, and in our source if that has it
        for f, c in C[k].items():
            if by[f] and c > does[caller][f]:
                if calls_(f): return f
                for f2 in sorted({x for q in by[f] for x in C[q]}):
                    if calls_(f2) and f2 != caller: return f'{f} and {f2}'
    for rel, caller, a, n in calls:
        T = [k for f in RENAMED.get(caller, [caller]) for k in by.get(f, ())]
        if caller not in RENAMED and len(T) > 1: T = [k for k in T if file.get(k[1:]) == rel.split('/')[-1].lower()] or [k for k in T if k[1:] not in file] or T      # (kt_libpad.c has no debug data)
        joint = caller in RENAMED
        if not T: kinds['nobody'].append((rel, caller, a, n, '')); continue
        if (any if joint else all)(C[k][n] for k in T): kinds['same'].append((rel, caller, a, n, '')); continue
        other = {m: c for k in T for m, c in C[k].items() if m in G[a] and m != n and c > does[caller][m]}; f = next((f for k in T for f in [through(k, caller, n)] if f), None)
        if f: kinds['through'].append((rel, caller, a, n, f'through {f}'))
        elif other: kinds['another'].append((rel, caller, a, n, ', '.join(m + (f' ({c} times)' if c > 1 else '') for m, c in sorted(other.items()))))
        else:
            w, ask = READ.get((n, caller)) or READ.get(n) or ('', ()); fits = n not in by if ask is None else not ask or any(C[k][m] for k in T for m in ask)
            kinds['otherwise'].append((rel, caller, a, n, w if w and fits else 'NOT LOOKED INTO'))
    K = lambda k: len(kinds[k]); A = [x for x in kinds['another'] if x[2] != EMPTY]; E = [x for x in kinds['another'] if x[2] == EMPTY]
    many = sum(len(g) > 1 for g in G.values()); n1 = sum(x[2] in alone for x in calls)
    print(f'{len(calls):,} calls of our source lead to one of {many} places whose bytes several functions of ours have: {len(calls) - n1:,} to {many - len(alone)} places where the linker made such functions one,\n{n1} to {len(alone)} where nothing calls the others. What the PS2 prototype\'s function of the same name does:')
    print(f'{K("same"):6,}  calls the function that we name')
    print(f'{K("through"):6,}  calls it through a function in between, which on the PC is part of its caller')
    print(f'{len(A):6,}  calls another function of the identical group, and not the one we name: listed below')
    print(f'{len(E):6,}  the same at {EMPTY:#x}, where {len(G[EMPTY])} functions of ours are empty, and where it says less')
    print(f'{K("otherwise"):6,}  does something else there:')
    for w, c in collections.Counter(x[4] for x in kinds['otherwise']).most_common(): print(f'{"":8}{c:3}  {w}')
    print(f'{K("nobody"):6,}  is not there: the prototype has no function of the caller\'s name')
    for title, L in (('\nThe prototype speaks for another function (evidence, not proof):', A), (f'\nThe same among the empty functions at {EMPTY:#x}:', E)):
        print(title)
        for (rel, caller, a, n, w), c in collections.Counter(L).items(): print(f'  {rel}: {caller} calls {n}' + (f' ({c} times)' if c > 1 else '') + f' at {a:#x}; the prototype\'s calls {w}')
    if '-v' in sys.argv:
        for k in ('through', 'otherwise', 'nobody'):
            print(f'\n{k}:'); [print(f'  {rel}: {caller} calls {n} at {a:#x}' + (f'; {w}' if w else '')) for rel, caller, a, n, w in kinds[k]]
    return 0

if __name__ == '__main__': sys.exit(main())
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
