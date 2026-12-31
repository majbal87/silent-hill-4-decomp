/* sglib/animation/sg_animemixer.c: mixes the poses of two animations, or blends from one to the other. sf_animecontrol.c uses it for Henry and
   Eileen, en_anime.c for the enemies. */
#ifndef SG_ANIMEMIXER_H
#define SG_ANIMEMIXER_H
#include "sg_anime.h"

/* the fields' names are the developers' */
typedef struct sgAnimeMixer {
    sgAnime *out_anime;                  /* 00  gets the mixed pose */
    sgAnime *base_anime;                 /* 04  what it comes from */
    sgAnime *target_anime;               /* 08  where it goes */
    float blend_ratio;                   /* 0c  0: only base; 1: only target */
    float blend_speed;                   /* 10  added to blend_ratio at each step; 0: finished */
    float play_speed_ratio;              /* 14  with SG_ANIMEMIXER_SYNC: the target's time = the base's times this. Never set */
    int flag;                            /* 18  always 0 */
} sgAnimeMixer;                          /* 0x1c bytes */

#define SG_ANIMEMIXER_SYNC 1             /* sgAnimeMixer.flag: the target's time follows the base's. Never set */

void sgAnimeMixerConstruct(sgAnimeMixer *mixer);
void sgAnimeMixerSetBase(sgAnimeMixer *mixer, sgAnime *base);
sgAnime *sgAnimeMixerBaseAnime(sgAnimeMixer *mixer);
void sgAnimeMixerSetTarget(sgAnimeMixer *mixer, sgAnime *target);
sgAnime *sgAnimeMixerTargetAnime(sgAnimeMixer *mixer);
void sgAnimeMixerSetOutput(sgAnimeMixer *mixer, sgAnime *outanime);
sgAnime *sgAnimeMixerOutputAnime(sgAnimeMixer *mixer);
void sgAnimeMixerSetRatio(sgAnimeMixer *mixer, float ratio);
float sgAnimeMixerRatio(sgAnimeMixer *mixer);
void sgAnimeMixerSetProcessTime(sgAnimeMixer *mixer, float sec);           /* how long it takes; below 0: from target to base; 0: stop */
int sgAnimeMixerIsOver(sgAnimeMixer *mixer);
void sgAnimeMixerProceedTime(sgAnimeMixer *mixer);
void sgAnimeMixerProceedTimeWithoutAnime(sgAnimeMixer *mixer);             /* only the mixing goes on */
void sgAnimeMixerMixerExecute(sgAnimeMixer *mixer);                        /* only mixes: both poses must be ready */
void sgAnimeMixerUpdateMixer(sgAnimeMixer *mixer);                         /* works out both poses, then mixes */
void sgAnimeMixerProcess(sgAnimeMixer *mixer);                             /* one step: UpdateMixer, then ProceedTime */
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
