/* sh4/game/enemy/texture: the textures of the enemies' effects. Each has a number (EnemyTexIdentity in enemy.h) and a small file here that
   says which picture it is and which part of it to use; en_texture.c holds them together.
   Structure and field names are the developers' (from the prototype's debug data) unless docs/our-names.tsv lists them; offsets are the PC's. */
#ifndef EN_TEXTURE_H
#define EN_TEXTURE_H
#include "enemy.h"              /* EnemyTexParameter */
#include "sg_texture.h"
#include "sys_storage_files.h"                  /* FILE_x: the numbers of the data files */

/* EnemyTexParameter.rotate: bits 0 and 1 */
typedef enum { EN_TEX_ROT_NORMAL, EN_TEX_ROT_LEFT90, EN_TEX_ROT_REVERSE, EN_TEX_ROT_RIGHT90 } EnemyTexRotate;
/* and bits 2 and 3, which nobody uses */
typedef enum { EN_TEX_REV_NONE, EN_TEX_REV_HORIZONTAL, EN_TEX_REV_VERTICAL, EN_TEX_REV_BOTH } EnemyTexReverse;
typedef struct { u16 u, v, w, h; } EnemyTexRectangle;                       /* a part of a picture, in pixels */

/* ---------------------------------------------------------------- en_texture.c */
void EnemyTexConstructAll(void);
void EnemyTexDestructAll(void);
void EnemyTexReset(void);
void *EnemyTexDataAddress(int dataid, int index);                           /* picture `index` of file dataid; 0: the file is not there */
void *EnemyTexClutDataAddress(int dataid, int index);                       /* its table of colors; on the PC the Direct3D texture made with it */
void EnemyTexLoad(EnemyTexIdentity id);
void EnemyTexWait(void);
u32 EnemyTexTEX0(EnemyTexIdentity id);                                      /* the PS2's TEX0 register; always 0 on the PC */
float EnemyTexWidthFr(EnemyTexIdentity id);                                 /* 1 / its width in pixels */
void EnemyTexParameterConstruct(EnemyTexParameter *tex, EnemyTexIdentity id);       /* the whole picture */
void EnemyTexParameterRotate(EnemyTexParameter *tex, EnemyTexRotate rot);
void EnemyTexParameterSetSTAndRegionClampByUV(EnemyTexParameter *tex, int u0, int v0, int u1, int v1);
void EnemyTexParameterSetSTAndRegionClampByRect(EnemyTexParameter *tex, EnemyTexRectangle *rect);
/* s, t: where a corner lies in the texture. num 0 to 3: the corner, counted around from the left upper one; below 0: the middle. q is not used on
   the PC */
void EnemyTexST(EnemyTexParameter *tex, int num, float q, float *s, float *t);
void EnemyTexSTMiddle(EnemyTexParameter *tex, float *s, float *t, float q); /* s, t: 0 to 1 within the part; become where that lies */
/* Not in the PS2 prototype: the Direct3D texture that EnemyTexLoad has loaded. A picture with a table of colors comes from the second, colored
   already, and then the first gives 0 */
void *EnemyTexPcTexture(EnemyTexIdentity id);
void *EnemyTexPcClutTexture(EnemyTexIdentity id);                           /* 0: it has no table of colors */

/* ---------------------------------------------------------------- en_tex_made.c: a texture that the game draws itself */
typedef enum { EN_TEX_MADE_PAGE_EARTHWORM, EN_TEX_MADE_PAGE_MAX } EnemyTexMadePage;
void EnemyTexMadeConstruct(EnemyTexMadePage page, int w, int h, int psm);
void EnemyTexMadeDestruct(EnemyTexMadePage page);
void EnemyTexMadePrepare(EnemyTexMadePage page);                            /* from here on everything is drawn into it ... */
void EnemyTexMadeFinish(EnemyTexMadePage page);                             /* ... until here */
u32 EnemyTexMadeTEX0(EnemyTexMadePage page);
void *EnemyTexMadePcTexture(EnemyTexMadePage page);                         /* not in the PS2 prototype */

/* ---------------------------------------------------------------- the single textures. ...TexData gives the picture, ...ParameterSet chooses
   the part of it: `id` or `type` is its number */
#define BLOOD_POOL_TEX_FILE ARC(FILE_ENEMY_TEX, 2)
void *EnemyTexBloodPoolTexData(void);
void *EnemyTexBloodPoolClutData(void);
void *EnemyTexCellTexData(void);
void *EnemyTexCell2TexData(void);
void EnemyTexCellParameterSet(EnemyTexParameter *ptex, int id);
void *EnemyTexCoaltarTexData(void);
void EnemyTexCoaltarParameterSet(EnemyTexParameter *ptex, int type);
void *EnemyTexFireTexData(void);
void *EnemyTexFireLightTexData(void);
void *EnemyTexFlame1TexData(void);
void *EnemyTexFlame2TexData(void);
void *EnemyTexToachTexData(void);                                           /* the developers' spelling */
void EnemyTexFlame1ParameterSet(EnemyTexParameter *ptex, int id);
void EnemyTexFlame2ParameterSet(EnemyTexParameter *ptex, int id);
void EnemyTexFireSparkParameterSet(EnemyTexParameter *ptex, int id);
void EnemyTexToachParameterSet(EnemyTexParameter *ptex, int id);
void *EnemyTexGhostStainTexData(void);
void EnemyTexGhostStainParameterSet(EnemyTexParameter *ptex, int type);
int EnemyTexGhostStainGetWidth(int type);
int EnemyTexGhostStainGetHeight(int type);
void *EnemyTexMucusTexData(void);
void EnemyTexMucusParameterSet(EnemyTexParameter *ptex);
void *EnemyTexCrushHilTexData(void);
void EnemyTexCrushHilParameterSet(EnemyTexParameter *ptex, int type);
void *EnemyTexWallTexData(void);
void *EnemyTexWallClutData(void);
void EnemyTexWallParameterSet(EnemyTexParameter *ptex);

/* ---------------------------------------------------------------- en_tex_earthworm.c */
void *EnemyTexEarthwormTexData(void);
void *EnemyTexEarthwormClutData(void);
void *EnemyTexEarthworm2TexData(void);
void *EnemyTexEarthworm2ClutData(void);
void *EnemyTexEarthworm3TexData(void);
void *EnemyTexEarthworm3ClutData(void);
void *EnemyTexEarthworm4TexData(void);
void *EnemyTexEarthworm4ClutData(void);
void EnemyTexEarthwormConstruct(void);
void EnemyTexEarthwormDestruct(void);
void EnemyTexEarthwormSetModelData(void *model);                            /* a worm's model: it then takes its skin from here */
void EnemyTexEarthwormReset(void);
void EnemyTexEarthwormMove(void);                                           /* once a frame */
void EnemyTexEarthwormLoad(void);                                           /* draws this frame's skin */
extern int earthworm_tex_constructed;                                       /* PC only, 1 from Construct to Destruct; for d3dReset */
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
