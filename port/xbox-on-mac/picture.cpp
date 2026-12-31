/* The Xbox's Direct3D, as far as the game needs it, with a small and slow renderer behind it that calculates everything on the processor. It runs the game's own vertex shaders, which are machine code of the
   Xbox's graphics chip (xbox/src/pc/shaders/xvs.h says how an instruction is packed), and fills triangles with the first texture, depth, alpha test and blending. It leaves out fog, the stencil (so the
   shadows), the two pixel shaders, the second texture and the smaller copies of textures: the picture can be recognised and is not right.
   It draws only the frames that the environment variable SH4_PICTURES names, for example SH4_PICTURES=600,900, and writes each as picture-<frame>.ppm into the folder SH4_PICTURES_TO.
   In all other frames the calls are only counted. */
#include "xbox_d3d.h"
#include <math.h>
#include <stdio.h>
#include <map>
#include <string>
#include <vector>
#include "trial.h"

/* What stands for a texture, a colour table or a buffer: these words, in the game's files too. `contents` is the lower half of an address (port64.h) */
struct Head { DWORD common, contents, lock, format, size; };
struct Surface { int w, h; DWORD *pixels; };          /* what is drawn into or copied: 32 bits a pixel, row by row */
struct Shader { std::vector<DWORD> points, code; };          /* what a point consists of, and the instructions */
struct Point { float x, y, z, w, u, v, color[4]; };          /* a shader's result */
struct Picture { int w, h; bool rows; std::vector<DWORD> pixels; };          /* a texture unpacked; rows: its u and v count pixels, not from 0 to 1 */

extern "C" { DWORD D3D__RenderState[256], D3D__TextureState[4][32], D3D__DirtyFlags; WORD *D3D__IndexData; }
#define RS D3D__RenderState
#define TSS D3D__TextureState[0]
static std::vector<Shader> shaders(1); static DWORD shader; static float constants[192][4];
static Head *texture, *palette; static BYTE *stream[2]; static UINT stride_of[2];
static Surface *back, *target; static std::vector<float> depth(640 * 480); static bool drawing; static long n_draws, n_points, n_textures;
static std::map<std::pair<unsigned long long, DWORD>, Picture> unpacked;

/* ---------------------------------------------------------------- textures */
enum { L8 = 0, R5G6B5 = 5, A8R8G8B8 = 6, X8R8G8B8 = 7, P8 = 0xb, DXT1 = 0xc, DXT3 = 0xe, DXT5 = 0xf, LIN_A8R8G8B8 = 0x12, A8 = 0x19, LIN_X8R8G8B8 = 0x1e };
static int log2_of(UINT n) { int l = 0; while (1u << l < n) l++; return l; }
static int bytes_of(int format) { return format == L8 || format == P8 || format == A8 ? 1 : format == R5G6B5 ? 2 : 4; }
/* The chip keeps the pixels of a texture not row by row: the bits of x and y take turns in a pixel's number */
static UINT place(UINT x, UINT y, int log_w, int log_h)
{
    UINT n = 0; int bit = 0;
    for (int i = 0; i < 12; i++) { if (i < log_w) n |= (x >> i & 1) << bit++; if (i < log_h) n |= (y >> i & 1) << bit++; }
    return n;
}
static DWORD from565(UINT c) { UINT r = c >> 11, g = c >> 5 & 63, b = c & 31; return 0xff000000 | (r << 3 | r >> 2) << 16 | (g << 2 | g >> 4) << 8 | (b << 3 | b >> 2); }
static void unpack_blocks(Picture &o, const BYTE *data, int format)          /* DXT: squares of 4 x 4 pixels with two colours, two more between them, and 2 bits for each pixel */
{
    int size = format == DXT1 ? 8 : 16, across = (o.w + 3) / 4;

    for (int block = 0; block < across * ((o.h + 3) / 4); block++) {
        const BYTE *b = data + block * size, *c = b + size - 8; UINT first = c[0] | c[1] << 8, second = c[2] | c[3] << 8, bits; DWORD color[4] = { from565(first), from565(second) }; int alpha[8]; unsigned long long alphas = 0;
        auto mix = [&](int m, int n) { DWORD r = 0xff000000; for (int s = 0; s < 24; s += 8) r |= ((color[0] >> s & 255) * m + (color[1] >> s & 255) * n) / (m + n) << s; return r; };
        memcpy(&bits, c + 4, 4); if (size == 16) memcpy(&alphas, b, 8);
        if (first > second || format != DXT1) { color[2] = mix(2, 1); color[3] = mix(1, 2); } else { color[2] = mix(1, 1); color[3] = 0; }
        alpha[0] = b[0]; alpha[1] = b[1];
        for (int i = 1; i < 7; i++) alpha[i + 1] = alpha[0] > alpha[1] ? (alpha[0] * (7 - i) + alpha[1] * i) / 7 : i < 5 ? (alpha[0] * (5 - i) + alpha[1] * i) / 5 : i == 5 ? 0 : 255;
        for (int i = 0; i < 16; i++) {
            int x = block % across * 4 + (i & 3), y = block / across * 4 + (i >> 2); DWORD v = color[bits >> i * 2 & 3];
            if (x >= o.w || y >= o.h) continue;
            if (format == DXT3) v = (v & 0xffffff) | (DWORD)(alphas >> i * 4 & 15) * 17 << 24;
            if (format == DXT5) v = (v & 0xffffff) | (DWORD)alpha[alphas >> (16 + i * 3) & 7] << 24;
            o.pixels[y * o.w + x] = v;
        }
    }
}
static Picture *unpack(Head *t, Head *p)
{
    int format = t->format >> 8 & 255, log_w = t->format >> 20 & 15, log_h = t->format >> 24 & 15, pitch = 0; auto key = std::make_pair((unsigned long long)t->contents << 32 | (format == P8 && p ? p->contents : 0), t->format ^ t->size);
    auto old = unpacked.find(key); if (old != unpacked.end()) return &old->second;
    Picture &o = unpacked[key]; const BYTE *data = (BYTE *)PTR32(t->contents); const DWORD *colors = p ? (DWORD *)PTR32(p->contents) : 0;

    o.rows = t->size != 0; o.w = o.rows ? (t->size & 0xfff) + 1 : 1 << log_w; o.h = o.rows ? (t->size >> 12 & 0xfff) + 1 : 1 << log_h; if (o.rows) pitch = ((t->size >> 24) + 1) * 64;
    if (!data || o.w > 4096 || o.h > 4096) { o.w = o.h = 1; o.pixels.assign(1, 0xffff00ff); return &o; }
    o.pixels.resize(o.w * o.h); if (format == DXT1 || format == DXT3 || format == DXT5) { unpack_blocks(o, data, format); return &o; }
    for (int y = 0; y < o.h; y++) for (int x = 0; x < o.w; x++) {
        UINT i = o.rows ? 0 : place(x, y, log_w, log_h); DWORD v = 0xffff00ff;          /* a format that is not known: violet */
        switch (format) {
        case L8: v = 0xff000000 | data[i] * 0x10101; break;
        case A8: v = 0xffffff | data[i] << 24; break;
        case P8: if (colors) v = colors[data[i]]; break;
        case R5G6B5: v = from565(((const WORD *)data)[i]); break;
        case A8R8G8B8: v = ((const DWORD *)data)[i]; break;
        case X8R8G8B8: v = ((const DWORD *)data)[i] | 0xff000000; break;
        case LIN_A8R8G8B8: v = *(const DWORD *)(data + y * pitch + x * 4); break;
        case LIN_X8R8G8B8: v = *(const DWORD *)(data + y * pitch + x * 4) | 0xff000000; break;
        }
        o.pixels[y * o.w + x] = v;
    }
    return &o;
}

/* ---------------------------------------------------------------- the vertex shaders */
/* Each instruction does two things at once: one of the first kind (mov, mul, add ...) and one of the second (1/x, 1/sqrt), with up to three sources A, B, C */
static Point run_shader(const Shader &s, float in[16][4])
{
    float r[16][4] = {}, out[16][4] = {}; int a0 = 0, n = s.code[0] >> 16;

    for (int i = 3; i < 5; i++) for (int j = 0; j < 4; j++) out[i][j] = 1;          /* the two colours, if the shader writes none */
    for (int i = 0; i < n; i++) {
        DWORD w1 = s.code[2 + i * 4], w2 = s.code[3 + i * 4], w3 = s.code[4 + i * 4]; float A[4], B[4], C[4], m[4] = {}, second[4] = {}, dot = 0; int constant = (w1 >> 13 & 255) + (w3 & 2 ? a0 : 0), op = w1 >> 21 & 15, op2 = w1 >> 25 & 7;
        if (constant < 0 || constant > 191) constant = 0;
        auto source = [&](int kind, int reg, bool negative, int swizzle, float *to) {
            const float *p = kind == 1 ? (reg == 12 ? out[0] : r[reg]) : kind == 2 ? in[w1 >> 9 & 15] : constants[constant];          /* r12 is the place on the screen, to be read again */
            for (int k = 0; k < 4; k++) to[k] = negative ? -p[swizzle >> (6 - 2 * k) & 3] : p[swizzle >> (6 - 2 * k) & 3];
        };
        source(w2 >> 26 & 3, w2 >> 28, w1 >> 8 & 1, w1 & 255, A); source(w2 >> 11 & 3, w2 >> 13 & 15, w2 >> 25 & 1, w2 >> 17 & 255, B); source(w3 >> 28 & 3, (w2 & 3) << 2 | w3 >> 30, w2 >> 10 & 1, w2 >> 2 & 255, C);
        if (op == 5 || op == 7) for (int k = 0; k < (op == 5 ? 3 : 4); k++) dot += A[k] * B[k];
        for (int k = 0; k < 4; k++) switch (op) {
            case 1: m[k] = A[k]; break; case 2: m[k] = A[k] * B[k]; break; case 3: m[k] = A[k] + C[k]; break; case 4: m[k] = A[k] * B[k] + C[k]; break; case 5: case 7: m[k] = dot; break;
            case 9: m[k] = fminf(A[k], B[k]); break; case 10: m[k] = fmaxf(A[k], B[k]); break;
        }
        if (op == 13) a0 = (int)floorf(A[0]);
        for (int k = 0; k < 4; k++) second[k] = op2 == 1 ? C[0] : op2 == 2 || op2 == 3 ? 1 / C[0] : op2 == 4 ? 1 / sqrtf(fabsf(C[0])) : 0;
        int to = w3 >> 20 & 15, to_out = w3 >> 3 & 255; float *R = to == 12 ? out[0] : r[to];
        for (int k = 0; k < 4; k++) {
            if (w3 >> 24 >> (3 - k) & 1) R[k] = m[k];
            if (w3 >> 16 >> (3 - k) & 1) R[k] = second[k];
            if (to_out < 16 && w3 >> 12 >> (3 - k) & 1) out[to_out][k] = w3 & 4 ? second[k] : m[k];
        }
    }
    return { out[0][0], out[0][1], out[0][2], out[0][3], out[9][0], out[9][1], { out[3][0], out[3][1], out[3][2], out[3][3] } };
}

/* ---------------------------------------------------------------- triangles. The numbers of the states' values: xbox_d3d.h */
static bool passes(DWORD test, float a, float b) { return test == D3DCMP_ALWAYS || (test & 1 && a < b) || (test & 2 && a == b) || (test & 4 && a > b); }
static float factor(DWORD f, const float *source, const float *dest, int k)
{
    switch (f) {
    case D3DBLEND_ZERO: return 0; case D3DBLEND_ONE: return 1; case 0x300: return source[k]; case 0x301: return 1 - source[k]; case D3DBLEND_SRCALPHA: return source[3]; case D3DBLEND_INVSRCALPHA: return 1 - source[3];
    case D3DBLEND_DESTALPHA: return dest[3]; case D3DBLEND_INVDESTALPHA: return 1 - dest[3]; case 0x306: return dest[k]; case D3DBLEND_CONSTANTALPHA: return (RS[D3DRS_BLENDCOLOR] >> 24) / 255.f;
    case D3DBLEND_INVCONSTANTALPHA: return 1 - (RS[D3DRS_BLENDCOLOR] >> 24) / 255.f;
    }
    return 1;
}
static const int channel[4] = { 16, 8, 0, 24 };          /* red, green, blue, alpha */
static int wrapped(float f, int n, bool pixels, DWORD mode) { int i = (int)floorf(pixels ? f : f * n); return pixels || mode == D3DTADDRESS_CLAMP ? (i < 0 ? 0 : i >= n ? n - 1 : i) : (i % n + n) % n; }
static void triangle(const Point &a, const Point &b, const Point &c, const Picture *t)
{
    const Point *V[3] = { &a, &b, &c }; float area = (b.x - a.x) * (c.y - a.y) - (c.x - a.x) * (b.y - a.y); bool tests_depth = RS[D3DRS_ZENABLE] && target->w == 640;

    if (!(a.w > 0 && b.w > 0 && c.w > 0) || !(fabsf(area) > 1e-6f)) return;          /* one that reaches behind the camera is left out whole */
    int x0 = (int)fmaxf(0, floorf(fminf(a.x, fminf(b.x, c.x)))), x1 = (int)fminf(target->w - 1, ceilf(fmaxf(a.x, fmaxf(b.x, c.x)))), y0 = (int)fmaxf(0, floorf(fminf(a.y, fminf(b.y, c.y)))), y1 = (int)fminf(target->h - 1, ceilf(fmaxf(a.y, fmaxf(b.y, c.y))));
    for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) {
        float X = x + .5f, Y = y + .5f, wb = ((X - a.x) * (c.y - a.y) - (c.x - a.x) * (Y - a.y)) / area, wc = ((b.x - a.x) * (Y - a.y) - (X - a.x) * (b.y - a.y)) / area, wa = 1 - wb - wc;
        if (wa < 0 || wb < 0 || wc < 0) continue;
        float z = a.z * wa + b.z * wb + c.z * wc, *here = &depth[(y * 640 + x) % (640 * 480)]; if (tests_depth && !passes(RS[D3DRS_ZFUNC], z, *here)) continue;
        float share[3] = { wa / a.w, wb / b.w, wc / c.w }, sum = share[0] + share[1] + share[2], u = 0, v = 0, diffuse[4] = {}, tex[4] = { 1, 1, 1, 1 }, color[4];
        for (int i = 0; i < 3; i++) { float q = share[i] / sum; u += V[i]->u * q; v += V[i]->v * q; for (int k = 0; k < 4; k++) diffuse[k] += fminf(1, fmaxf(0, V[i]->color[k])) * q; }
        if (t) { DWORD q = t->pixels[wrapped(v, t->h, t->rows, TSS[D3DTSS_ADDRESSV]) * t->w + wrapped(u, t->w, t->rows, TSS[D3DTSS_ADDRESSU])]; for (int k = 0; k < 4; k++) tex[k] = (q >> channel[k] & 255) / 255.f; }
        auto argument = [&](DWORD which, int k) { which &= 15; return which == D3DTA_TEXTURE ? tex[k] : which == D3DTA_TFACTOR ? (RS[D3DRS_TEXTUREFACTOR] >> channel[k] & 255) / 255.f : diffuse[k]; };
        for (int k = 0; k < 4; k++) {
            DWORD op = TSS[k < 3 ? D3DTSS_COLOROP : D3DTSS_ALPHAOP]; float A = argument(TSS[k < 3 ? D3DTSS_COLORARG1 : D3DTSS_ALPHAARG1], k), B = argument(TSS[k < 3 ? D3DTSS_COLORARG2 : D3DTSS_ALPHAARG2], k);
            color[k] = fminf(1, op <= D3DTOP_DISABLE ? diffuse[k] : op == D3DTOP_SELECTARG1 ? A : op == D3DTOP_SELECTARG2 ? B : op == D3DTOP_ADD ? A + B : op == 5 ? A * B * 2 : op == 6 ? A * B * 4 : A * B);
        }
        if (RS[D3DRS_ALPHATESTENABLE] && !passes(RS[D3DRS_ALPHAFUNC], floorf(color[3] * 255 + .5f), (float)RS[D3DRS_ALPHAREF])) continue;
        if (tests_depth && RS[D3DRS_ZWRITEENABLE]) *here = z;
        DWORD &pixel = target->pixels[y * target->w + x], mask = (RS[D3DRS_COLORWRITEENABLE] & 0xffffff ? 0xffffff : 0) | (RS[D3DRS_COLORWRITEENABLE] >> 24 ? 0xff000000 : 0), made = 0; float dest[4];
        for (int k = 0; k < 4; k++) dest[k] = (pixel >> channel[k] & 255) / 255.f;
        for (int k = 0; k < 4; k++) {
            float s = color[k];
            if (RS[D3DRS_ALPHABLENDENABLE]) {
                float d = dest[k] * factor(RS[D3DRS_DESTBLEND], color, dest, k); DWORD op = RS[D3DRS_BLENDOP];
                s *= factor(RS[D3DRS_SRCBLEND], color, dest, k); s = op == D3DBLENDOP_SUBTRACT ? s - d : op == D3DBLENDOP_REVSUBTRACT ? d - s : s + d;
            }
            made |= (DWORD)(fminf(1, fmaxf(0, s)) * 255 + .5f) << channel[k];
        }
        pixel = (pixel & ~mask) | (made & mask);
    }
}
static void draw(DWORD type, UINT n, const WORD *indices, const BYTE *points, UINT stride)
{
    n_draws++; n_points += n; if (!drawing || !target || n < 3 || !shader || shader >= shaders.size()) return;
    const Shader &s = shaders[shader]; UINT first = 0, end = n; std::vector<Point> V; Picture *t = texture ? unpack(texture, palette) : 0;

    if (indices) { first = 65535; end = 0; for (UINT i = 0; i < n; i++) { if (indices[i] < first) first = indices[i]; if (indices[i] + 1u > end) end = indices[i] + 1u; } }
    for (UINT i = first; i < end; i++) {
        float in[16][4]; const BYTE *p = 0;
        for (auto &q : in) { q[0] = q[1] = q[2] = 0; q[3] = 1; }
        for (DWORD d : s.points) {
            int reg = d & 15, form = d >> 16 & 255;
            if (d == 0xffffffff) break;
            if (d >> 29 == 1) { int k = d & 1; p = points ? points + i * stride : stream[k] ? stream[k] + i * stride_of[k] : 0; continue; }          /* from here on: out of this stream */
            if (!p) return;
            if (form == 0x40) { in[reg][0] = p[2] / 255.f; in[reg][1] = p[1] / 255.f; in[reg][2] = p[0] / 255.f; in[reg][3] = p[3] / 255.f; p += 4; }          /* a colour */
            else { memcpy(in[reg], p, (form >> 4) * 4); p += (form >> 4) * 4; }          /* one to four floats */
        }
        V.push_back(run_shader(s, in));
    }
    auto at = [&](UINT i) -> const Point & { return V[(indices ? indices[i] : i) - first]; };
    if (type == D3DPT_TRIANGLELIST) for (UINT i = 0; i + 2 < n; i += 3) triangle(at(i), at(i + 1), at(i + 2), t);
    else if (type == D3DPT_TRIANGLESTRIP) for (UINT i = 0; i + 2 < n; i++) triangle(at(i), at(i + 1), at(i + 2), t);
    else if (type == D3DPT_TRIANGLEFAN) for (UINT i = 1; i + 1 < n; i++) triangle(at(0), at(i), at(i + 1), t);
    else if (type == D3DPT_QUADLIST) for (UINT i = 0; i + 3 < n; i += 4) { triangle(at(i), at(i + 1), at(i + 2), t); triangle(at(i), at(i + 2), at(i + 3), t); }
}
static bool is_wanted(int frame) { const char *p = getenv("SH4_PICTURES"); while (p && *p) { if (atoi(p) == frame) return true; p = strchr(p, ','); if (p) p++; } return false; }
static void write_picture(void)
{
    char name[64]; snprintf(name, sizeof(name), "/picture-%05d.ppm", trial_frame); const char *folder = getenv("SH4_PICTURES_TO"); FILE *f = folder ? fopen((std::string(folder) + name).c_str(), "wb") : 0;
    if (!f) { printf("the picture could not be written: SH4_PICTURES_TO must name a folder, with its whole path\n"); return; }
    fprintf(f, "P6 640 480 255\n"); for (int i = 0; i < 640 * 480; i++) { DWORD c = back->pixels[i]; fputc(c >> 16 & 255, f); fputc(c >> 8 & 255, f); fputc(c & 255, f); }
    fclose(f); printf("[%d] a picture was written: %s\n", trial_frame, name + 1);
}
void picture_report(void) { printf("the picture: %ld calls to draw, %ld points; %ld textures made\n", n_draws, n_points, n_textures); }

/* ================================================================ the library's functions, in the order of xbox_d3d.h */
static Head *make_head(DWORD size) { Head *h = (Head *)window_memory(sizeof(Head)); h->contents = (DWORD)(size_t)window_memory(size); return h; }
static Surface *make_surface(int w, int h, DWORD *pixels) { return new Surface{ w, h, pixels ? pixels : (DWORD *)window_memory(w * h * 4) }; }
extern "C" {
IDirect3D8 *Direct3DCreate8(UINT sdk_version) { return (IDirect3D8 *)&back; }
HRESULT Direct3D_GetAdapterIdentifier(UINT adapter, DWORD flags, D3DADAPTER_IDENTIFIER8 *id) { memset(id, 0, sizeof(*id)); return D3D_OK; }
HRESULT Direct3D_GetDeviceCaps(UINT adapter, DWORD type, D3DCAPS8 *caps) { memset(caps, 0, sizeof(*caps)); return D3D_OK; }
HRESULT Direct3D_GetAdapterDisplayMode(UINT adapter, D3DDISPLAYMODE *mode) { memset(mode, 0, sizeof(*mode)); return D3D_OK; }
/* The library begins with states that the game never sets. Without them nothing is written into the picture */
HRESULT Direct3D_CreateDevice(UINT adapter, DWORD type, HWND window, DWORD flags, D3DPRESENT_PARAMETERS *param, IDirect3DDevice8 **dev)
{
    RS[D3DRS_COLORWRITEENABLE] = 0x1010101; RS[D3DRS_SRCBLEND] = D3DBLEND_ONE; RS[D3DRS_DESTBLEND] = D3DBLEND_ZERO; RS[D3DRS_BLENDOP] = D3DBLENDOP_ADD; RS[D3DRS_ZFUNC] = D3DCMP_LESSEQUAL; RS[D3DRS_ALPHAFUNC] = D3DCMP_ALWAYS;
    target = back = make_surface(640, 480, 0); *dev = (IDirect3DDevice8 *)&back; return D3D_OK;
}
IDirect3DSurface8 *D3DDevice_GetBackBuffer2(int no) { return (IDirect3DSurface8 *)back; }
IDirect3DSurface8 *D3DDevice_GetRenderTarget2(void) { return (IDirect3DSurface8 *)back; }
IDirect3DSurface8 *D3DDevice_GetDepthStencilSurface2(void) { static Surface s; return (IDirect3DSurface8 *)&s; }

/* the states that have a function each: the game's code writes all others into the table itself */
#define STATE(name, number) void D3DDevice_SetRenderState_##name(DWORD value) { RS[number] = value; }
STATE(PSTextureModes, 136) STATE(VertexBlend, 137) STATE(FogColor, 138) STATE(FillMode, 139) STATE(BackFillMode, 140) STATE(TwoSidedLighting, 141) STATE(NormalizeNormals, 142) STATE(ZEnable, 143) STATE(StencilEnable, 144)
STATE(StencilFail, 145) STATE(FrontFace, 146) STATE(CullMode, 147) STATE(TextureFactor, 148) STATE(ZBias, 149) STATE(LogicOp, 150) STATE(EdgeAntiAlias, 151) STATE(MultiSampleAntiAlias, 152) STATE(MultiSampleMask, 153)
STATE(MultiSampleMode, 154) STATE(MultiSampleRenderTargetMode, 155) STATE(ShadowFunc, 156) STATE(LineWidth, 157) STATE(SampleAlpha, 158) STATE(Dxt1NoiseEnable, 159) STATE(YuvEnable, 160) STATE(OcclusionCullEnable, 161)
STATE(StencilCullEnable, 162) STATE(RopZCmpAlwaysRead, 163) STATE(RopZRead, 164) STATE(DoNotCullUncompressed, 165)

/* A frame is over. Here the trial begins and ends its frames */
DWORD D3DDevice_Swap(DWORD flags)
{
    if (drawing) write_picture();
    if (trial_frame) trial_after_frame();
    if (trial_frame == trial_frames) trial_end();
    trial_frame++; trial_before_frame(); drawing = is_wanted(trial_frame); unpacked.clear(); return trial_frame;
}
void D3DDevice_Clear(DWORD count, const void *rects, DWORD what, D3DCOLOR color, float z, DWORD stencil)
{
    if (!drawing || !target) return;
    if (what & D3DCLEAR_TARGET) for (int i = 0; i < target->w * target->h; i++) target->pixels[i] = color;
    if (what & D3DCLEAR_ZBUFFER) for (float &d : depth) d = z;
}
void D3DDevice_SetTexture(DWORD stage, IDirect3DTexture8 *t) { if (stage == 0) texture = (Head *)t; }
void D3DDevice_SetPalette(DWORD stage, void *p) { if (stage == 0) palette = (Head *)p; }
void D3DDevice_SetStreamSource(UINT no, IDirect3DVertexBuffer8 *vb, UINT stride) { stream[no & 1] = vb ? (BYTE *)PTR32(((Head *)vb)->contents) : 0; stride_of[no & 1] = stride; }
void D3DDevice_SetIndices(IDirect3DIndexBuffer8 *ib, UINT base) { D3D__IndexData = ib ? (WORD *)PTR32(((Head *)ib)->contents) : 0; }
IDirect3DVertexBuffer8 *D3DDevice_CreateVertexBuffer2(UINT length) { return (IDirect3DVertexBuffer8 *)make_head(length); }
IDirect3DIndexBuffer8 *D3DDevice_CreateIndexBuffer2(UINT length) { return (IDirect3DIndexBuffer8 *)make_head(length); }
BYTE *D3DVertexBuffer_Lock2(IDirect3DVertexBuffer8 *vb, DWORD flags) { return (BYTE *)PTR32(((Head *)vb)->contents); }
void XGSetVertexBufferHeader(UINT length, DWORD usage, DWORD fvf, D3DPOOL pool, IDirect3DVertexBuffer8 *vb, UINT data) { ((Head *)vb)->contents = data; }
void XGSetIndexBufferHeader(UINT length, DWORD usage, D3DFORMAT format, D3DPOOL pool, IDirect3DIndexBuffer8 *ib, UINT data) { ((Head *)ib)->contents = data; }
void D3DDevice_DrawVerticesUP(D3DPRIMITIVETYPE type, UINT n, const void *points, UINT stride) { draw(type, n, 0, (const BYTE *)points, stride); }
void D3DDevice_DrawIndexedVertices(D3DPRIMITIVETYPE type, UINT n, const WORD *indices) { draw(type, n, indices, 0, 0); }
void D3DDevice_DrawIndexedVerticesUP(DWORD type, UINT n, const void *indices, const void *points, UINT stride) { draw(type, n, (const WORD *)indices, (const BYTE *)points, stride); }

/* textures and surfaces. A texture that is drawn into lies row by row, and its head gives its size in the last word */
IDirect3DTexture8 *D3DDevice_CreateTexture2(UINT w, UINT h, UINT layers, UINT levels, DWORD usage, D3DFORMAT format, DWORD type)
{
    bool rows = format == LIN_A8R8G8B8 || format == LIN_X8R8G8B8; UINT pitch = (w * 4 + 63) / 64; Head *t = make_head(rows ? pitch * 64 * h : (1 << log2_of(w)) * (1 << log2_of(h)) * 4 * 2);

    n_textures++; t->format = format << 8 | log2_of(w) << 20 | log2_of(h) << 24; t->size = rows ? (w - 1) | (h - 1) << 12 | (pitch - 1) << 24 : 0; return (IDirect3DTexture8 *)t;
}
static void size_of(Head *t, UINT level, int *w, int *h)
{
    *w = (t->size ? (t->size & 0xfff) + 1 : 1u << (t->format >> 20 & 15)) >> level; *h = (t->size ? (t->size >> 12 & 0xfff) + 1 : 1u << (t->format >> 24 & 15)) >> level;
    if (!*w) *w = 1;
    if (!*h) *h = 1;
}
IDirect3DSurface8 *D3DTexture_GetSurfaceLevel2(IDirect3DTexture8 *t, UINT level) { int w, h; size_of((Head *)t, level, &w, &h); return (IDirect3DSurface8 *)make_surface(w, h, (DWORD *)PTR32(((Head *)t)->contents)); }
void D3DTexture_LockRect(IDirect3DTexture8 *texture_, UINT level, D3DLOCKED_RECT *locked, const RECT *rect, DWORD flags)
{
    Head *t = (Head *)texture_; int w, h; size_of(t, level, &w, &h); locked->Pitch = t->size ? ((t->size >> 24) + 1) * 64 : w * bytes_of(t->format >> 8 & 255); locked->pBits = PTR32(t->contents);
}
void D3DTexture_GetLevelDesc(IDirect3DTexture8 *t, UINT level, D3DSURFACE_DESC *desc) { int w, h; size_of((Head *)t, level, &w, &h); memset(desc, 0, sizeof(*desc)); desc->Width = w; desc->Height = h; }
void D3DDevice_CopyRects(IDirect3DSurface8 *from, const RECT *rects, UINT count, IDirect3DSurface8 *to, const POINT *points)          /* only the whole, from one size to the same */
{
    Surface *a = (Surface *)from, *b = (Surface *)to; if (drawing && a->w == b->w && a->h == b->h) memcpy(b->pixels, a->pixels, a->w * a->h * 4);
    unpacked.clear();
}
void D3DDevice_SetRenderTarget(IDirect3DSurface8 *t, IDirect3DSurface8 *d) { if (t) target = (Surface *)t; unpacked.clear(); }
IDirect3DPalette8 *D3DDevice_CreatePalette2(DWORD size) { return (IDirect3DPalette8 *)make_head(256 * 4); }
D3DCOLOR *D3DPalette_Lock2(IDirect3DPalette8 *p, DWORD flags) { return (D3DCOLOR *)PTR32(((Head *)p)->contents); }
/* rows into the chip's own order, and back */
static void reorder(const BYTE *source, BYTE *dest, int pitch, const RECT *rect, const POINT *point, DWORD w, DWORD h, DWORD bytes, bool into)
{
    RECT r = { 0, 0, (LONG)w, (LONG)h }; POINT to = { 0, 0 }; if (rect) r = *rect; if (point) to = *point; if (!pitch) pitch = (r.right - r.left) * bytes;
    for (int y = r.top; y < r.bottom; y++) for (int x = r.left; x < r.right; x++) {
        int tx = x - r.left + to.x, ty = y - r.top + to.y;
        if (into) memcpy(dest + place(tx, ty, log2_of(w), log2_of(h)) * bytes, source + y * pitch + x * bytes, bytes); else memcpy(dest + ty * pitch + tx * bytes, source + place(x, y, log2_of(w), log2_of(h)) * bytes, bytes);
    }
}
void XGSwizzleRect(const void *source, int pitch, const RECT *rect, void *dest, DWORD w, DWORD h, const POINT *point, DWORD bytes) { reorder((const BYTE *)source, (BYTE *)dest, pitch, rect, point, w, h, bytes, true); }
void XGUnswizzleRect(const void *source, DWORD w, DWORD h, const RECT *rect, void *dest, int pitch, const POINT *point, DWORD bytes) { reorder((const BYTE *)source, (BYTE *)dest, pitch, rect, point, w, h, bytes, false); }

/* shaders and their constants. The two pixel shaders do nothing */
HRESULT D3DDevice_CreateVertexShader(const DWORD *points, const DWORD *code, DWORD *handle, DWORD usage)
{
    Shader s; for (const DWORD *p = points; ; p++) { s.points.push_back(*p); if (*p == 0xffffffff) break; }
    s.code.assign(code, code + 1 + (code[0] >> 16) * 4); shaders.push_back(s); *handle = shaders.size() - 1; return D3D_OK;
}
void D3DDevice_SetVertexShader(DWORD handle) { shader = handle; }
static void set_constants(int no, const float *value, DWORD numbers) { if (no >= 0 && no * 4 + numbers <= 192 * 4) memcpy(constants[no], value, numbers * 4); }
void D3DDevice_SetVertexShaderConstant1(int no, const float *value) { set_constants(no, value, 4); }
void D3DDevice_SetVertexShaderConstant4(int no, const float *value) { set_constants(no, value, 16); }
void D3DDevice_SetVertexShaderConstantNotInline(int no, const float *value, DWORD numbers) { set_constants(no, value, numbers); }
HRESULT D3DDevice_CreatePixelShader(const D3DPIXELSHADERDEF *def, DWORD *handle) { static DWORD n; *handle = ++n; return D3D_OK; }
void D3DDevice_SetPixelShader(DWORD handle) {}
float *D3DXMatrixTranspose(float *out, const float *m) { float t[16]; for (int i = 0; i < 16; i++) t[i] = m[i % 4 * 4 + i / 4]; memcpy(out, t, sizeof(t)); return out; }
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
