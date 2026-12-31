/* sh4/game/enemy/effect: the enemies' effects that are objects of their own: pools of blood, after-images, flames and torches, the threads and
   the stain of a ghost that comes out of a wall. What they are drawn with is in en_effect.c and en_packet.c (enemy.h).
   Structure and field names are the developers' (from the prototype's debug data) unless docs/our-names.tsv lists them; offsets are the Xbox's
   (tools/xbox/offsets.py checks them). */
#ifndef EN_HIT_EFFECT_H
#define EN_HIT_EFFECT_H
#include "enemy.h"
#include "en_ghost.h"           /* EnemyEffectSticky..., EnemyGhostStain... */

/* ---------------------------------------------------------------- en_effect_afterimage.c */
/* a picture of the enemy as he is now, that stays there and fades. Transparency 0: solid, 1: gone */
sfObj *EnemyEffectSetAfterimage(sfObj *obj, float *pos, float *rot, float transparency, float disappearance_time);
void EnemyEffectAfterimageConstruct(sfObj *obj);
void EnemyEffectAfterimageDestruct(sfObj *obj);
void EnemyEffectAfterimageHandle(sfObj *obj);
void EnemyEffectAfterimageDraw(sfObj *obj);
/* "active": one that moves: it does what o_obj did delay_time seconds ago. Its owner calls ...Update every frame and hands on every change of
   his animation. The functions do nothing if obj is 0 */
sfObj *EnemyEffectSetActiveAfterimage(sfObj *o_obj, float delay_time, float transparency);
void EnemyEffectActiveAfterimageUpdate(sfObj *obj, float transparency);
void EnemyEffectActiveAfterimageAnimeSet(sfObj *obj, int anime);
void EnemyEffectActiveAfterimageAnimeSetForce(sfObj *obj, int anime);
void EnemyEffectActiveAfterimageAnimeSetInter(sfObj *obj, int anime, float time);
void EnemyEffectActiveAfterimageAnimeSetSpeed(sfObj *obj, float speed);
void EnemyEffectActiveAfterimageAnimeSetFrame(sfObj *obj, int frame);
void EnemyEffectActiveAfterimageAnimeSkip(sfObj *obj, float time);
void EnemyEffectActiveAfterimageAnimeStop(sfObj *obj);
void EnemyEffectActiveAfterimageAnimeRestart(sfObj *obj);
void EnemyEffectActiveAfterimageAnimeVoid(sfObj *obj);

/* ---------------------------------------------------------------- en_effect_bloodpool.c. size: from the middle to the edge */
sfObj *EnemyEffectSetBloodPool_Demo(float *pos, float size);
sfObj *EnemyEffectSetBloodPool(float *pos, float size);                     /* grows; is still there when Henry comes back */
sfObj *EnemyEffectSetBloodPoolFast(float *pos, float size);                 /* has its full size at once */
sfObj *EnemyEffectSetBloodPoolDummy(float *pos, float size);                /* cannot be seen */
void EnemyEffectBloodPoolConstruct(sfObj *obj);
void EnemyEffectBloodPoolDestruct(sfObj *obj);
void EnemyEffectBloodPoolHandle(sfObj *obj);
void EnemyEffectBloodPoolDraw(sfObj *obj);
float EnemyEffectBloodPoolGetRange(sfObj *obj);                             /* its size now */

/* ---------------------------------------------------------------- en_effect_demo_ghost.c: a ghost comes out of a wall in a demo.
   The numbers are frames of the demo: the spots appear, the threads appear, the spots go (not above 0: they stay). The threads tear by themselves. */
void EnemyEffectDemoGhostConstruct(float *pos, float *normal, int start_frame, int sticky_appear, int erase_frame, int chara_index);
void EnemyEffectDemoGhostDestructDirect(void);

/* ---------------------------------------------------------------- en_effect_flame.c */
void EnemyEffectFlameConstruct(sfObj *obj);
void EnemyEffectFlameDestruct(sfObj *obj);
void EnemyEffectFlameHandle(sfObj *obj);
void EnemyEffectFlameDraw(sfObj *obj);
sfObj *EnemyEffectSetToach(sgBone *parent, float *local_pos, float width, float height);    /* a torch; the developers' spelling */
void EnemyEffectToachChangeParent(sfObj *obj, sgBone *parent);
void EnemyEffectToachChangePos(sfObj *obj, float *local_pos);
void EnemyEffectToachChangeForce(sfObj *obj, float force);                  /* 0 to 1 */
void EnemyEffectToachConstruct(sfObj *obj);
void EnemyEffectToachDestruct(sfObj *obj);
void EnemyEffectToachHandle(sfObj *obj);
void EnemyEffectToachDraw(sfObj *obj);

/* ---------------------------------------------------------------- en_effect_misc.c */
void EnemyEffectTerritoryConstruct(sfObj *obj);
void EnemyEffectGeneralDestruct(sfObj *obj);
void EnemyEffectDummyHandle(sfObj *obj);
void EnemyEffectDummyDraw(sfObj *obj);
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
