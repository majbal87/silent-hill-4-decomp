"""The changes that only the Xbox version needs to become a 64-bit program for Apple's chip, and the order of all. build.py calls make(); alone, to look at the copy:
  python3 -I port/xbox-on-mac/changes.py        makes work/port/xbox-on-mac/tree, says what was changed and how often
What the changes are for: port/shared/port64.py and docs/porting.md."""
import sys, re, pathlib
R = pathlib.Path(__file__).resolve().parents[2]; sys.path.append(str(R / 'port/shared')); import port64 as S

def assembly(c):
    K = 'assembly written as C'; H = 'include/sg_math.h'
    def body(f, head, text): c.change(f, r'(' + head + r')\s*\{(?:(?!\n\}|\n__inline|\nstatic).)*?__asm.*?(?:return \w+; \}|\n\})(?=[ \n])', lambda m: f'{m[1]}\n{{\n    {text}\n}}', K)
    body(H, r'float sgMathDivSqrtF\([^)]*\)', 'return n / __builtin_sqrtf(d);')          # the processor's quick root is right to 12 bits only; this one to all
    body(H, r'float itof\(int i\)', 'return (float)i;'); body(H, r'int ftoi4\(float f\)', 'return (int)__builtin_lrintf(f * 16.0f);')
    body(H, r'float sgMathClampF\([^)]*\)', 'f = f > min ? f : min; return f < max ? f : max;')
    body(H, r'float sgMathMaxF\([^)]*\)', 'return a > b ? a : b;'); body(H, r'float sgMathMinF\([^)]*\)', 'return a < b ? a : b;')
    c.change('src/sglib/utility/misc/sg_utility.c', r'__asm \{.*?pop ecx\s*\}', 'unsigned char *d = dst, *s = src;\n    while (bytes--) *d++ = *s++;', K)
    f = 'src/sglib/math/sg_math_custom.c'          # an angle brought into one turn: to the nearest whole number, then its lowest 24 bits with their sign
    c.change(f, r'__asm \{.*?movss    r, xmm0\s*\}', '{ int turn = (int)__builtin_lrintf(a * b); r = (float)((int)((unsigned int)turn << 8) >> 8) * c; }', K)
    c.change(f, r'__asm \{.*?emms\s*\}', '{\n        int i;\n        for (i = 0; i < 4; i++) { int turn = (int)__builtin_lrintf(src[i] * turn24_from_radian_xmm[i]); dst[i] = (float)((int)((unsigned int)turn << 8) >> 8) * radian_from_turn24_xmm[i]; }\n    }', K)
    c.change('src/sh4/sys/geometry/sf_animecontrol.c', r'\{ __asm \{ cvtss2si eax, f \} \}', '{ return (int)__builtin_lrintf(f); }', K)
    # a frame of a song: two samples as they are, a factor, then 14 samples of 4 bits, each on top of what the two before it foretell
    c.change('src/pc/sound/sound_stream.cpp', r'    int factor;\n    char count;\n\n    __asm \{.*?\n    \}\n\}', '''    short *out = (short *)to; int older = (short)(from[0] | from[1] << 8), last = (short)(from[2] | from[3] << 8), factor = (from[4] | from[5] << 8) << 14, i;

    out[0] = older; out[1] = last;
    for (i = 0; i < 14; i++) {
        int four = (int)((unsigned int)(from[6 + i / 2] >> (i & 1 ? 4 : 0)) << 28) >> 28;
        int sample = (int)((unsigned int)four * (unsigned int)factor - (unsigned int)older * 0x3350u + (unsigned int)last * 0x7298u) >> 14;
        out[2 + i] = sample; older = last; last = (short)sample;
    }
}''', K)

def buffers_in_files(c):
    """On the Xbox a texture, a colour table or a buffer is three words, and the second is the address of the contents. They lie in the loaded files, so they stay 32 bits wide"""
    K = 'heads of textures and buffers: the address stays a word'
    c.change('include/xbox_d3d.h', r'typedef struct XbResource \{ DWORD unknown_00; void \*data;', 'typedef struct XbResource { DWORD unknown_00; DWORD data;', K)
    c.change('include/xbox_d3d.h', r'\(\(WORD \*\)\(\(XbResource \*\)\(ib\)\)->data\)', '((WORD *)PTR32(((XbResource *)(ib))->data))', K)
    S.pointer(c, 'src/sglib/renderer/TErender/model3_vu1.c', r'\(void \*\)', r'XD3D_RESOURCE\(&mesh->index\)->contents', 2, K)
    S.pointer(c, 'src/pc/movie_graph.cpp', r'\(XmvPackets \*\)', 'context', 2)
    # a room's buffers: the file has three words of room for the head, and the game keeps the head's address in the first
    c.change('include/pc_preload.h', r'IDirect3D(?:Index|Vertex)Buffer8 \*(ib|vb);', r'DWORD \1;', K, 2)
    c.change('src/sglib/renderer/EMrender/sg_emrender_vu1.c', r'(#define XBOX_FILE_BUFFER\(buffer, field, type, Header\)) \\\n.*?return &buffer.field;\n\n', r'''\1 \\
    static type *head; \\
    head = (type *)&buffer; \\
    if (!buffer.field) { memset(&buffer, 0, sizeof(XD3DResource)); Header(0, 0, 0, 0, head, 0); } \\
    buffer.field = (DWORD)(size_t)head; \\
    return &head;

''', K)

def letters(c):
    """The names of saved games are texts of 16-bit letters, and the Mac's functions for wide letters take 32 bits. console.cpp has three of our own"""
    f = 'src/pc/save_file.cpp'; K = 'texts of 16-bit letters'
    c.change(f, r'\b(wcslen|wcscpy|wcscmp)\(', r'standin_\1(', K, None)
    c.change(f, r'(#include "xbox_save.h"[^\n]*\n)', r'\1size_t standin_wcslen(const WCHAR *s);\nWCHAR *standin_wcscpy(WCHAR *to, const WCHAR *from);\nint standin_wcscmp(const WCHAR *a, const WCHAR *b);\n', K)

def make(tree, out):
    c = S.Copy(tree, out)
    S.x87(c, single=False); assembly(c); S.message_programs(c); S.event_tables(c); S.static_inline(c); S.scene_lists(c)
    c.change('src/sh4/sys/apps/sf_allocatelist.c', r'\(u32\)(t?pwl) \+ s', r'\1 + s', 'room for pointers of 8 bytes', None)          # the address was made a number and back: without that it is as in the PC version
    S.words(c); S.sizes(c); buffers_in_files(c); letters(c)
    # The seed of the random numbers is read from memory that nobody has set. Here it is always 0, so that two runs are the same
    c.change('src/pc/main.c', r'int rtc\[2\];', 'int rtc[2] = { 0, 0 };', 'a seed for the random numbers'); return c

if __name__ == '__main__':
    T = R / 'work/port/xbox-on-mac/tree'; make(R / 'xbox', T).report(); print(f'the copy: {T.relative_to(R)}')
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
