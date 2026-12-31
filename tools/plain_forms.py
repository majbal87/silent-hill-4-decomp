"""Is each odd place of the source needed, or would plain C do? Puts the plain form in its place, one at a time, in a copy (work/plain-forms), and judges it with tools/match.py.
Where the bytes stay right it also looks at what match.py does not see: the order of the functions in the object and the places of the file's variables.
Usage: python3 -I tools/plain_forms.py [part of a name ...]     the assembly in single files and the stand-ins of docs/stand-ins.md (about five minutes)
       python3 -I tools/plain_forms.py --headers [name ...]     the assembly in include/sh4.h and sg_math.h: sqrt sin cos atan2 tan ftoi; each needs a run over all files (3 to 5 minutes)
The source tree is not touched. One run at a time: they share the copy. A line `NEEDED`: the plain form gives other bytes, or another order. `NOT NEEDED`: the object is the same."""
import sys, re, shutil, subprocess, pathlib, os
R = pathlib.Path(__file__).resolve().parent.parent; F = R / 'work/plain-forms'; sys.path[:0] = [str(R / 'tools/link'), str(R / 'tools')]
from coff import Obj, plain
from setup import need
G = 'src/sh4/game/'; SSE = '#include <xmmintrin.h>\n'

# ---- how a text is changed: each gives the new text, or stops when the place is not there any more
def swap(*pairs, every=False):
    def f(t):
        for a, b in pairs:
            if a not in t: raise LookupError(a)
            t = t.replace(a, b) if every else t.replace(a, b, 1)
        return t
    return f
def cut(rx):
    def f(t):
        t, k = re.subn(rx, '', t, flags=re.M)
        if not k: raise LookupError(rx)
        return t
    return f
def both(*L):
    def f(t):
        for g in L: t = g(t)
        return t
    return f
def body(fn, b, head=''):          # another body for a function
    def f(t):
        m = re.search(r'^[^\n/*]*\b' + fn + r'\([^;{]*\)\n\{\n', t, re.M)
        if not m: raise LookupError(fn)
        return head + t[:m.end()] + b + t[t.index('\n}\n', m.end()):]
    return f
def block(n, b, head=''):          # another text for the n-th block of assembly
    def f(t): m = list(re.finditer(r'__asm \{.*?\n\s*\}\n', t, re.S))[n]; return head + t[:m.start()] + b + '\n' + t[m.end():]
    return f

L4 = lambda a, w='_mm_load_ps': ', '.join(f'{r} = {w}({a}[{i}])' for i, r in enumerate('xyzw')); S4 = ' '.join(f'_mm_store_ps(dst[{i}], {r});' for i, r in enumerate('xyzw'))
XYZ = lambda v: f'_mm_loadh_pi(_mm_load_ss({v}), (__m64 *)({v} + 1))'; TO3 = '_mm_store_ss(dst, r); _mm_storeh_pi((__m64 *)(dst + 1), r);'; SUM = 's = _mm_shuffle_ps(x, x, 0x32); x = _mm_add_ps(x, s); s = _mm_shuffle_ps(s, s, 0x32); x = _mm_add_ps(x, s);'
VU0 = {             # the vector functions with the compiler's own words for SSE (xmmintrin.h)
    'ApplyMatrix': '    __m128 r = _mm_loadu_ps(v), x = _mm_shuffle_ps(r, r, 0x00), y = _mm_shuffle_ps(r, r, 0x55), z = _mm_shuffle_ps(r, r, 0xaa), w = _mm_shuffle_ps(r, r, 0xff);\n'
                   '    x = _mm_mul_ps(x, *(__m128 *)m[0]); y = _mm_mul_ps(y, *(__m128 *)m[1]); z = _mm_mul_ps(z, *(__m128 *)m[2]); w = _mm_mul_ps(w, *(__m128 *)m[3]);\n'
                   '    _mm_storeu_ps(dst, _mm_add_ps(_mm_add_ps(_mm_add_ps(x, y), z), w));',
    'InnerProduct': f'    __m128 x = {XYZ("a")}, y = {XYZ("b")}, s; float r;\n    x = _mm_mul_ps(x, y); {SUM} _mm_store_ss(&r, x); return r;',
    'Normalize': f'    __m128 x, s, q;\n    v[3] = 0.0f; x = {XYZ("v")}; x = _mm_mul_ps(x, x); {SUM} q = _mm_load_ps(v); x = _mm_rsqrt_ss(x); x = _mm_shuffle_ps(x, x, 0); _mm_store_ps(dst, _mm_mul_ps(x, q));',
    'TransposeMatrix': '    __m128 a = _mm_load_ps(src[0]), b = _mm_load_ps(src[1]), c = _mm_load_ps(src[2]), d = _mm_load_ps(src[3]), e = _mm_unpacklo_ps(a, b), f = _mm_unpackhi_ps(a, b), g = _mm_unpacklo_ps(c, d), h = _mm_unpackhi_ps(c, d);\n'
                       + '    ' + ' '.join(f'_mm_store{"lh"[i % 4 > 1]}_pi((__m64 *)(dst[{i // 2}] + {i % 2 * 2}), {"egegfhfh"[i]});' for i in range(8)),
    'DivVector': '    d = 1.0f / d; _mm_storeu_ps(dst, _mm_mul_ps(_mm_set1_ps(d), _mm_loadu_ps(v)));',
    'DivVectorXYZ': f'    __m128 r; d = 1.0f / d; r = _mm_mul_ps(_mm_set1_ps(d), {XYZ("v")}); {TO3}',
    'InterVector': '    __m128 k = _mm_set1_ps(t), x = _mm_loadu_ps(a), y = _mm_loadu_ps(b); _mm_storeu_ps(dst, _mm_add_ps(_mm_mul_ps(k, _mm_sub_ps(y, x)), x));',
    'InterVectorXYZ': f'    __m128 x = {XYZ("a")}, y = {XYZ("b")}, r = _mm_add_ps(_mm_mul_ps(_mm_set1_ps(t), _mm_sub_ps(y, x)), x); {TO3}',
    'AddVector': '    _mm_storeu_ps(dst, _mm_add_ps(_mm_loadu_ps(a), _mm_loadu_ps(b)));', 'SubVector': '    _mm_storeu_ps(dst, _mm_sub_ps(_mm_loadu_ps(a), _mm_loadu_ps(b)));', 'MulVector': '    _mm_storeu_ps(dst, _mm_mul_ps(_mm_loadu_ps(a), _mm_loadu_ps(b)));',
    'ScaleVector': '    _mm_storeu_ps(dst, _mm_mul_ps(_mm_set1_ps(s), _mm_loadu_ps(v)));', 'ScaleVectorXYZ': f'    __m128 r = _mm_mul_ps(_mm_set1_ps(s), {XYZ("v")}); {TO3}',
    'TransMatrix': f'    __m128 k, x, y, z, w; trans[3] = 0.0f; k = _mm_load_ps(trans); {L4("m").replace(", ", "; ")}; w = _mm_add_ps(w, k); {S4}',
    'CopyVector': '    _mm_store_ps(dst, _mm_load_ps(src));', 'CopyMatrix': f'    __m128 {L4("src")}; {S4}', 'UnitMatrix': f'    __m128 {L4("unit_matrix")}; {S4}'}
NOPRAGMA = cut(r'^#pragma optimize.*\n'); NOFLAGS = cut(r'^// FLAGS .*\n')
TRIALS = [          # (what is tried, the file, the change[, the compiler's settings])
    *[(f'assembly: sceVu0{n}_sse in C with the words of xmmintrin.h', 'src/pc/libvu0.c', body(f'sceVu0{n}_sse', b, SSE)) for n, b in VU0.items()],
    ('assembly: sgMathAngleRegulateF, the SSE half, the same way', 'src/sglib/math/sg_math_custom.c', block(0, '{ int t = _mm_cvtss_si32(_mm_mul_ss(_mm_load_ss(&a), _mm_load_ss(&b))); t = t << 8 >> 8; _mm_store_ss(&r, _mm_mul_ss(_mm_cvtsi32_ss(_mm_setzero_ps(), t), _mm_load_ss(&c))); }', SSE)),
    ('assembly: sgMathAngleRegulateF, the other half, as `turn << 8 >> 8`', 'src/sglib/math/sg_math_custom.c', block(1, 'turn = turn << 8 >> 8;')),
    ('assembly: sgQcopy as memcpy', 'src/sglib/utility/misc/sg_utility.c', body('sgQcopy', '    memcpy(dst, src, bytes);')),
    ('assembly: RoundF as (int)', 'src/sh4/sys/geometry/sf_animecontrol.c', swap(('__asm { fld f } __asm { fistp i } return i;', 'i = (int)f; return i;'))),
    ('assembly: RoundF as (int), with /QIfist', 'src/sh4/sys/geometry/sf_animecontrol.c', swap(('__asm { fld f } __asm { fistp i } return i;', 'i = (int)f; return i;')), '/O2 /GS /QIfist'),
    ('assembly: PL_FTOI as `ret = ftoi(x)`', G + 'player/battle/player_battle_curse.c', swap(('{ float f = (x); int r; __asm { fld f } __asm { fsub ftoi_ofs } __asm { fistp r } ret = r; }', 'ret = ftoi(x);'))),
    ('assembly: PL_FTOI as `float f = (x); ret = ftoi(f)`', G + 'player/battle/player_battle_curse.c', swap(('int r; __asm { fld f } __asm { fsub ftoi_ofs } __asm { fistp r } ret = r; }', 'ret = ftoi(f); }'))),
    ('cpuId without volatile', 'src/pc/main.c', swap(('volatile DWORD ra', 'DWORD ra'))),
    ('adx_file.c without volatile', 'src/sh4/sys/sound/adx_file.c', swap(('volatile int stat', 'int stat'))),
    ('settings: kt_scene.c with the usual ones', 'src/pc/kt_scene.c', both(NOFLAGS, NOPRAGMA)),
    ('settings: phenom_shadow.c without /Z7', G + 'room/phenom_shadow.c', NOFLAGS), ('settings: PhenomShadowMain optimized', G + 'room/phenom_shadow.c', NOPRAGMA),
    ('settings: demo_event_mz.c without /Z7', G + 'gamemain/demo/demo_event_mz.c', NOFLAGS), ('settings: DemoEventInitMZ033 optimized', G + 'gamemain/demo/demo_event_mz.c', NOPRAGMA),
    ('settings: gammaSet optimized', G + 'misc/misc_opt_screen.c', NOPRAGMA), ('settings: sgTEModelWorkAllocate optimized', 'src/sglib/renderer/TErender/sg_temodel.c', NOPRAGMA),
    ('stand-in: sfMaphitSphereSlipOffFromLastPosition without the unused product', 'src/sh4/sys/geometry/collision/sf_maphit_sp.c', swap(('        r = sgVector3Dot(v, v);\n        nearest_poly = sfMaphitSphereSlipOff3', '        nearest_poly = sfMaphitSphereSlipOff3'))),
    ('stand-in: EnemyParticleFlameDraw without the unused vector', G + 'enemy/en_particle.c', swap(('    unused[0] = 0.0f;', ''))),
    ('stand-in: MoveView without pad_x and pad_y', G + 'room/room_outside.c', cut(r'^    float pad_x, pad_y;\n|^        pad_[xy] = [xy];\n')),
    ('stand-in: ev_water0_mz33_186_end without pos', G + 'event/water0/ev_water0_demo.c', cut(r'^    sgVec4 pos = .*STAND-IN.*\n')),
    ('stand-in: ev_3ldk0_2202_exec without the vector', G + 'event/3ldk0/ev_3ldk0_etc.c', cut(r'^    sgVec4 unknown = .*\n')),
    ('stand-in: get_expl_mes_id_gamma without the call', G + 'misc/misc_option.c', cut(r'^    get_dummy_ext_000\(\);.*\n')),
    ('stand-in: cam3AFLookAtItem with the field itself', G + 'gamemain/camera/game_camera_3ldk.c', both(cut(r'^        _cam3AFItem \*\*item = .*\n'), swap(('(*item)->obj', 'p_cam3af->focusItem->obj')))),
    ('stand-in: cam3AFCheck without gameW', G + 'gamemain/camera/game_camera_3ldk.c', cut(r'^    _GAME_WORK \*gameW = .*STAND-IN.*\n')),
    ('stand-in: EnemyTexEarthwormMove, the first copy through a function like the second', G + 'enemy/texture/en_tex_earthworm.c', swap(('memcpy(tmp_buff, pp, sizeof(EarthwormTexParameter));', 'send_from_spr(tmp_buff, pp, sizeof(EarthwormTexParameter));'))),
    ('stand-in: misc_itemmenu.c, the timer as a plain argument', G + 'misc/misc_itemmenu.c', swap(('{ return menu->timer; }', '{ return menu->timer; }\n#define menuTimer(m) ((m)->timer)'))),
    ('stand-in: miscItemmenuUpdate_BoxDel without the first brackets', G + 'misc/misc_itemmenu.c', swap(('ftoi((128.0f - 128.0f * ratio));    /* STAND-IN', 'ftoi(128.0f - 128.0f * ratio);    /* STAND-IN'))),
    ('stand-in: get_ratio with t * t', G + 'misc/misc_itembox.c', swap(('return ratio_square(t)', 'return t * t'))),
    ('stand-in: AdjustMoveVector_EscapeFromObstacles without the brackets', G + 'gamemain/camera/game_camera_another_engine.c', swap(('sgMathAngleRegulateF((a) - (b))', 'sgMathAngleRegulateF(a - b)'))),
    ('stand-in: OptBrightnessHandle without the local', G + 'misc/misc_opt_screen.c', both(cut(r'^        int is_bri = .*\n'), swap(('is_bri', 'pcOptScreenIsBrightness()'), every=True))),
    ('stand-in: GameSubwaySceneInit with a result everywhere', G + 'gamemain/game_subway.c', swap(('                return CynthiaFollowingInit(0);', '                CynthiaFollowingInit(0); return 0;'), ('        CynthiaCheckAndCall();\n    }\n}', '        CynthiaCheckAndCall();\n    }\n    return 0;\n}'))),
    *[(f'stand-in: sgVector3Dot for sgVector3DotLocal in {f}', G + 'enemy/' + f, swap(('sgVector3DotLocal', 'sgVector3Dot'), every=True)) for f in ('multi/en_multi.c', 'flames/en_flames.c', 'ghost/en_ghost_common_control.c', 'buzz/en_buzz.c')],
    ('stand-in: en_collision.c without polygon_faces_up', G + 'enemy/en_collision.c', cut(r'^int polygon_faces_up.*\n')),
    ('stand-in: DemoEventInitRL060 without if (0)', G + 'gamemain/demo/demo_event_rl.c', swap(('    if (0) sgEMModelConstruct(&telephone);', ''))),
    ('stand-in: game_light_fog.c without if (0)', G + 'effect/filter/game_light_fog.c', swap(('    if (0) make_framebuf_alpha_constant_back_of_a_pos(sg_vector_unit_w);', '')))]
def inline(name, declared, c):     # a helper of the headers with the compiler's own function for it
    def f(t):
        i = t.index('static __inline ' + name); j = t.index('\n', i)
        return t[:i] + (f'#ifdef __cplusplus\nextern "C" {{\n#endif\ndouble __cdecl {declared};\n#ifdef __cplusplus\n}}\n#endif\n#pragma intrinsic({declared.split("(")[0]})\n' if declared else '') + re.sub(r'\{.*', lambda m: c, t[i:j], count=1) + t[j:]
    return f
HEADERS = {'sqrt': ('include/sh4.h', inline('float sgSqrt', 'sqrt(double)', '{ return (float)sqrt(f); }')), 'sin': ('include/sg_math.h', inline('float sgMathSinF', 'sin(double)', '{ return (float)sin(r); }')),
    'cos': ('include/sg_math.h', inline('float sgMathCosF', 'cos(double)', '{ return (float)cos(r); }')), 'atan2': ('include/sg_math.h', inline('float sgMathAtan2F', 'atan2(double, double)', '{ return (float)atan2(y, x); }')),
    'tan': ('include/sg_math.h', inline('float sgMathTanF', 'tan(double)', '{ return (float)tan(r); }')), 'ftoi': ('include/sh4.h', inline('int ftoi', '', '{ return (int)(f - ftoi_ofs); }'))}

def match(*a):
    """match.py in the copy -> (the lines that say what is wrong, its last line)"""
    p = subprocess.run([sys.executable, '-I', 'tools/match.py', *a], cwd=F, capture_output=True, text=True); L = (p.stdout + p.stderr).splitlines()
    return [l for l in L if l.startswith(('DIFFERENT', 'BUILD', 'MISSING', 'DATA')) or re.search(r'\berror C', l)], next((l for l in reversed(L) if 'functions match' in l), L[-1] if L else 'match.py said nothing')
def parts(p):
    """what the object of a file holds: its pieces with their bytes and links, the names of its functions and constants in their order, the places of its variables"""
    o = Obj(F / 'build/7.0' / pathlib.Path(p).with_suffix('.obj')); X = [x for x in o.sections if not x.name.startswith(('.debug', '.drectve'))]
    return [(x.name, x.size, x.data, [(a, o.symbols[k].name, t) for a, k, t in x.relocs]) for x in X], [plain(x.comdat_sym.name) for x in X if x.comdat_sym], {y.name: (x.name, y.value) for x in X if x.name in ('.data', '.bss') for y in o.syms_in(x.num)}

if __name__ == '__main__':
    need('toolchain', 'work/sh4.exe'); ask = [a for a in sys.argv[1:] if not a.startswith('-')]; os.nice(10); (F / 'work').mkdir(parents=True, exist_ok=True)
    for d in ('src', 'include', 'names', 'tools'): shutil.rmtree(F / d, ignore_errors=True); shutil.copytree(R / d, F / d, ignore=shutil.ignore_patterns('__pycache__'))
    m = F / 'tools/match.py'; m.write_text(m.read_text().replace('ThreadPoolExecutor(4)', 'ThreadPoolExecutor(3)'))
    for n, to in [('toolchain', R / 'toolchain'), ('original', R / 'original')] + [('work/' + n, R / 'work' / n) for n in ('sh4.exe', 'names2.tsv', 'ps2')]:
        if not (F / n).is_symlink(): (F / n).symlink_to(to.resolve())
    if '--headers' in sys.argv:
        for n, (p, change) in HEADERS.items():
            if ask and n not in ask: continue
            (F / p).write_text(change((R / p).read_text())); bad, last = match(); shutil.copy(R / p, F / p); print(f'{"NEEDED" if bad else "NOT NEEDED"}  {n} as the C function: {len(bad)} functions or tables differ; {last.split(",")[0]}', flush=True)
        sys.exit()
    kept = {}; count = [0, 0]
    for n, p, change, *fl in TRIALS:
        if ask and not any(a.lower() in n.lower() for a in ask): continue
        fl = ['--flags', fl[0]] if fl else []
        if p not in kept: match(p); kept[p] = parts(p)
        t = (R / p).read_text(encoding='latin1')
        try: (F / p).write_text(change(t), encoding='latin1')
        except LookupError as e: print(f'NOT TRIED   {n}: the source has no {str(e)[:80]} any more'); continue
        bad, last = match(*fl, p); q = [(l.split(), re.search(r'(\d+) bytes differ', l)) for l in bad[:3]]; why = '; '.join(f'{w[2]}: {k[1]} of {w[3]} bytes differ' if k else ' '.join(w[:12]) for w, k in q)
        if not bad:
            a, b = kept[p], parts(p); moved = sorted(v for v in a[2].keys() | b[2].keys() if a[2].get(v) != b[2].get(v))
            less = [n for n in a[1] if n not in b[1]]; A, B = ([n for n in L if n in a[1] and n in b[1]] for L in (a[1], b[1]))
            why = '' if a[0] == b[0] else 'the bytes are right, but the functions or constants come in another order' if A != B else 'the bytes are right, but the object lacks ' + ', '.join(less[:4]) if less else f'the bytes are right, but {len(moved)} variables change their places' if moved else 'the bytes are right, but the object is another'
        shutil.copy(R / p, F / p); count[not why] += 1; print(f'{"NEEDED    " if why else "NOT NEEDED"}  {n}' + (f': {why}' if why else ''), flush=True)
    print(f'{count[0]} needed, {count[1]} not')
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
