"""Is the harness of the behaviour tests to be trusted? Four kinds of proof; every line says ok or WRONG.
  known     known answers: the game's own functions against values worked out here: the random numbers against Python's Mersenne Twister, the vector functions against exact
            fractions, the tables of brightness and contrast against docs/xbox/program-facts.md, the control word the C library sets at the program's start
  spoiled   copies of the source with one thing changed on purpose (a number, a comparison, a store left out, ...): each must be DIFFERENT, and the unchanged text SAME
  twin      each test with the original beside a moved copy of itself: all SAME, or a test itself makes differences
  matched   functions that match the program byte for byte, drawn by lot, on junk: ours, linked by the harness, must be SAME. A name with a wrong address would show here.
            Junk leads many functions into a crash. An input on which neither side comes to its end says nothing: it is unusable, and counted; where only one side ends, that is a difference
A run ends after a number of instructions and never by the clock, so the result is the same each time.
Usage: toolchain/unicorn-venv/bin/python -I tools/xbox/behave/prove.py [known] [spoiled] [twin] [matched [number, 300]]       without a name: all
Exit status: 0 all ok, 1 not."""
import sys, pathlib, types, math, random, struct
from fractions import Fraction as Q
H = pathlib.Path(__file__).resolve().parent; sys.path.insert(0, str(H))
import behave as B
from behave import *
import cases
bad = []
def say(ok, t): print('ok     ' if ok else 'WRONG  ', t, flush=True); ok or bad.append(t)
def nearest(q):      # the float nearest to an exact value
    if q == 0: return 0.0
    x = struct.unpack('<f', struct.pack('<f', float(q)))[0]; return min((i2f(f2i(x) + k) for k in (-1, 0, 1)), key=lambda v: abs(Q(v) - q))
def steps(a, b): i, j = (v if v < 1 << 31 else (1 << 31) - v for v in (f2i(a), f2i(b))); return abs(i - j)
def known():
    L = {}
    for which in ('original', 'ours'):
        m = Machine(); at = lambda n: A(n)
        if which == 'ours':
            links = {}
            def at(n):
                f = next(f for f, d in ours.names()['lines'].items() if n in d and not (d[n][1] and n != 'mt_rand')); 
                if f not in links: links[f] = ours.Linker(m, ours.compile_file(R / f), f, at=OURS + 0x8000 * len(links))
                a = links[f].load(n)[0]; m.flush(); return a
        def call(f, *args): return m.call(f, b''.join(struct.pack('<f', v) if isinstance(v, float) else struct.pack('<I', v & 0xffffffff) for v in args))
        # the random numbers
        srand, rand = at('sgMathSrand'), at('mt_rand') if which == 'ours' else 0x277f0; n = 0; good = True
        for seed in (0, 1, 5489, 0x12345678, 0xffffffff):
            call(srand, seed); s = [seed]
            for j in range(1, 624): s.append((1812433253 * (s[-1] ^ s[-1] >> 30) + j) & 0xffffffff)
            g = random.Random(); g.setstate((3, (*s, 624), None))
            for _ in range(1300): n += 1; good &= call(rand).regs['eax'] == g.getrandbits(32)
        say(good, f'{which}: {n} random numbers after 5 seeds equal the textbook Mersenne Twister (Python\'s own generator, set to the textbook\'s 624 words)')
        # vectors
        r = random.Random(1); a, b, d = HEAP, HEAP + 16, HEAP + 32; V = lambda: [struct.unpack('<f', struct.pack('<f', r.uniform(-1, 1) * 10 ** r.uniform(-3, 4)))[0] for _ in range(4)]; worst = {}; N = 400
        F = {n: at(n) for n in 'sgVector3Add sgVector3Sub sgVectorScale sgVector3Cross sgVector3Length sgVector3Normalize sgMatrixMulVector'.split()}
        if which == 'original': F['sgVector3Dot'] = 0x110c0      # an inline function of ours; the program's one copy stands there
        for _ in range(N):
            x, y = V(), V(); m.wf(a, *x); m.wf(b, *y); X, Y = [list(map(Q, v)) for v in (x, y)]; k = V()[0]; M = [V() for _ in range(4)]; m.wf(HEAP + 64, *sum(M, [])); size = sum(abs(Q(p) * Q(q)) for p, q in zip(x[:3], y[:3]))
            def check(name, args, exact, scale=None):      # scale: how large the terms are, where they may cancel
                call(F[name], *args); got = struct.unpack(f'<{len(exact)}f', m.r(d, 4 * len(exact)))
                for i, (g, e) in enumerate(zip(got, exact)): w = nearest(e); z = 0 if abs(Q(g) - e) <= abs(Q(w) - e) else float(abs(Q(g) - e) / (scale[i] if scale else abs(e)) * (1 << 24)); worst[name] = max(worst.get(name, 0), z)
            check('sgVector3Add', (d, a, b), [p + q for p, q in zip(X[:3], Y[:3])]); check('sgVector3Sub', (d, a, b), [p - q for p, q in zip(X[:3], Y[:3])]); check('sgVectorScale', (d, a, k), [p * Q(k) for p in X])
            C = [(1, 2), (2, 0), (0, 1)]; check('sgVector3Cross', (d, a, b), [X[i] * Y[j] - X[j] * Y[i] for i, j in C], [abs(X[i] * Y[j]) + abs(X[j] * Y[i]) for i, j in C])
            check('sgMatrixMulVector', (d, HEAP + 64, a), [sum(Q(M[i][j]) * X[i] for i in range(4)) for j in range(4)], [sum(abs(Q(M[i][j]) * X[i]) for i in range(4)) for j in range(4)])
            st = lambda q: Q(q[0], 1 << 63) * Q(2) ** ((q[1] & 0x7fff) - 16383) * (-1 if q[1] >> 15 & 1 else 1)
            n2 = sum(p * p for p in X[:3]); L3 = Q(math.isqrt(int(n2 * (1 << 160))), 1 << 80); z = st(call(F['sgVector3Length'], a).st0); worst['sgVector3Length'] = max(worst.get('sgVector3Length', 0), float(abs(z - L3) / L3 * (1 << 24)))
            if 'sgVector3Dot' in F: e = sum(p * q for p, q in zip(X[:3], Y[:3])); res = call(F['sgVector3Dot'], a, b); z = st(res.st0) if res.st0 else Q(i2f(res.xmm0)); worst['sgVector3Dot'] = max(worst.get('sgVector3Dot', 0), float(abs(z - e) / size * (1 << 24)))
            check('sgVector3Normalize', (d, a), [p / L3 for p in X[:3]])
        for n, w in worst.items(): say(w <= 4, f'{which}: {n} on {N} vectors: ' + ('always the float nearest to the exact value' if w == 0 else f'at most {w:.2f} times 2^-24 of the size of its terms from the exact value'))
        # brightness and contrast: the rows as program-facts.md gives them
        for n, row in (('OptBrightnessToSystem', '6C 70 74 78 7C 80 84 88'), ('OptContrastToSystem', '20 30 40 50 60 70 80 90')):
            f = at(n); got = [call(f, i).regs['eax'] & 0xff for i in range(1, 9)]; say(got == [int(v, 16) for v in row.split()], f'{which}: {n} for steps 1 to 8: ' + ' '.join(f'{v:02X}' for v in got))
    # the control word: the C library's preparation at the start (0x1782b7, named in the list of things to call at 0x330214)
    m = Machine(0x37f); before = 0x37f; m.w(OURS, b'\xb8' + struct.pack('<I', 0x1782b7) + b'\x6a\x01\xff\xd0\x59\xd9\x3d' + struct.pack('<I', HEAP) + b'\xc3'); m.flush(); r = m.call(OURS); cw = m.r32(HEAP) & 0xffff      # mov eax; push 1; call eax; pop ecx; fnstcw [heap]; ret
    say(r.end == 'returned' and cw & 0xf00 == 0x200, f'the start of the C library, run with control word {before:x}: afterwards it is {cw:x} (53 bits of precision, rounding to nearest)')
    # what one third is at the three precisions, and a small product (SSE has the program's setting, 1f80)
    for cw, bits in ((0x7f, 24), (0x27f, 53), (0x37f, 64)):
        m = Machine(cw); m.w(OURS, bytes.fromhex('d9e8 d9e8 d9c0 dec1 d9e8 dec1 def9 c3'.replace(' ', ''))); m.flush(); v = m.call(OURS).st0; e = Q(v[0], 1 << 63) * Q(2) ** ((v[1] & 0x7fff) - 16383); w = Q(round(Q(1, 3) * (1 << bits + 1)), 1 << bits + 1); say(e == w, f'control word {cw:x}: 1 / 3 is rounded to {bits} bits')

SPOIL = [      # (test, what kind of change, the text, the text changed)
    ('SoundPack::setVolume', 'a wrong constant', 'd = abs(pan - PAN_MIDDLE) * level[1] * (1.0f / 64.0f);\n            if (pan < PAN_MIDDLE) {\n                level[0] = d + level[1];\n                level[1] = level[1] - d;\n                if (level[0] > 1.0f) level[0] = 1.0f;\n                if (level[1] < 0.001f) level[1] = 0.001f;\n            } else {\n                level[0] = level[1] - d;\n                level[1] = level[1] + d;\n                if (level[1] > 1.0f) level[1] = 1.0f;\n                if (level[0] < 0.001f) level[0] = 0.001f;\n            }\n            level[0] = log10f(level[0]) * 2000.0f;\n            level[1] = log10f(level[1]) * 2000.0f;\n            six[0]', ('1.0f / 64.0f', '1.0f / 63.0f')),
    ('SoundPack::setVolume', 'a store left out', '            voices[voice].buffer->SetMixBins(&bins);\n            voices[voice].set_bins = 0;\n        }\n        float v', ('            voices[voice].set_bins = 0;\n', '')),
    ('SoundPack::setPosition', 'two factors changed for a quotient', 'ticks * seconds_per_tick', ('ticks * seconds_per_tick', 'ticks / seconds_per_tick')),
    ('sfAllocateList2Allocate', 'a wrong constant', 'for (nb = 1; db & 1; nb <<= 1)', ('db & 1', 'db & 3')),
    ('sfAllocateList2Allocate', 'a loop that never ends', 'for (nb = 1; db & 1; nb <<= 1)', ('db & 1', '1')),
    ('sfAllocateList2Allocate', 'a store left out', '*pnext = pwl;\n    *(int *)((u32)pwl + s - 8) = 1;', ('*pnext = pwl;\n', '')),
    ('PlayableSubtitleMessageForceSetByTime', 'a comparison with its border moved (<= for <)', 'if (wk_time - active_handler.msg_dt[i].time < 0.0f)', ('< 0.0f', '<= 0.0f')),
    ('PlayableSubtitleMessageForceSetByTime', 'a comparison swapped', 'if (wk_time - active_handler.msg_dt[i].time < 0.0f)', ('< 0.0f', '> 0.0f')),
    ('GameObjGetPos', 'two fields exchanged', 'pos[1] = fig->y;', ('fig->y', 'fig->z')),
    ('PackedFileGetInfo', 'a comparison with its border moved', 'if (id > 265) return 0;', ('265', '264')),
    ('sfSoundDataLoadSetEndCheck', 'the order of two calls', 'if (data) {\n                if (sfIsSoundOn()) sdLoadEntry(slot_no, data);\n                n++;', ('sfIsSoundOn()', '!sfFileWait(1)')),
    ('ev_building0_bd12_elv_exec', 'a wrong constant', 'if (wk->move_time + 2.0f >= wk->elv_timer) break;', ('2.0f', '2.03f')),
    ('ev_building0_bd12_elv_exec', 'a comparison swapped', 'if (wk->move_time + 1.0f >= wk->elv_timer) break;', ('>=', '<=')),
    ('ev_building0_bd12_elv_exec', 'a store left out', 'obj->step = ELV_STEP_END;\n            wk->door_tarance_speed = 0.0f;', ('            wk->door_tarance_speed = 0.0f;', '')),
    ('ev_forest0_fr09_024_exec', 'a wrong constant', 'if (DemoGetMessageAlpha() <= 48) cant_hear_speech = 1;', ('48', '49')),
    ('RoomOutSideDemoMob', 'a comparison with its border moved', 'int percent = sgMathRandI() % 99 + 1;\n            for (i = 0; group', ('+ 1', '+ 0')),
    ('DrawLens', 'a wrong constant (by a millionth)', '#define LENS_PI 3.1415927f', ('3.1415927f', '3.141596f')),
    ('draw_one_ptcl', 'a wrong sign', 'Ang -= RAD(72.0f)', ('-=', '+=')),
    ('RoomOutSideCarDraw_Siren', 'a wrong index', '            if (j % 2) {\n                vt[j].z = scs[1][2];', ('scs[1][2]', 'scs[0][3]')),
    ('CameraEngine_CalcCameraMatrix', 'a comparison swapped', 'if (ceW.RollOmega > LimOmega) ceW.RollOmega = LimOmega;', ('>', '<')),
    ('PlayerAnotherWorldNormalObj', 'a wrong constant', 'else rpf = 6.0f * sfSysEnvSPF();', ('6.0f', '6.1f')),
    ('PlayerAnotherWorldNormalObj', 'a call left out', '    PlayerFootAddWalkTime();\n', ('    PlayerFootAddWalkTime();\n', '')),
]
def spoiled():
    a = options(); D = ours.OUT / 'spoiled'; D.mkdir(parents=True, exist_ok=True)
    for i, (t, kind, where, (old, new)) in enumerate(SPOIL):
        s = SPECS[t]; T = (R / s.file).read_text()
        if T.count(where) != 1 or old not in where: say(False, f'{t}: the text to change stands {T.count(where)} times in the source, not once: {where[:60]!r}'); continue
        f = D / (f'{i:02}-' + pathlib.Path(s.file).name); f.write_text(T.replace(where, where.replace(old, new, 1))); o = B.run(s, a, source=f, log=lambda *q: None)
        say(o['verdict'] == 'DIFFERENT', f'{t}, {kind}: {" ".join(old.split())!r} -> {" ".join(new.split())!r}: {o["verdict"]}' + (f', first at input {o["firsts"][0][0]}: {o["firsts"][0][1][0][:160]}' if o['verdict'] == 'DIFFERENT' else f' on {o["n"]} inputs'))
def options(**k): return types.SimpleNamespace(**{**dict(cases=0, seed=7, changes=False, twin=False, v=False), **k})
def twin():
    for t, s in SPECS.items():
        if s.setup is None: continue      # not testable
        try: o = B.run(s, options(twin=True, cases=min(s.n, 1500)), log=lambda *q: None)
        except NoAddress as e: continue
        say(o['verdict'] == 'SAME', f'{t} against a moved copy of itself: {o["verdict"]} on {o["n"]} inputs {o["detail"][:300]}')
def matched(n=300):
    """draws n functions of tools/xbox/matched.txt; arguments: whole numbers, floats, addresses of a heap full of floats, small numbers and addresses. Library calls are answered with 0"""
    N = ours.names(); L = [l.split() for l in (R / 'tools/xbox/matched.txt').read_text().splitlines()]; random.Random(11).shuffle(L); done = same = none = 0; wrong = []; inputs = hit = ins = junk = 0; why = {}
    for a, name in L:
        if done >= n: break
        f = next((f for f, q in N['at'].get(int(a, 16), []) if q == name), None)
        if not f: continue
        def setup(c, f=f, name=name):
            m = c.m; r = c.r; words = []
            for _ in range(0x1000): k = r.random(); words.append(f2i(r.uniform(-500, 500)) if k < 0.4 else HEAP + 16 * r.randrange(0x300) if k < 0.7 else r.randrange(8))
            m.w32(HEAP, *words); K = B.re.findall(r'[a-zP]\d*', kinds)
            c.args = [r.uniform(-300, 300) if k == 'f' else HEAP + 16 * r.randrange(0x200) if k[0] == 'p' else bytes(8) if k in 'qd' else m.r(HEAP, int(k[1:])) if k[0] == 'v' else r.randrange(-2, 9) for k in K]; c.regs = {k: HEAP + 16 * r.randrange(0x200) for k in ('eax', 'ebx', 'ecx', 'edx', 'esi', 'edi')}; m.limit = 10_000_000
        kinds = ours.kinds_of(N['lines'][f][name][3]); done += 1
        if kinds is None: none += 1; why['a list of arguments of any length'] = why.get('a list of arguments of any length', 0) + 1; continue
        sp = Spec(name, f[len('xbox/src/'):], setup, n=24, kinds=kinds); sp.quiet = True
        try: o = B.run(sp, options(), log=lambda *q: None)
        except SystemExit as e: none += 1; why[str(e)[:60]] = why.get(str(e)[:60], 0) + 1; continue
        junk += o.get('unusable', 0)
        if o['verdict'] == 'SAME': same += 1; inputs += o['n']; hit += o['hit']; ins += o['ins']
        elif o['verdict'] == 'DIFFERENT': wrong.append(name); say(False, f'{a} {name} in {f}: {o["detail"][:400]}')
        else: none += 1; k = 'no input ran to its end' if 'no input' in o['detail'] else 'an address is missing: ' + o['detail']; why[k] = why.get(k, 0) + 1
    say(not wrong, f'{done} matching functions drawn by lot: {same} SAME on {inputs} inputs ({100 * hit // max(ins, 1)}% of their instructions run), {len(wrong)} DIFFERENT, {none} without a usable input; {junk} inputs of all these functions were unusable, because neither the original nor ours came to its end on them: ' + '; '.join(f'{v} {k}' for k, v in why.items()))
if __name__ == '__main__':
    a = sys.argv[1:]
    if any(q in ('-h', '--help') for q in a): sys.exit(__doc__)
    for n, f in (('known', known), ('spoiled', spoiled), ('twin', twin), ('matched', matched)):
        if not a or n in a: print(f'--- {n}'); f(*([int(a[a.index(n) + 1])] if n == 'matched' and n in a and a.index(n) + 1 < len(a) and a[a.index(n) + 1].isdigit() else []))
    print(f'{len(bad)} WRONG' if bad else 'all ok'); sys.exit(bool(bad))
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
