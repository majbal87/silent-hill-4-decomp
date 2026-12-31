"""The changes that only the PC version needs to become a 64-bit program for Apple's chip, and the order of all. build.py calls make(); alone, to look at the copy:
  python3 -I port/pc-on-mac/changes.py        makes work/port/pc-on-mac/tree, says what was changed and how often
What the changes are for: port/shared/port64.py and docs/porting.md."""
import sys, re, pathlib
R = pathlib.Path(__file__).resolve().parents[2]; sys.path.append(str(R / 'port/shared')); import port64 as S

def assembly(c):
    K = 'assembly written as C'
    # libvu0.c has every function twice. The SSE ones go; the pointers through which the game calls them take the C ones
    f = 'src/pc/libvu0.c'; t, n = re.subn(r'^// PC [^\n]*\n(?:void|float) (sceVu0\w+)_sse\(.*?\n\}\n', r'#define \1_sse \1_c\n', c.read(f), flags=re.M | re.S)
    if n != 19 or '__asm' in t: raise S.Gone(f'STOPPED: the source has changed. {f} had 19 functions with SSE, and {n} were found, {t.count("__asm")} pieces of assembly are left. See assembly in port/pc-on-mac/changes.py')
    c.write(f, t, K, n)
    c.change('src/sglib/utility/misc/sg_utility.c', r'__asm \{.*?pop ecx\s*\}', 'unsigned char *d = dst, *s = src;\n    while (bytes--) *d++ = *s++;', K)
    c.change('src/pc/mem_copy.c', r'(void memCopyFast\([^\n]*\n\{\n).*?\n\}\n', r'\1    memcpy(to, from, n_bytes);\n}\n', K); c.change('src/pc/mem_copy.c', r'#include "sh4.h"', '#include <string.h>\n#include "sh4.h"', K)
    f = 'src/sglib/math/sg_math_custom.c'          # an angle brought into one turn: to the nearest whole number, then its lowest 24 bits with their sign
    c.change(f, r'(float sgMathAngleRegulateF\(float a\)\n\{\n).*?\n\}\n', r'\1    int turn = (int)__builtin_lrintf(a * TURN24_FROM_RADIAN);\n    return (float)((int)((unsigned int)turn << 8) >> 8) * RADIAN_FROM_TURN24;\n}\n', K)
    c.change(f, r'(void sgMathAngleRegulateV\(float \*dst, float \*src\)\n\{\n).*?\n\}\n', r'\1    int i;\n    for (i = 0; i < 4; i++) dst[i] = sgMathAngleRegulateF(src[i]);\n}\n', K)
    c.change('src/sh4/sys/geometry/sf_animecontrol.c', r'(int RoundF\(float f\)) \{ int i; __asm .*?return i; \}', r'\1 { return (int)__builtin_lrintf(f); }', K)

def size_checks(c):
    """They hold the original's sizes of 27 structures that grow with the pointers, and of 11 that do not"""
    n = 0
    for f in c.all('.c', '.cpp', '.h'):
        t, k = re.subn(r'^\s*typedef char \w*size_check\w*\[[^\n]*;[^\n]*$', '', c.read(f), flags=re.M)
        if k: c.write(f, t, 'size checks taken out', k); n += k
    if not n: raise S.Gone('STOPPED: the source has changed. No size check was found (typedef char ..._size_check[...]). See size_checks in port/pc-on-mac/changes.py')

def direct3d_in_files(c):
    """The loaded files have a word for the address of each texture, vertex buffer and index buffer that Direct3D makes from them. It stays a word of 32 bits."""
    K = 'Direct3D\'s objects in the words of the files'; H = 'include/pc_preload.h'; word = '(DWORD)(size_t)made'
    c.change(H, r'IDirect3DTexture8 \*tex;', 'DWORD tex;', K); c.change(H, r'IDirect3D(?:Index|Vertex)Buffer8 \*(ib|vb);', r'DWORD \1;', K, 2)
    c.change(H, r'd3dExists\(\(b\)->(ib|vb)\)', r'd3dExists(PTR32((b)->\1))', K, 2)
    c.change(H, r'BYTE \*to; \\\n(\s+)cacheCreateIndexBuffer\((.*?), &\(b\)->ib, 0\);', r'BYTE *to; IDirect3DIndexBuffer8 *made; \\\n\1cacheCreateIndexBuffer(\2, &made, 0); (b)->ib = ' + word + ';', K)
    c.change(H, r'\(IDirect3DVertexBuffer8 \*\)\(b\)->ib', '(IDirect3DVertexBuffer8 *)PTR32((b)->ib)', K, 2)
    c.change(H, r'out = \(b\)->(ib|vb);', r'out = PTR32((b)->\1);', K, 2)
    c.change(H, r'pcFileFillVertexBuffer\(IDirect3DVertexBuffer8 \*\*vb, int size, void \*data\)\n\{\n    BYTE \*to;', 'pcFileFillVertexBuffer(DWORD *vb, int size, void *data)\n{\n    BYTE *to;\n    IDirect3DVertexBuffer8 *made;', K)
    c.change(H, r'D3DPOOL_MANAGED, vb, 0\);', f'D3DPOOL_MANAGED, &made, 0);\n    *vb = {word};', K); c.change(H, r'd3dBuffer(Lock|Unlock)\(\*vb', r'd3dBuffer\1(made', K, 2)
    for f in ('src/pc/preload.c', 'src/sglib/texture/EHtexture/sg_texarc.c'):
        c.change(f, r'd3dExists\(t->tex\)', 'd3dExists(PTR32(t->tex))', K); c.change(f, r'^(\s*)int n = t->n_levels;', r'\1int n = t->n_levels;\1IDirect3DTexture8 *made;', K)
        c.change(f, r'&t->tex, 0\);', f'&made, 0);\n        t->tex = {word};', K); c.change(f, r'd3dTexture(Lock|Unlock)\(t->tex', r'd3dTexture\1(made', K, 2)
    c.change('src/sglib/texture/EHtexture/sg_texarc.c', r'return t->tex;', 'return PTR32(t->tex);', K)
    # model3_vu1.c keeps the two addresses in the model's own data: pointers to such words
    m = 'src/sglib/renderer/TErender/model3_vu1.c'
    c.change(H, r'(pcFileMeshGetIndexBuffer\(pcFileMesh \*mesh, )IDirect3DIndexBuffer8 \*\*', r'\1DWORD *', K); c.change(H, r'(pcFileMeshGetVertexBuffer\(pcFileMesh \*mesh, )IDirect3DVertexBuffer8 \*\*', r'\1DWORD *', K)
    c.change(m, r'IDirect3DIndexBuffer8 \*\*ib;', 'DWORD *ib;', K); c.change(m, r'IDirect3DVertexBuffer8 \*\*vb;', 'DWORD *vb;', K); c.change(m, r'(?<=[(, )])\*(ib|vb)(?=[,)])', r'PTR32(*\1)', K, 8)

def make(tree, out):
    c = S.Copy(tree, out)
    S.x87(c, single=True); assembly(c); size_checks(c); S.message_programs(c); S.event_tables(c); S.static_inline(c); S.scene_lists(c)
    c.change('src/sh4/sys/apps/sf_allocatelist.c', r'pwl = tpwl \+ s;\n\s+db = \*\(int \*\)\(pwl - 8\);', 'db = *(int *)(tpwl + s - 8);', 'room for pointers of 8 bytes')
    c.change('src/sh4/game/objs/game_objset.c', r'\(int\)&ev_save_point', '{ .pt = (void *)&ev_save_point }', 'tables of events and doors: addresses')
    S.words(c); S.sizes(c); direct3d_in_files(c); return c

if __name__ == '__main__':
    T = R / 'work/port/pc-on-mac/tree'; make(R, T).report(); print(f'the copy: {T.relative_to(R)}')
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
