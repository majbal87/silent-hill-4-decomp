/* Hits on Henry (src/sh4/game/player/battle/player_battle_hit.c): how long nothing can hit him, which motion a hit gives, and that the "places that do damage" never do any. */
#include "../../src/sh4/game/player/battle/player_battle_hit.c"
#include "test.h"

/* what the file asks the rest of the game */
static int level = 2;
_PLAYER_WORK playerw[PLAYER_MAX];
int GameGetGameLevel(void) { return level; }
float sfSysEnvSPF(void) { return 1.0f / 30.0f; }

int test(void)
{
    int i, kind;

    /* nothing hits him for the time asked for; on "Easy" 1.6 times as long */
    PlayerBattleHitSetNoHitTime(0.5f);
    CHECK(1, NEAR(lwork.nohit_time, 0.5f));
    level = 1;
    PlayerBattleHitSetNoHitTime(0.5f);
    CHECK(2, NEAR(lwork.nohit_time, 0.8f));
    for (i = 0; i < 23; i++) PlayerBattleHitDecreseNoHitTime();
    CHECK(3, is_no_hit_time());
    for (i = 0; i < 5; i++) PlayerBattleHitDecreseNoHitTime();
    CHECK(4, !is_no_hit_time() && lwork.nohit_time == 0.0f);

    /* a hit from in front and one from behind have motions of their own, but for three of the throws */
    for (kind = 1; kind <= HIT_TYPE_15; kind++) {
        int front, back;
        dam_type[0] = kind;
        dam_dir[0] = 0;
        front = PlayerBattleHitGetMotion(0);
        dam_dir[0] = 1;
        back = PlayerBattleHitGetMotion(0);
        CHECK(5, (front == back) == (kind >= 12 && kind <= HIT_TYPE_THROWN_LAST));
        /* only a kind that pushes him has a time for it */
        CHECK(6, (dam_tbl[kind].stag_dist > 0.0f) == (dam_tbl[kind].stag_time > 0.0f));
    }

    /* 1, 3 and 5 push him back, 2, 4, 6 and 7 do not */
    CHECK(7, dam_tbl[1].stag_dist > 0.0f && dam_tbl[3].stag_dist > 0.0f && dam_tbl[5].stag_dist > 0.0f);
    CHECK(8, dam_tbl[2].stag_dist == 0.0f && dam_tbl[4].stag_dist == 0.0f && dam_tbl[6].stag_dist == 0.0f && dam_tbl[7].stag_dist == 0.0f);

    /* the time he staggers runs down to 0 and stays there */
    stag_time[0] = 0.1f;
    CHECK(9, PlayerBattleHitGetStagTime(0) > 0.0f);
    for (i = 0; i < 5; i++) PlayerBattleHitGetStagTime(0);
    CHECK(10, PlayerBattleHitGetStagTime(0) == 0.0f);

    CHECK(11, PlayerBattleHitRangeProc(0) == 0.0f && PlayerBattleHitRangeGetTotal(0) == 0.0f);
    return 0;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
