/* sh4/game/enemy/en_packet.c: what the enemies' effects are drawn with: the camera's matrices, points brought onto the screen, and the packet for the
   PS2's graphics chip. Of the packet only the beginning is still built (EnemyDrawPre), and nobody draws it: sgDmaSend is empty. The effects take
   the points from the ...Spk... and ...RotTransPersAndClip... functions and give them to pcPrimPoint and its brothers (sf_2d.h).
   Points on the screen are counted as in the chip's field of 4096 x 4096, whose middle, 2048, 2048, is the middle of the screen; SCR_X and SCR_Y
   (sys_env.h) make places in the picture out of them. */
#include "enemy.h"
#include "sg_utility.h"
#include "sg_dma.h"
#include "sg_packet.h"                      /* GS_...: the registers of the graphics chip */
#include "sg_terender.h"                    /* kt_scene_global_work: the fog */
#include "en_texture.h"
#include "sys_env.h"

typedef struct EnemyPacketChain {           /* a piece of packet to be sent */
    void *packet;                           /* 0 */
    struct EnemyPacketChain *next;          /* 4 */
} EnemyPacketChain;
typedef enum {                              /* how it is mixed with the picture: as usual, taken off it, or as usual, but after the others */
    ENEMY_PACKET_CHAIN_LINE_HALFTRANS, ENEMY_PACKET_CHAIN_LINE_HALFTRANS_SUB, ENEMY_PACKET_CHAIN_LINE_HALFTRANS2, ENEMY_PACKET_CHAIN_LINE_MAX
} EnemyPacketChainLine;
typedef struct {                            /* a texture that this frame needs */
    EnemyTexIdentity id;                    /* 0 */
    u32 *ptex0;                             /* 4 gets its number for the graphics chip; may be 0 */
} EnemyTextureUse;
typedef struct {
    sgSpkWork pk_work;                      /* 00 */
    char bb_work[2][20];                    /* 20 sfBillboardWork on the PS2; not used */
    void *packet;                           /* 48 the packet's memory; it starts at the next multiple of 64 */
    EnemyPacketChain *chain_top[ENEMY_PACKET_CHAIN_LINE_MAX];       /* 4c */
    sfAllocateList2 texture_list;           /* 58 EnemyTextureUse; nothing is put in */
} EnemyPacketWork;

typedef struct {
    sgMat4 world_screen;                    /* 00 nobody reads it here: the camera is asked again for each point */
    sgMat4 view_screen;                     /* 40 */
    sgVec4 camera_pos;                      /* 80 */
    sgVec4 camera_rotate;                   /* 90 how far the picture is tilted, as a turn about z */
    float clip[4][2];                       /* a0 on the screen: each |(v[i] + first four[i]) * last four[i]| <= 1; but see check_clip */
    sgVec4 tmp;                             /* c0 a point, while the ...MakeData... functions work on it */
    float foga;                             /* d0 fog = foga + fogb * q */
    float fogb;                             /* d4 */
    u32 base_x;                             /* d8 the screen's left upper corner in the graphics chip's 4096 x 4096; nobody reads it */
    u32 base_y;                             /* dc */
    u32 clip_flag;                          /* e0 0: one of the points was on the screen */
    float w;                                /* e4 set to 0; nobody reads it */
    float camera_roll;                      /* e8 the same tilt in radians */
} EnemyDrawEnv;                             /* 0xec bytes */

/* nobody uses it, in the prototype either: EnemyDrawEnvStore writes such numbers into EnemyDrawEnv.clip itself */
static float draw_clip_data[4][2] = { { 0.0f, 0.0f }, { 0.0f, 1.0f }, { 4095.0f, 4095.0f }, { 65535.0f, 65535.0f } };
static EnemyPacketWork enemy_packet_work;   /* 0xbe74e8 */
static EnemyDrawEnv enemy_draw_env_store;   /* 0xbe7550 */
static EnemyDrawEnv *enemy_draw_env;        /* 0xbe763c */

void EnemyPacketWorkInit(void) {}

// XBOX 0x0006bf50 PC 0x00468050
void EnemyPacketWorkAllDestruct(void)
{
    sfAllocateList2AllDestruct(&enemy_packet_work.texture_list);
}

/* one register of the graphics chip and its value */
#define SPK_ADD_AD(pkw, reg, val) { u64 *pos = (pkw)->pos; pos[0] = (val); pos[1] = (reg); (pkw)->pos = pos + 2; }

/* Before the enemies are drawn. Makes a packet that empties the chip's texture cache (GS_TEXFLUSH) and has colors above 255 stay at 255
   (GS_COLCLAMP). */
// XBOX 0x0006cf20 PC 0x00468cd0
void EnemyDrawPre(void)
{
    sgSpkWork *p_pk_work;
    sgSot *p_ot_work;
    u64 *pgiftag;
    int i;

    if (!EnemyManageInMainStep()) return;
    p_pk_work = EnemyPacketWorkAddress();
    p_ot_work = sfOtSotWork();
    EnemyTexReset();
    sfAllocateList2AllDestruct(&enemy_packet_work.texture_list);
    pgiftag = sgSpkOpenDGiftag(p_pk_work, 0x1000000000008000, 0xe);         /* a tag for registers as value and number (0xe) */
    SPK_ADD_AD(p_pk_work, GS_TEXFLUSH, 0);
    SPK_ADD_AD(p_pk_work, GS_COLCLAMP, 1);
    sgSpkCloseGiftag(p_pk_work);
    sgSotSetGiftag(p_ot_work, pgiftag, 0x80ffffff, ((u16 *)pgiftag)[1]);
    EnemyPacketWorkFix();
    for (i = 0; i < ENEMY_PACKET_CHAIN_LINE_MAX; i++) enemy_packet_work.chain_top[i] = 0;
}

/* After the enemies: was to send the pieces of packet that they have entered. Nobody enters a texture or a piece any more, so both loops find
   nothing, f stays 0 and no packet is made. The registers' values are 64 bits wide on the PS2, but only 32 here, so the packet would be garbage. */
// XBOX 0x0006bf60 PC 0x00468060
void EnemyDrawPost(void)
{
    EnemyTextureUse *pt;
    void *adr;
    void *tadr;
    u32 *pcur;
    u32 *pcur2;
    EnemyPacketChain *pc;
    int i;
    int f;

    if (!EnemyManageInMainStep() || EnemyManageInPause() == EN_PAUSE_NOW) return;

    pt = sfAllocateList2Top(&enemy_packet_work.texture_list);
    while (pt) {
        EnemyTexLoad(pt->id);
        if (pt->ptex0) *pt->ptex0 = EnemyTexTEX0(pt->id);
        pt = sfAllocateList2Next(&enemy_packet_work.texture_list, pt);
    }

    /* for each way of mixing: the registers, then all its pieces */
    adr = sfOtPacketBufferGet();
    tadr = (void *)(((u32)adr + 63) & ~63);
    pcur = tadr;
    f = 0;
    for (i = 0; i < ENEMY_PACKET_CHAIN_LINE_MAX; i++) {
        pc = enemy_packet_work.chain_top[i];
        if (pc) {
            switch (i) {
            case ENEMY_PACKET_CHAIN_LINE_HALFTRANS:
            case ENEMY_PACKET_CHAIN_LINE_HALFTRANS2:
                pcur[0] = 0x10000003;       /* DMA tag: 3 words of 16 bytes follow */
                pcur[1] = 0;
                pcur[2] = 0;
                pcur[3] = 0x50000003;       /* VIF command DIRECT: these 3 go to the graphics chip */
                pcur2 = pcur + 4;
                pcur2[0] = 2;               /* GIF tag: two registers, each as value and number (0xe) */
                pcur2[1] = 0xe;
                pcur2[2] = ALPHA_MIX;
                pcur2[3] = GS_ALPHA_1;
                pcur2[4] = TEST_NEAR_RGB;
                pcur2[5] = GS_TEST_1;
                pcur += 16;
                break;
            case ENEMY_PACKET_CHAIN_LINE_HALFTRANS_SUB:
                pcur[0] = 0x10000003;
                pcur[1] = 0;
                pcur[2] = 0;
                pcur[3] = 0x50000003;
                pcur2 = pcur + 4;
                pcur2[0] = 2;
                pcur2[1] = 0xe;
                pcur2[2] = ALPHA_SUB;
                pcur2[3] = GS_ALPHA_1;
                pcur2[4] = TEST_NEAR_RGB;
                pcur2[5] = GS_TEST_1;
                pcur += 16;
                break;
            }
            do {
                pcur[0] = 0x50000000;       /* DMA tag: the piece at this address, then on here */
                pcur[1] = (u32)pc->packet & 0xfffffff;
                pcur[2] = 0;
                pcur[3] = 0;
                pcur += 4;
                pc = pc->next;
                f++;
            } while (pc);
        }
    }

    /* the end, and the piece that has all this drawn */
    if (f) {
        pcur[0] = 0x70000000;               /* DMA tag: the end */
        pcur[1] = 0;
        pcur[2] = 0;
        pcur[3] = 0;
        pcur += 4;
        pcur[0] = 0x20000004;               /* DMA tag: 4 words follow, then on at tadr */
        pcur[1] = (u32)tadr & 0xfffffff;
        pcur[2] = 0x11000000;               /* VIF commands FLUSH: wait until all that was sent before is through, and DIRECT */
        pcur[3] = 0x50000004;
        pcur2 = pcur + 4;
        pcur2[0] = 3;
        pcur2[1] = 0xe;
        pcur2[2] = 0;
        pcur2[3] = GS_TEXFLUSH;
        pcur2[4] = 1;
        pcur2[5] = GS_COLCLAMP;
        pcur2[6] = 0x60;
        pcur2[7] = GS_TEX1_1;
        sfOtPacketBufferFix(((u32)pcur - (u32)adr + 80) & 0xfffffff);
        EnemyTexWait();
        sgDmaDrawPathWait();
        sgDmaSend(SG_DMA_VIF1, pcur);
    } else {
        sfOtPacketBufferFix(0);
    }
}

/* these three: a packet of one's own: Address begins it, then Fix (it stays) or Discard */
sgSpkWork *EnemyPacketWorkAddress(void)
{
    enemy_packet_work.packet = sfOtPacketBufferGet();
    sgSpkConstruct(&enemy_packet_work.pk_work, (void *)(((u32)enemy_packet_work.packet + 63) & ~63), 0);
    return &enemy_packet_work.pk_work;
}

void EnemyPacketWorkFix(void)
{
    sfOtPacketBufferFix(((u32)enemy_packet_work.pk_work.pos - (u32)enemy_packet_work.packet) & 0xfffffff);
}

// XBOX 0x0006c150 PC 0x00468250
void EnemyPacketWorkDiscard(void) { sfOtPacketBufferFix(0); }

/* takes the camera as it is now */
// XBOX 0x0006c160 PC 0x00468260
void EnemyDrawEnvStore(void)
{
    EnemyDrawEnv *pede = &enemy_draw_env_store;
    int w;
    int h;
    sgMat4 mat;

    enemy_draw_env = pede;
    sfCameraGetWorldScreenMatrix(pede->world_screen);
    sfCameraGetViewScreenMatrix(pede->view_screen);
    sfCameraGetPos(pede->camera_pos);

    w = sfSysEnvDrawBufferWidth();
    h = sfSysEnvDrawBufferHeight();
    pede->base_x = 2048 - w / 2;
    pede->base_y = 2048 - h / 2;
    pede->clip[0][0] = -2048.0f;
    pede->clip[0][1] = -2048.0f;
    pede->clip[1][0] = 0.0f;
    pede->clip[1][1] = 0.0f;
    pede->clip[2][0] = 1.0f / itof(w / 2);
    pede->clip[2][1] = 1.0f / itof(h / 2);
    pede->clip[3][0] = 0.0f;
    pede->clip[3][1] = 0.0f;

    pede->foga = kt_scene_global_work.current.fog_a;
    pede->fogb = kt_scene_global_work.current.fog_b;

    sfCameraGetWorldViewMatrix(mat);
    pede->camera_roll = -sgMathAtan2F(mat[1][0], mat[1][1]);
    sgQuatFromAxisAngle(pede->camera_rotate, sg_vector_unit_z, pede->camera_roll);
}

/* Copies what was stored to base_addr (EnemySystemPrepare: into the working space); from now on that copy counts. */
// XBOX 0x0006c2c0 PC 0x00468390
void EnemyDrawEnvSet(void *base_addr)
{
    enemy_draw_env = base_addr;
    *enemy_draw_env = enemy_draw_env_store;
}

// XBOX 0x0006c2e0 PC 0x004683b0
u32 EnemyDrawEnvSize(void) { return sizeof(EnemyDrawEnv); }
// XBOX 0x0006c2f0 PC 0x004683c0
float *EnemyCameraPos(void) { return enemy_draw_env->camera_pos; }
// XBOX 0x0006c300 PC 0x004683d0
float *EnemyCameraRot(void) { return enemy_draw_env->camera_rotate; }

/* how much of a point is left in the fog, 0 (nothing) to 255; q: 1 / its depth */
// XBOX 0x0006c310 PC 0x004683e0
int EnemyCalcFog(float q)
{
    int fog = ftoi((q * enemy_draw_env->fogb + enemy_draw_env->foga) * 255.0f);
    if (fog < 0) return 0;
    if (fog > 255) return 255;
    return fog;
}

/* begins to watch whether any point is on the screen; EnemyPacketClipCheck: 1: none was */
// XBOX 0x0006c360 PC 0x00468430
void EnemyPacketClipReset(void)
{
    enemy_draw_env->clip_flag = 0xffffffff;
    enemy_draw_env->w = 0.0f;
}

/* notes it if this point, in the field of 4096 x 4096, lies on the screen.
   BUG (original): the comparison stands inside the absolute value, so a point counts as outside only beyond the right or the lower edge
   (above 1), not beyond the left or the upper one (below -1). The PC version has the bracket in the right place. What is drawn does not change by it.
   But an enemy that stands wholly beyond the left or upper edge counts as on the screen (EnemyCheckCharaClip), and many steps ask for that: whether
   KILLER may shoot, whether TWINS has found the player. A player will hardly take it for a fault. */
// XBOX 0x0006c380 PC 0x00468450
static void check_clip(float *vertex)
{
    EnemyDrawEnv *pede = enemy_draw_env;
    int f = 0;

    if (pede->clip_flag) {
        sgVec4 v;
        int i;

        sgVectorCopy(v, vertex);
        for (i = 0; i < 4; i++) {
            v[i] += pede->clip[0][i];       /* i runs over two lines of the table: [0] and [1] are added, [2] and [3] multiplied with */
            v[i] *= pede->clip[2][i];
            if (sgMathAbsF(v[i] > 1.0f)) f = 1;
        }
        if (!f) pede->clip_flag = 0;
    }
}

/* dst: the point on the screen (2048, 2048 is the middle) with its depth in dst[3]. 1: it is behind the camera or too far outside */
// XBOX 0x0006c4f0 PC 0x00468560
int EnemyPacketRotTransPersAndClip(float *dst, float *vertex)
{
    sgMat4 world_screen;
    float x;
    float y;
    float z;
    float w;

    sfCameraGetWorldScreenMatrix(world_screen);
    sgMatrixRotTransPers(dst, world_screen, vertex);
    x = dst[0];
    y = dst[1];
    z = dst[2];
    w = dst[3];
    if (x < 0.0f || x > 4095.0f || y < 0.0f || y > 4095.0f || z < 0.0f || w <= 0.0f) return 1;
    check_clip(dst);
    return 0;
}

/* A board that faces the camera; w and h: half its size. dst: 0 its middle, 1 to 4 the corners, left upper, right upper, right lower, left lower;
   their [3] is 1 / depth. Returns 1 if the middle cannot be drawn. */
// XBOX 0x0006c570 PC 0x00468610
int EnemyPacketRotTransPersAndClipBillboard(float (*dst)[4], float *vertex, float w, float h)
{
    EnemyDrawEnv *pede;
    float *vtx;
    float *tvtx;
    float q;
    float qx;
    float qy;
    float *vec;
    float tx;
    float ty;

    if (EnemyPacketRotTransPersAndClip(dst[0], vertex)) return 1;
    pede = enemy_draw_env;
    vtx = dst[0];
    tvtx = vtx + 4;
    q = 1.0f / vtx[3];
    qx = pede->view_screen[0][0] * q * w;
    qy = pede->view_screen[1][1] * q * h;

    if (sgMathAbsF(pede->camera_roll) < 1.0f / 65536.0f) {
        tvtx[0] = vtx[0] - qx;
        tvtx[1] = vtx[1] - qy;
        tvtx[2] = vtx[2];
        tvtx[3] = q;
        check_clip(tvtx);
        sgVectorCopy(tvtx + 4, tvtx);
        tvtx += 4;
        tvtx[0] = vtx[0] + qx;              /* right upper */
        check_clip(tvtx);
        sgVectorCopy(tvtx + 4, tvtx);
        tvtx += 4;
        tvtx[1] = vtx[1] + qy;              /* right lower */
        check_clip(tvtx);
        sgVectorCopy(tvtx + 4, tvtx);
        tvtx += 4;
        tvtx[0] = vtx[0] - qx;              /* left lower */
        check_clip(tvtx);
    } else {                                /* the camera is tilted: so is the board. vec: the way from the middle to a corner */
        vec = vtx + 16;                     /* in the place of the last corner, which is not needed yet */
        sgVectorClear(vec);
        vec[0] = qx;
        vec[1] = qy;
        sgQuatMulVector(vec, pede->camera_rotate, vec);
        tx = vec[0];
        ty = vec[1];
        tvtx[0] = vtx[0] - tx;              /* left upper */
        tvtx[1] = vtx[1] - ty;
        tvtx[2] = vtx[2];
        tvtx[3] = q;
        check_clip(tvtx);
        sgVectorCopy(tvtx + 4, tvtx);
        tvtx += 4;
        sgVectorClear(vec);                 /* right upper: opposite the left lower one */
        vec[0] = -qx;
        vec[1] = qy;
        sgQuatMulVector(vec, pede->camera_rotate, vec);
        tvtx[0] = vtx[0] - vec[0];
        tvtx[1] = vtx[1] - vec[1];
        check_clip(tvtx);
        sgVectorCopy(tvtx + 4, tvtx);
        tvtx += 4;
        tvtx[0] = vtx[0] + tx;              /* right lower */
        tvtx[1] = vtx[1] + ty;
        check_clip(tvtx);
        tx = vec[0];
        ty = vec[1];
        sgVectorCopy(tvtx + 4, tvtx);
        tvtx += 4;
        tvtx[0] = vtx[0] + tx;              /* left lower */
        tvtx[1] = vtx[1] + ty;
        check_clip(tvtx);
    }
    return 0;
}

/* The same for a line that is level on the screen (turned if the camera is tilted), w to each side. dst: 0 its middle, 1 the left end, 2 the right
   one. */
// XBOX 0x0006c840 PC 0x00468850
int EnemyPacketRotTransPersAndClipHorizontalLine(float (*dst)[4], float *vertex, float w)
{
    EnemyDrawEnv *pede;
    float *vtx;
    float *tvtx;
    float q;
    float qx;
    float *vec;
    float tx;
    float ty;

    if (EnemyPacketRotTransPersAndClip(dst[0], vertex)) return 1;
    pede = enemy_draw_env;
    vtx = dst[0];
    tvtx = vtx + 4;
    q = 1.0f / vtx[3];
    qx = pede->view_screen[0][0] * q * w;

    if (sgMathAbsF(pede->camera_roll) < 1.0f / 65536.0f) {
        tvtx[0] = vtx[0] - qx;
        tvtx[1] = vtx[1];
        tvtx[2] = vtx[2];
        tvtx[3] = q;
        check_clip(tvtx);
        sgVectorCopy(tvtx + 4, tvtx);
        tvtx += 4;
        tvtx[0] = vtx[0] + qx;
        check_clip(tvtx);
    } else {
        vec = vtx + 8;
        sgVectorClear(vec);
        vec[0] = qx;
        sgQuatMulVector(vec, pede->camera_rotate, vec);
        tx = vec[0];
        ty = vec[1];
        tvtx[0] = vtx[0] - tx;
        tvtx[1] = vtx[1] - ty;
        tvtx[2] = vtx[2];
        tvtx[3] = q;
        check_clip(tvtx);
        sgVectorCopy(tvtx + 4, tvtx);
        tvtx += 4;
        sgVectorClear(vec);
        vec[0] = -qx;
        sgQuatMulVector(vec, pede->camera_rotate, vec);
        tvtx[0] = vtx[0] - vec[0];
        tvtx[1] = vtx[1] - vec[1];
        check_clip(tvtx);
    }
    return 0;
}

/* These four make one point with texture and give it back in `out` (the PS2 put it into the packet). They return 1 if it cannot be drawn.
   num: which corner of the texture part ptex: 0 to 3, around it from the left upper one, before EnemyTexParameter.rotate turns that; s, t: a place in
   it, 0 to 1. */
// XBOX 0x0006ca10 PC 0x004689c0
int EnemyPacketSpkSetData(float *vertex, u32 color, EnemyTexParameter *ptex, int num, pcVertex *out)
{
    sgVec4 vtx;
    float s;
    float t;
    float q;

    if (EnemyPacketRotTransPersAndClip(vtx, vertex)) return 1;
    vtx[0] = SCR_X(vtx[0]);
    vtx[1] = SCR_Y(vtx[1]);
    q = 1.0f / vtx[3];
    EnemyTexST(ptex, num, q, &s, &t);
    out->col = color;
    out->u = s;
    out->v = t;
    sgVectorCopyInline(&out->x, vtx);
    return 0;
}

// XBOX 0x0006cb70 PC 0x00468a90
int EnemyPacketSpkSetDataByST(float *vertex, u32 color, EnemyTexParameter *ptex, float s, float t, pcVertex *out)
{
    sgVec4 vtx;
    float q;

    if (EnemyPacketRotTransPersAndClip(vtx, vertex)) return 1;
    vtx[0] = SCR_X(vtx[0]);
    vtx[1] = SCR_Y(vtx[1]);
    q = 1.0f / vtx[3];
    EnemyTexSTMiddle(ptex, &s, &t, q);
    out->x = vtx[0];
    out->y = vtx[1];
    out->z = vtx[2];
    out->w = vtx[3];
    out->col = color;
    out->u = s;
    out->v = t;
    return 0;
}

/* The next two do not look at EnemyTexParameter.rotate, and `out` stays in the field of 4096 x 4096. This one also adds the point to those that
   pcPrimDraw will draw. pkw is not used. */
// XBOX 0x0006ccd0 PC 0x00468b60
int EnemyPacketSpkMakeDataByST(sgSpkWork *pkw, float *vertex, u32 color, EnemyTexParameter *ptex, float s, float t, EnemyPacketPoint *out)
{
    float *vtx = enemy_draw_env->tmp;
    float x;
    float y;

    if (EnemyPacketRotTransPersAndClip(vtx, vertex)) return 1;
    out->u = ptex->st[0].S + (ptex->st[1].S - ptex->st[0].S) * s;
    out->v = ptex->st[0].T + (ptex->st[1].T - ptex->st[0].T) * t;
    out->col = color;
    out->x = vtx[0];
    out->y = vtx[1];
    out->z = vtx[2];
    out->w = vtx[3];
    x = SCR_X(out->x);
    y = SCR_Y(out->y);
    pcPrimPoint(x, y, out->z, out->u, out->v, out->col);
    return 0;
}

// XBOX 0x0006ce20 PC 0x00468c40
int EnemyPacketSpkMakeDataOnlyByST(EnemyPacketPoint *out, float *vertex, u32 color, EnemyTexParameter *ptex, float s, float t)
{
    float *vtx = enemy_draw_env->tmp;

    if (EnemyPacketRotTransPersAndClip(vtx, vertex)) return 1;
    out->u = ptex->st[0].S + (ptex->st[1].S - ptex->st[0].S) * s;
    out->v = ptex->st[0].T + (ptex->st[1].T - ptex->st[0].T) * t;
    out->col = color;
    out->x = vtx[0];
    out->y = vtx[1];
    out->z = vtx[2];
    out->w = vtx[3];
    return 0;
}

// XBOX 0x0006cf00 PC 0x00468cb0
int EnemyPacketClipCheck(void) { return enemy_draw_env->clip_flag != 0; }
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
