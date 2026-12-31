/* sh4/sys/sound/adx_file_partition.c: at a change of stage the packed file changes, demo\??.sh4, from which the stage's demos and their
   sound are read. game_stage.c and game_tunnel.c start the change and then call adxFilePartitionChange in every frame until it returns 1.

   On the PS2 this opened the files. Here, as on the PC, little is left: the music fades out, and DirectSound's side is told the file's name
   (pcStreamSetFile). The steps for the "game" files only move numbers. */
#include <string.h>
#include "sys_sound.h"
#include "pc_sound.h"
#include "pc_settings.h"

typedef struct {
    char *dvd_afs_name;                         /* not used: the name on the PS2's disc */
    char *hd_afs_name;
    int merge_file_id;                          /* not used: AFS_... */
} PartitionName;
/* PartitionStatus.step */
#define PARTITION_MUSIC_STOP 0                  /* the music fades out */
#define PARTITION_MUSIC_WAIT 1
#define PARTITION_DEMO       2                  /* the file for demos and their sound */
#define PARTITION_DEMO_SET   3
#define PARTITION_GAME       4                  /* the file for everything else; without any effect */
#define PARTITION_GAME_SET   5
#define PARTITION_DONE       6
typedef struct {                                /* the numbers are stages */
    int demo_partition_idx;                     /* 000 whose file is in use ... */
    int game_partition_idx;                     /* 004 */
    int otr_partition_idx;                      /* 008 not used, nor are the next three */
    u8 demo_pinfo[796];                         /* 00c */
    u8 game_pinfo[484];                         /* 328 */
    u8 common_pinfo[1084];                      /* 50c */
    int step;                                   /* 948 of adxFilePartitionChange */
    int demo_target_idx;                        /* 94c ... and whose is to come */
    int game_target_idx;                        /* 950 */
    int unknown954;                             /* 954 set to 0 and never read; not in the prototype */
} PartitionStatus;

/* the next two are not used by anything */
PartitionName gamefile_partitions[12] = {
    { 0, 0, -1 }, { "rl.sh4", "rl.sh4", -1 }, { "sb.sh4", "sb.sh4", -1 }, { "fr.sh4", "fr.sh4", -1 }, { "mz.sh4", "mz.sh4", -1 },
    { "bd.sh4", "bd.sh4", -1 }, { "ie.sh4", "ie.sh4", -1 }, { "hs.sh4", "hs.sh4", -1 }, { "cm.sh4", "cm.sh4", -1 },
    { "ls.sh4", "ls.sh4", -1 }, { "gt.sh4", "gt.sh4", -1 }, { "NULL", 0, -1 },
};
PartitionName otrfile_partitions[1] = { { 0, "test.sh4", -1 } };
/* by stage; only hd_afs_name is used */
PartitionName demofile_partitions[13] = {
    { 0, 0, -1 },
    { "xrl.sh4", "rl.sh4", AFS_XRL }, { "xsb.sh4", "sb.sh4", AFS_XSB }, { "xfr.sh4", "fr.sh4", AFS_XFR }, { "xmz.sh4", "mz.sh4", AFS_XMZ },
    { "xbd.sh4", "bd.sh4", AFS_XBD }, { "xie.sh4", "ie.sh4", AFS_XIE }, { "xhs.sh4", "hs.sh4", AFS_XHS }, { "xcm.sh4", "cm.sh4", AFS_XCM },
    { "xls.sh4", "ls.sh4", AFS_XLS }, { "xgt.sh4", "gt.sh4", AFS_XGT }, { "xst.sh4", "st.sh4", AFS_XST }, { "otr.sh4", "otr.sh4", AFS_OTR },
};
static PartitionStatus partition_status_work;

static __inline PartitionStatus *GetStatus(void) { return &partition_status_work; }

/* nobody calls it, and it is not in the program (docs/evidence.md) */
static void SoundLoadPartition_BGM_SE(void)
{
    static u8 ptinfo_se[884];
    static u8 ptinfo_bgm[884];

    void adxSetPartition(int ptid, char *name, void *ptinfo);
    char realPath[128];
    strcpy(realPath, sfFilePathData());
    strcat(realPath, DataPathType() ? "bgm.afs" : "BGM.AFS");
    adxSetPartition(SD_PART_BGM, realPath, ptinfo_bgm);
    strcpy(realPath, sfFilePathData());
    strcat(realPath, DataPathType() ? "se.afs" : "SE.AFS");
    adxSetPartition(SD_PART_SE, realPath, ptinfo_se);
}

/* for the stage that has just been set in gamew.stage */
// XBOX 0x001654d0 PC 0x00569570
void adxFilePartitionChangeStart(void)
{
    PartitionStatus *stat = GetStatus();
    int stage = gamew.stage;

    stat->demo_target_idx = stage;
    stat->game_target_idx = stage;
    stat->step = PARTITION_MUSIC_STOP;
    stat->unknown954 = 0;
}

/* From the tunnel, for the stage it leads to. The music goes on, and nothing else happens: the stage's file is named only when the stage
   itself begins. */
// XBOX 0x001654f0 PC 0x00569590
void adxFilePartitionGameChangeStart(int stage)
{
    PartitionStatus *stat = GetStatus();
    stat->game_target_idx = stage;
    stat->step = PARTITION_GAME;
}

/* Returns 1 when the change is done. */
// XBOX 0x00165510 PC 0x005695b0
int adxFilePartitionChange(void)
{
    PartitionStatus *stat = GetStatus();
    char afs_name[128];

    strcpy(afs_name, sfFilePathDemo());
    strcat(afs_name, demofile_partitions[stat->demo_target_idx].hd_afs_name);
    pcStreamSetFile(afs_name);

    switch (stat->step) {
    case PARTITION_MUSIC_STOP:
        adxSoundStopStart();
        stat->step = PARTITION_MUSIC_WAIT;
    /* fall through */
    case PARTITION_MUSIC_WAIT:
        if (!adxSoundStopWait()) break;
    /* fall through */
    case PARTITION_DEMO:
        if (stat->demo_partition_idx == stat->demo_target_idx) {
            stat->step = PARTITION_GAME;
            break;
        }
    /* fall through */
    case PARTITION_DEMO_SET:
        stat->demo_partition_idx = stat->demo_target_idx;
    /* fall through */
    case PARTITION_GAME:
        if (stat->game_partition_idx == stat->game_target_idx) {
            stat->step = PARTITION_DONE;
            break;
        }
    /* fall through */
    case PARTITION_GAME_SET:
        stat->game_partition_idx = stat->game_target_idx;
        stat->step = PARTITION_DONE;
    /* fall through */
    case PARTITION_DONE:
        return 1;
    }
    return 0;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
