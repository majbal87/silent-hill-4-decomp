/* sh4/sys/sound/sd_track.c: music that belongs to places. Each stage has a list of boxes, "areas", made with the developers' sound tool
   (demo\*.sdb, read by sound.c). In every frame soundSystemMain has sdGetTrackDataByCharaPos look in which of them the player stands.

   What an area does depends on its kind:
   - SD_AREA_VOLUMES says which of the eight parts of the music are to be heard there: those of the sequence (trackMan 0 to 5) and the
     streams on the two tracks (6 and 7), if those were started with volumeType SD_VOL_AREA. It says so for each of twelve
     "pages", so that other parts can be heard while an enemy is near (sdGetBgmPage). The result goes to near_track_ary, and sound.c does the
     fading.
   - SD_AREA_PLAYS starts a stream, SD_AREA_STOPS ends one, SD_AREA_PAGE changes the page.

   In the game's lists (the Xbox's are the same as the PC's) there is no SD_AREA_PAGE, SD_AREA_PLAYS always leaves the choice of the track to
   sdTrackAutoSelect, and
   SD_AREA_STOPS is always for both tracks. So the page is 0, 10 or 11 in the game, and sdPlayAreaSpuSe and sdStopAreaSeq are never called. */
#include <stdlib.h>
#include <stdio.h>
#include "sys_sound.h"

/* the pages that do not come from ssd.page */
#define SD_PAGE_DEMO_START 10
#define SD_PAGE_ENC_ENEMY  11
#define SD_PAGE_ANY        (-1)                 /* SD_SPECIAL_AREA.playPage */

/* An area's stat has five bits for each page: whether the part is heard (1), and the kinds of fade by which it comes (2 bits) and goes (2 bits),
   less 1. A kind of fade is a place in track_fade_time (sound.c); 0 stands for "not heard". */
#define STAT_ON(stat, page)       (((stat) >> ((page) * 5)) & 1)
#define STAT_FADE_IN(stat, page)  ((((stat) >> ((page) * 5 + 1)) & 3) + 1)
#define STAT_FADE_OUT(stat, page) ((((stat) >> ((page) * 5 + 3)) & 3) + 1)

/* ORDER */
SD_SPU_SE_MANAGER spuSeMan[4] = { 0 };          /* the effects of areas; se_no -1: free */
SD_SEQ_ADX_MANAGER seqAdxMan;
SD_TRACK_WORK trWork;
SD_TRACK_MANAGER trackMan[8];

/* Starts the area's stream on a track. If one plays there, that is faded out first, and sound.c (adxVolumeControl) starts the new one after it. */
// XBOX 0x00167200 PC 0x0056b2a0
static void sdPlayAreaADX(SD_TRACK_DATA *td_p, int adjustedTrack)
{
    int i;

    for (i = 0; i < 2; i++) {
        if (adjustedTrack != i) continue;
        if (seqAdxMan.track[i].adx_no == td_p->u.sa.no) continue;

        /* BUG (original): ssd.page is not the page that counts (sdGetBgmPage) and never becomes 11. So noise 20079 is never heard, which an area in
           scene 10 of the building should play while an enemy is near. */
        if (td_p->u.sa.playPage != ssd.page && td_p->u.sa.playPage != SD_PAGE_ANY) continue;

        /* With a `percent` it is left to chance, and tried only once until the stage is loaded again: no such area in the lists has the 8 that
           would give it a new chance in the next scene. */
        if (td_p->u.sa.percent) {
            if (td_p->u.sa.spFlags & SD_AREA_TRIED) continue;
            td_p->u.sa.spFlags |= SD_AREA_TRIED;
            if (rand() % 100 >= td_p->u.sa.percent) continue;
        }

        /* heard from the middle of the area out, down to nothing at its corners */
        if (td_p->u.sa.volumeType >= SD_VOL_DISTANCE) {
            seqAdxMan.track[i].genPos[0] = td_p->area.x1 - td_p->area.x0;
            seqAdxMan.track[i].genPos[2] = td_p->area.z1 - td_p->area.z0;
            seqAdxMan.track[i].radius = sgLength2(seqAdxMan.track[i].genPos[0], seqAdxMan.track[i].genPos[2]) * 0.5f;
            seqAdxMan.track[i].genPos[0] = (td_p->area.x1 + td_p->area.x0) * 0.5f;
            seqAdxMan.track[i].genPos[1] = td_p->area.max_y;
            seqAdxMan.track[i].genPos[2] = (td_p->area.z1 + td_p->area.z0) * 0.5f;
            seqAdxMan.track[i].genPos[3] = 1.0f;
        }

        if (seqAdxMan.track[i].stat == SD_STAT_STOP) {
            sdSysPlayADXWithTrackMan(td_p->u.sa.no, i, td_p->u.sa.volumeType, td_p->u.sa.stopType, td_p->u.sa.volume);
        } else {
            seqAdxMan.track[i].stat = SD_STAT_FADE_OUT;
            seqAdxMan.track[i].adx_next_no = td_p->u.sa.no;
            seqAdxMan.track[i].vol_next_stat = td_p->u.sa.volumeType;
            seqAdxMan.track[i].fade_out_type = td_p->u.sa.fadeType;
            seqAdxMan.track[i].stop_next_type = td_p->u.sa.stopType;
            seqAdxMan.track[i].next_volume = td_p->u.sa.volume;
        }
    }
}

/* An effect that is heard from the middle of the area out; at most four at once. sdManageSeChange keeps its volume. */
// XBOX 0x00167390 PC 0x0056b3e0
static void sdPlayAreaSpuSe(SD_TRACK_DATA *td_p)
{
    int i;
    float radius;
    sgVec4 pos;

    for (i = 0; i < 4; i++) {
        if (spuSeMan[i].se_no == td_p->u.sa.no) return;
        if (spuSeMan[i].se_no == -1) break;
    }
    if (i >= 4) {
        printf("PLAY AREA SPU SE : MAX OVER!\n");
        return;
    }

    pos[0] = td_p->area.x1 - td_p->area.x0;
    pos[2] = td_p->area.z1 - td_p->area.z0;
    radius = sgLength2(pos[0], pos[2]) * 0.5f;
    pos[0] = (td_p->area.x1 + td_p->area.x0) * 0.5f;
    pos[1] = td_p->area.max_y;
    pos[2] = (td_p->area.z1 + td_p->area.z0) * 0.5f;
    pos[3] = 1.0f;

    spuSeMan[i].se_no = td_p->u.sa.no;
    spuSeMan[i].vol_stat = SD_VOL_DISTANCE;     /* also right as the mode of sfSePosCallEx: by the distance on the ground */
    spuSeMan[i].volume = td_p->u.sa.volume;
    spuSeMan[i].radius = radius;
    sgVector3Copy(spuSeMan[i].genPos, pos);
    spuSeMan[i].genPos[3] = 1.0f;
    spuSeMan[i].slot = sfSePosCallEx(spuSeMan[i].se_no, spuSeMan[i].volume, spuSeMan[i].genPos, 0, spuSeMan[i].vol_stat, spuSeMan[i].radius, 0);
}

/* Ends the stream `no` wherever it plays; if `no` is 0, what plays on the area's track. The sound of a demo (below 10000) is left alone. */
// XBOX 0x00167500 PC 0x0056b530
static void sdStopAreaADX(SD_TRACK_DATA *td_p)
{
    int i;
    int no = td_p->u.sa.no;
    int track = td_p->u.sa.track;

    if (no) {
        if (seqAdxMan.track[0].adx_no == no) {
            if (seqAdxMan.track[1].adx_no == no) track = SD_TRACK_BOTH;
            else track = 0;
        } else if (seqAdxMan.track[1].adx_no == no) {
            track = 1;
        } else {
            return;
        }
    }

    for (i = 0; i < 2; i++)
        if (seqAdxMan.track[i].adx_no >= SD_NO_BGM && (track == i || track == SD_TRACK_BOTH) &&
            seqAdxMan.track[i].stat != SD_STAT_STOP && seqAdxMan.track[i].stat != SD_STAT_FADE_OUT)
            sdSysStopADXWithFade(i, td_p->u.sa.fadeType, 1);
}

static void sdPageArea(int no, int flags)
{
    if (flags & SD_AREA_PAGE_ALWAYS) ssd.page = no;
    else if (ssd.page < no) ssd.page = no;
}

static void sdStopAreaSeq(SD_TRACK_DATA *td)
{
    if (seqAdxMan.seq_stat != SD_STAT_STOP && seqAdxMan.seq_stat != SD_STAT_FADE_OUT) sdSysStopSeqWithFade(td->u.sa.fadeType, 1);
}

/* Goes through the areas of this scene that the player touches, does what they are for, and collects those of kind SD_AREA_VOLUMES in near_track_ary.
   The first entry of the list has no place: it counts where there is no other of that kind. */
// XBOX 0x00167710 PC 0x0056b760
void sdGetTrackDataByCharaPos(SD_TRACK_WORK *w_p)
{
    int j;
    float min_x;
    float min_z;
    float max_z;
    SD_TRACK_DATA *td;

    w_p->near_area_num = 0;
    for (td = w_p->td_ary + 1; !(td->flags & SD_AREA_LIST_END); td++) {
        if (td->block_id != gamew.scene) continue;                              /* another scene's */

        /* is he in it? x0 is the smaller x, but z0 the larger z; y points down, so min_y, the lower end, is the larger y */
        min_x = w_p->chara_pos[0] - w_p->half_w;
        min_z = w_p->chara_pos[2] - w_p->half_w;
        max_z = w_p->chara_pos[2] + w_p->half_w;
        if (td->area.x0 > w_p->chara_pos[0] + w_p->half_w) continue;
        if (td->area.x1 < min_x) continue;
        if (td->area.z1 > max_z) continue;
        if (td->area.z0 < min_z) continue;
        if (td->area.min_y < w_p->chara_pos[1]) continue;
        if (td->area.max_y > w_p->chara_pos[1]) continue;

        if (td->kind != SD_AREA_VOLUMES) {
            switch (td->kind) {
            case SD_AREA_PAGE:                     /* here `no` is a page */
                sdPageArea(td->u.sa.no, td->u.sa.spFlags);
                break;
            case SD_AREA_PLAYS:
                if (td->u.sa.track == SD_TRACK_SEQ) break;
                if (td->u.sa.track == SD_TRACK_SE) {
                    sdPlayAreaSpuSe(td);
                } else if (td->u.sa.track == SD_TRACK_AUTO) {                   /* if it plays or is about to, only its stopType is set again */
                    if (seqAdxMan.track[0].adx_no == td->u.sa.no) seqAdxMan.track[0].stop_type = td->u.sa.stopType;
                    else if (seqAdxMan.track[0].adx_next_no == td->u.sa.no) seqAdxMan.track[0].stop_next_type = td->u.sa.stopType;
                    else if (seqAdxMan.track[1].adx_no == td->u.sa.no) seqAdxMan.track[1].stop_type = td->u.sa.stopType;
                    else if (seqAdxMan.track[1].adx_next_no == td->u.sa.no) seqAdxMan.track[1].stop_next_type = td->u.sa.stopType;
                    else sdPlayAreaADX(td, sdTrackAutoSelect(td->u.sa.no));
                } else {
                    sdPlayAreaADX(td, td->u.sa.track);
                }
                break;
            case SD_AREA_STOPS:
                if (td->u.sa.track == SD_TRACK_SEQ) sdStopAreaSeq(td);
                else sdStopAreaADX(td);
                break;
            }
        } else {
            for (j = 0; j < 8; j++) {
                if (!STAT_ON(td->u.stat[j], w_p->page)) {
                    w_p->near_track_ary[w_p->near_area_num].inVol[j] = 0;
                    w_p->near_track_ary[w_p->near_area_num].outVol[j] = 0;
                } else {
                    w_p->near_track_ary[w_p->near_area_num].inVol[j] = STAT_FADE_IN(td->u.stat[j], w_p->page);
                    w_p->near_track_ary[w_p->near_area_num].outVol[j] = STAT_FADE_OUT(td->u.stat[j], w_p->page);
                }
            }
            w_p->near_area_num++;
        }
    }

    if (w_p->near_area_num == 0) {
        td = w_p->td_ary;
        for (j = 0; j < 8; j++) {
            if (!STAT_ON(td->u.stat[j], w_p->page)) {
                w_p->near_track_ary[w_p->near_area_num].inVol[j] = 0;
                w_p->near_track_ary[w_p->near_area_num].outVol[j] = 0;
            } else {
                w_p->near_track_ary[w_p->near_area_num].inVol[j] = STAT_FADE_IN(td->u.stat[j], w_p->page);
                w_p->near_track_ary[w_p->near_area_num].outVol[j] = STAT_FADE_OUT(td->u.stat[j], w_p->page);
            }
        }
        w_p->near_area_num = 1;
    }
}

/* Chooses the track for a stream: a free one if there is one, for music rather 0, for all else rather 1. Only a voice or a demo always takes the
   track of a voice that still plays. If both tracks are taken, the numbers say which stream has to give way; music and noises never end a voice. */
// XBOX 0x00167580 PC 0x0056b5c0
int sdTrackAutoSelect(int adx_no)
{
    int track;

    if (adx_no >= SD_NO_BGM && adx_no < SD_NO_LONG_SE) {                    /* music: rather in the place of a noise than of other music */
        if (seqAdxMan.track[0].stat == SD_STAT_STOP) track = 0;
        else if (seqAdxMan.track[1].stat == SD_STAT_STOP) track = 1;
        else if (seqAdxMan.track[1].adx_no >= SD_NO_VOICE) track = 0;
        else if (seqAdxMan.track[0].adx_no >= SD_NO_VOICE) track = 1;
        else if (seqAdxMan.track[1].adx_no >= SD_NO_LONG_SE) track = 1;
        else track = 0;
    } else if (adx_no >= SD_NO_LONG_SE && adx_no < SD_NO_VOICE) {             /* a noise: rather in the place of another noise */
        if (seqAdxMan.track[1].stat == SD_STAT_STOP) track = 1;
        else if (seqAdxMan.track[0].stat == SD_STAT_STOP) track = 0;
        else if (seqAdxMan.track[0].adx_no >= SD_NO_VOICE) track = 1;
        else if (seqAdxMan.track[1].adx_no >= SD_NO_VOICE) track = 0;
        else if (seqAdxMan.track[0].adx_no < SD_NO_LONG_SE) track = 1;
        else track = 0;
    } else {                                                    /* a voice or a demo: first of all in the place of another voice */
        if (seqAdxMan.track[1].adx_no >= SD_NO_VOICE) track = 1;
        else if (seqAdxMan.track[0].adx_no >= SD_NO_VOICE) track = 0;
        else if (seqAdxMan.track[1].stat == SD_STAT_STOP) track = 1;
        else if (seqAdxMan.track[0].stat == SD_STAT_STOP) track = 0;
        else if (seqAdxMan.track[1].adx_no < SD_NO_BGM) track = 1;
        else if (seqAdxMan.track[0].adx_no < SD_NO_BGM) track = 0;
        else if (seqAdxMan.track[0].adx_no < SD_NO_LONG_SE) track = 1;
        else track = 0;
    }
    return track;
}

/* the part of the player's work this file reads (sh4/game/player) */
typedef struct { u8 pad000[0x394]; int enemy_near; } PLAYER_WORK;      /* the place of enemy_near in _PLAYER_WORK (player.h); 0x3b4 on the PC */

/* the page that counts now */
// XBOX 0x00167680 PC 0x0056b6c0
int sdGetBgmPage(void)
{
    PLAYER_WORK *player = gamew.player;
    int page;

    if (DemoGetPageFlag()) page = SD_PAGE_DEMO_START;
    else if (player->enemy_near == 1) page = SD_PAGE_ENC_ENEMY;
    else page = ssd.page;
    return page;
}

/* once a frame: the effects of areas get louder and quieter as the player moves */
// XBOX 0x001676b0 PC 0x0056b6f0
void sdManageSeChange(void)
{
    int i;

    for (i = 0; i < 4; i++)
        if (spuSeMan[i].se_no != -1)
            sfSePosChangeEx(spuSeMan[i].se_no, spuSeMan[i].volume, spuSeMan[i].genPos, 0, spuSeMan[i].vol_stat, spuSeMan[i].radius, spuSeMan[i].slot);
}

// XBOX 0x001676f0 PC 0x0056b730
void sdClearSpuSeMan(void)
{
    int i;

    for (i = 0; i < 4; i++) spuSeMan[i].se_no = -1;
}

/* empty on the PS2 too; sound.c calls it when a stage begins */
// XBOX 0x00172250 PC 0x00401000
void sdAutoPlayByProgram(void) {}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
