/* sglib/texture/EHtexture/sg_texmanage.c: which picture lies where in the PS2's video memory.
   A picture gets an entry the first time it is asked for. Entries hang in a list, those used most recently at the front; the end of the list is
   given up when room is needed. Free pieces of memory are entries too, with the address 1. On the Xbox, as on the PC, this still runs for every
   picture of a model, but sgModelDefaultTextureLoad (model3_texture.c), which asks for the entry, reads only the picture's size from it: what
   is drawn are Direct3D's textures (sg_texarc.c).
   sgTexManageSetTextureBuffer and sgTexManageSetClutBuffer are inside sgTexManageInit. Of the prototype's functions for color tables the Xbox
   program has sgClutManageReset alone (the PC has none); not in it either: those for fixed places and for a part of the memory set aside. */
#include "sg_texture.h"
#include <stdio.h>
#include <string.h>

/* a color table's entry */
typedef struct _Clut {
    struct _Clut *prev;
    struct _Clut *next;
    void *addr;
    unsigned short bp;
    unsigned short psm;
    short size;
    unsigned short offset;
} _Clut;                                      /* 0x14 bytes */
/* a picture's entry */
typedef struct _Texture {
    struct _Texture *prev;
    struct _Texture *next;
    void *addr;                               /* 08  the picture's data; 1: free memory, 0: the end of the list */
    int data_psm;                             /* 0c */
    sgTexture tex_page;                       /* 10  where it lies */
    int check;                                /* 20 */
} _Texture;                                   /* 0x24 bytes */
typedef struct _TextureBuffer {
    _Texture textures[80];                    /* 0000 */
    _Clut cluts[1000];                        /* 0b40 */
    _Texture texture_head;                    /* 5960  the list is a ring through this one */
    _Texture *texture_free;                   /* 5984  unused entries, linked by `next` */
    _Clut clut_head;                          /* 5988 */
    _Clut *clut_free;                         /* 599c */
    int texture_base;                         /* 59a0  in blocks of 256 bytes, like the next */
    int texture_buffer_size;                  /* 59a4 */
    int texture_buffer_secured;               /* 59a8 */
    int clut_base;                            /* 59ac */
    int clut_buffer_size;                     /* 59b0 */
} _TextureBuffer;                             /* 0x59b4 bytes */

void sgClutManageReset(void);
void sgTexManageSetClutBuffer(unsigned int start, unsigned int b_size);

static _TextureBuffer vram_work;              /* Xbox 0xba6b18 */
static int tex_check;                         /* Xbox 0xbac4cc. Three functions of this file read it; nothing in the Xbox program sets it (nor in the PC's) */

/* ---- small steps on the lists; in the prototype each is one line of its caller, probably a macro. ---- */
static __inline _Texture *TextureAlloc(void)
{
    _Texture *t = vram_work.texture_free;
    if (t) vram_work.texture_free = t->next;
    if (tex_check) t->check = 1;
    return t;
}

static __inline void TextureFree(_Texture *t) { t->next = vram_work.texture_free; vram_work.texture_free = t; }
static __inline void TextureRemove(_Texture *t) { t->prev->next = t->next; t->next->prev = t->prev; }
static __inline void TextureAddLast(_Texture *head, _Texture *t) { t->next = head; t->prev = head->prev; head->prev->next = t; head->prev = t; }
static __inline void TextureAddFirst(_Texture *head, _Texture *t) { t->prev = head; t->next = head->next; head->next->prev = t; head->next = t; }
static __inline void ClutAddFirst(_Clut *head, _Clut *c) { c->prev = head; c->next = head->next; head->next->prev = c; head->next = c; }

/* An entry becomes free memory and goes to the end of the list. A function of its own in the Xbox program; sgTexManageAllocate calls it at two
   places (0x31e46, 0x31e5c: one call in the text, the compiler wrote the function's end twice). The PC program has the same steps inside that
   function. The name is ours.
   MATCH: `__declspec(noinline)`. Certain: the Xbox program calls it, and this compiler, left alone, puts a static function with one user into
   that user (sgTexManageAllocate then has 298 bytes, the Xbox's 264). Most likely the developers' file had a second user that the linker
   dropped. The prototype has one: its TextureFlush does the same three steps on one line (254); neither TextureFlush nor its caller
   sgTexManageInvalidVRam is in the Xbox program (every function of the program in this file's range is written here). With TextureFlush
   written after the prototype and a caller for it that is not static, the bytes come out without `noinline` (tried, not kept: both would
   be functions the Xbox program does not have, and the caller's second half needs the prototype's functions for color tables, which the
   program lacks as well).
   These do not give the bytes: a second static caller that nobody calls, the function defined behind its user, the function without
   `static`. */
static __declspec(noinline) void TextureBecomeDummy(_Texture *texture);

// XBOX 0x00031c10
static void TextureBecomeDummy(_Texture *texture)
{
    TextureRemove(texture);
    TextureAddLast(&vram_work.texture_head, texture);
    texture->addr = (void *)1;
}

/* an entry for free memory */
// XBOX 0x00031c50 PC 0x0042ae40
static void TextureMakeDummy(int bp, int size)
{
    _Texture *texture = TextureAlloc();
    _Texture *head = &vram_work.texture_head;
    sgTexture *tpage;

    if (texture) {
        tpage = &texture->tex_page;
        tpage->base = bp;
        tpage->buffer_size = size;
        texture->addr = (void *)1;
        TextureAddLast(head, texture);
    }
}

/* forgets all pictures: all memory is free, and one entry with address 0 ends the list */
// XBOX 0x00031cb0 PC 0x0042aea0
void sgTexManageTextureReset(void)
{
    _Texture *texture;
    _Texture *head = &vram_work.texture_head;
    _Texture *next;

    texture = head->next;
    while (texture != head) {
        next = texture->next;
        texture->check = 0;
        TextureRemove(texture);
        TextureFree(texture);
        texture = next;
    }
    texture = TextureAlloc();
    if (texture) {
        texture->addr = 0;
        TextureAddLast(head, texture);
        TextureMakeDummy(vram_work.texture_base, vram_work.texture_buffer_size);
    }
}

/* Finds room for a new picture: takes entries from the end of the list, free ones and pictures alike, until those side by side are large
   enough. Gives the first block, or -1. */
// XBOX 0x00031d60 PC 0x0042af50
int sgTexManageAllocate(int alloc_size)
{
    _Texture *texture;
    int bp_start = 0x100000;
    int bp_end = 0;
    int flag = 0;
    int size = alloc_size;
    sgTexture *tpage;

    if (alloc_size == 0) return -1;
    if (alloc_size > vram_work.texture_buffer_size) {
        printf("sgTexManageAllocate: no enough vram buffer\n");
        return -1;
    }
    for (texture = vram_work.texture_head.prev; texture != &vram_work.texture_head; texture = texture->prev) {
        if (texture->addr == 0) continue;
        if (texture->tex_page.buffer_size == 0) continue;
        tpage = &texture->tex_page;
        if (flag && tpage->base != bp_end && tpage->base + tpage->buffer_size != bp_start) continue;
        if (tpage->buffer_size > size) {
            if (tpage->base < bp_start) {
                bp_start = tpage->base + tpage->buffer_size - size;
            } else {
                tpage->base += size;
            }
            tpage->buffer_size -= size;
            size = 0;
            TextureBecomeDummy(texture);
        } else {
            if (tpage->base < bp_start) bp_start = tpage->base;
            if (tpage->base + tpage->buffer_size > bp_end) bp_end = tpage->base + tpage->buffer_size;
            size -= tpage->buffer_size;
            flag = 1;
            texture->check = 0;
            TextureRemove(texture);
            TextureFree(texture);
            texture = &vram_work.texture_head;
        }
        if (size == 0) return bp_start;
    }
    TextureMakeDummy(bp_start, alloc_size - size);
    return -1;
}

/* a new entry, and the picture is sent to video memory (here a packet is made that nobody reads); 0: no room */
// XBOX 0x00031e70 PC 0x0042b080
void *sgTextureManageEntry(void *tex_addr, int psm, int w, int h, int data_psm)
{
    int bp;
    _Texture *head = &vram_work.texture_head;
    _Texture *texture;
    sgTexture *tpage;

    texture = TextureAlloc();
    if (texture == 0) {
        printf("sgTextureManage work over\n");
        return 0;
    }
    texture->addr = tex_addr;
    tpage = &texture->tex_page;
    sgTextureConstruct(tpage, 0, psm, w, h);
    tpage->data_psm = data_psm;
    bp = sgTexManageAllocate(tpage->buffer_size);
    if (bp < 0) {
        printf("sgTextureManage texture allocate error\n");
        TextureFree(texture);
        return 0;
    }
    tpage->base = bp;
    if (((unsigned int)tex_addr & 0x80000000) == 0) sgTextureLoadImageVif1(tpage, 0, 0, w, h, tex_addr);
    TextureAddFirst(head, texture);
    return texture;
}

/* the entry of a picture, 0 if it has none; one that is not among the first four moves to the front */
// XBOX 0x00031f50 PC 0x0042b160
void *sgTextureManageSearch(void *tex_addr)
{
    int i;
    _Texture *texture_head = &vram_work.texture_head;
    _Texture *texture;

    if (tex_addr == 0) return 0;
    for (i = 0, texture = texture_head->next; texture->addr != 0; i++, texture = texture->next) {
        if (texture->addr == tex_addr) {
            if (i > 3) {
                TextureRemove(texture);
                TextureAddFirst(texture_head, texture);
            }
            return texture;
        }
    }
    return 0;
}

/* Forgets all color tables: the memory set aside for them is cut into pieces of four blocks, one entry each, as far as the entries reach.
   The developers' name (prototype); the PC program does not have it. Nothing reads these entries. */
// XBOX 0x00031fc0
void sgClutManageReset(void)
{
    int i;
    _Clut *clut;
    _Clut *head = &vram_work.clut_head;
    int bp = vram_work.clut_base;
    int rest = vram_work.clut_buffer_size;

    head->prev = head;
    head->next = head;
    for (i = 0; rest > 4 && i < 1000; i++) {
        clut = &vram_work.cluts[i];
        clut->bp = bp;
        clut->addr = 0;
        clut->size = 1;
        ClutAddFirst(head, clut);
        bp += 4;
        rest -= 4;
    }
}

// XBOX 0x000320a0 PC 0x0042b220
void sgTexManageInit(void)
{
    int i;
    _TextureBuffer *work = &vram_work;
    _Texture *texture;
    _Clut *clut;

    memset(work, 0, sizeof(*work));
    work->texture_head.prev = &work->texture_head;
    work->texture_head.next = &work->texture_head;
    texture = work->textures;
    work->texture_free = texture;
    for (i = 0; i < 79; i++) {
        texture->next = texture + 1;
        texture++;
    }
    texture->next = 0;
    work->clut_head.prev = &work->clut_head;
    work->clut_head.next = &work->clut_head;
    clut = work->cluts;
    work->clut_free = clut;
    for (i = 0; i < 999; i++) {
        clut->next = clut + 1;
        clut++;
    }
    clut->next = 0;
    sgTexManageSetTextureBuffer(0x2000, 0x1800);        /* from 2 MB on, 1.5 MB */
    sgTexManageSetClutBuffer(0x3800, 0x700);            /* behind it, 448 KB */
}

void sgTexManageSetTextureBuffer(unsigned int start, unsigned int b_size)
{
    vram_work.texture_base = start;
    vram_work.texture_buffer_size = b_size;
    sgTexManageTextureReset();
}

/* the developers' name (prototype); inside sgTexManageInit in the Xbox program, not in the PC's */
void sgTexManageSetClutBuffer(unsigned int start, unsigned int b_size)
{
    vram_work.clut_base = start;
    vram_work.clut_buffer_size = b_size;
    sgClutManageReset();
}

// XBOX 0x00032040 PC 0x0042b1d0
void sgTexManageSync(void) { sgTextureLoadImageVif1Wait(); }

/* empties both lists; the PC's is empty */
// XBOX 0x00032050
void sgTexManageReset(void)
{
    sgTexManageTextureReset();
    sgClutManageReset();
}

// XBOX 0x00032060 PC 0x0042b1e0
void *sgTexManageTextureCreate(void *rawdata, int pixel_depth, int w, int h)
{
    return sgTextureManageEntry(rawdata, pixel_depth, w, h, pixel_depth);
}

// XBOX 0x00032080 PC 0x0042b200
void *sgTexManageTextureCreateVaryPSM(void *rawdata, int pixel_depth, int w, int h, int data_psm)
{
    return sgTextureManageEntry(rawdata, pixel_depth, w, h, data_psm);
}

// XBOX 0x00032090 PC 0x0042b210
sgTexture *sgTexManageTexture(void *texture_id)
{
    _Texture *texture = texture_id;
    if (texture == 0) return 0;
    return &texture->tex_page;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
