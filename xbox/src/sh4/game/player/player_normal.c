/* sh4/game/player/player_normal.c: Henry as a character that is seen: his object's life from the start of a scene to its end, and what he does
   in each frame, from the buttons to the pose of the last bone. "Another world" is everything but his flat and the tunnel.

   PlayerAnotherWorldNormalObj is the frame. His own steps are taken in move_normal, and with the weapon raised in move_battle; the fight only
   chooses the motion for them. Most other movement (jumps, attacks, enemies that push him, escalators) comes in as f_push and f_move of PlayerUIWork;
   when he staggers, is held by an enemy or takes a spear, his place is set directly. */
#include "player.h"
#include "enemy.h"
#include "game_effect.h"
#include "game_misc_item.h"
#include "player_battle.h"
#include "sys_storage.h"

/* his model */
#define HENRY_MODEL   PLAYER_FILE(0xaa)
#define HENRY_TEXTURE PLAYER_FILE(0xab)
#define HENRY_SHADOW  PLAYER_FILE(0xac)

static void *c_anim = 0;                        /* ORDER: not used (docs/evidence.md) */

/* Turns him where the stick points and gives the place where he wants to be: 13 further in a frame, 1.95 m in a second, twice as far when he runs.
   gamew.control is always CONTROL_ANOTHER_WORLD here (game_stage.c).
   The same 13 stands in PlayerUISet (player_another_ui.c), which tells the camera how fast he is to go (PlayerUIWork.speed): change both.
   What else goes with his speed: move_battle below (the weapon raised), player_3ldk.c (16 a frame in the tunnel), the speed of his walk in the table
   motion_normal (player_anime_proc.c), and in eileen.c how fast Eileen can follow him. */
// XBOX 0x00133320 PC 0x00534590
static void move_normal(PlayerUIWork *ui_work, float *pos)
{
    _PLAYER_WORK *p = PLAYER_NOW;
    float move;

    if (gamew.control == CONTROL_FLAT) p->rot[1] += ui_work->rot / 30.0f;
    else p->rot[1] = ui_work->rot;
    move = 13.0f * ui_work->move * (1.0f + ui_work->run);
    pos[0] = p->pos[0] + move * sgMathSinF(p->rot[1]);
    pos[2] = p->pos[2] + move * sgMathCosF(p->rot[1]);
    pos[1] = p->pos[1];
}

/* The same with the weapon raised (PB_STAT_NEUTRAL): one speed for all weapons, 1.4 m in a second (the 13 of move_normal x 0.7), or he stands.
   How his legs move with it is chosen in PlayerBattleGeneralGetSubAnim. */
// XBOX 0x001333e0 PC 0x00534620
static void move_battle(PlayerUIWork *ui_work, float *pos)
{
    _PLAYER_WORK *p = PLAYER_NOW;

    if (ui_work->move > 0.9f) {                 /* the stick is pushed all the way */
        if (gamew.control == CONTROL_FLAT) p->rot[1] += ui_work->rot / 30.0f;
        else p->rot[1] = ui_work->rot;
        pos[0] = p->pos[0] + 13.0f * 0.7f * sgMathSinF(p->rot[1]);
        pos[2] = p->pos[2] + 13.0f * 0.7f * sgMathCosF(p->rot[1]);
        pos[1] = p->pos[1];
    } else {
        sgVectorCopy(pos, p->pos);
        pos[1] = p->pos[1];
    }
}

// XBOX 0x001334b0 PC 0x005346d0
void PlayerAnotherWorldNormalObjConstruct(sfObj *obj)
{
    _PLAYER_WORK *p = PLAYER_NOW;
    GameItem wpl;
    int menuid;

    GameObjGetWorkPlayer(obj);

    /* one object for his body, one for his weapon */
    p->ch_obj = sfObjAllocate();
    sfObjConstruct(p->ch_obj, sfObjFuncDummy);
    sfCharacterConstruct(p->obj, sfFileArcGetAddress(HENRY_MODEL), sfFileArcGetAddress(HENRY_TEXTURE));
    sfCharacterSetShadowModel(p->obj, sfFileArcGetAddress(HENRY_SHADOW));
    GameObjConstruct(p->ch_obj, GAME_OBJ_TYPE_PLAYER);
    GameObjEntryCharacter(p->ch_obj, p->obj);
    p->wp_obj = sfObjAllocate();
    sfObjConstruct(p->wp_obj, sfObjFuncDummy);
    GameObjConstruct(p->wp_obj, GAME_OBJ_TYPE_PLAYER);
    GameObjEntryCharacter(p->wp_obj, 0);

    /* his weapon: the one he had in the last scene. After room 302 he has none; then the one he held last, if he still has it */
    if (p->weapon_kind) {
        PlayerWeaponSet(PLAYER_HENRY, p->weapon_kind);
    } else {
        wpl = p->wp_last;
        if (wpl >= ITEM_HANDGUN && wpl <= ITEM_CHAIN_SAW && GameItemPossessionNumberSum(wpl)) {
            menuid = GameItemSearchItem(wpl);
            if (menuid >= 0) {
                PlayerWeaponSet(PLAYER_HENRY, wpl);
                miscItemmenuEquipWeapon(menuid);
            }
        }
    }
    if (p->weapon_kind == ITEM_EMPTY) {
        PlayerEquipHandModelSet(PLAYER_HENRY, HAND_MODEL_EMPTY);
        p->wp_last = ITEM_EMPTY;
    }

    /* his place: where the door leads, or the saved game had him. Then onto the floor, from 10 cm above to 1 m below */
    if (p->pos_f) {
        PlayerSetLocalPos(p->pos_bak, PLAYER_HENRY);
        sgVectorCopy(p->rot, p->rot_bak);
        sgVectorCopy(p->v_rot, p->rot_bak);
    }
    p->pos_f = 0;
    PlayerInfoHenrySetScene();
    {
        int hit;
        sgPlane plane;
        sgLine line;
        sgVec4 tmp;
        sgVectorCopy(line.start, p->pos);
        sgVectorCopy(line.end, p->pos);
        line.start[1] -= 20.0f;
        line.end[1] += 200.0f;
        hit = sfMaphitHybTestLineFrontHitPlane(&line, &plane);
        if (hit) {
            sgLineIntersectPlane(&line, &plane, tmp);
            p->pos[1] = tmp[1];
        }
    }

    sgVectorCopy(p->eyerot, sg_vector_zero);
    PlayerNeckInit();
    p->speed = 0.0f;
    PlayerSwordSetScene();
    if (gamew.stage == GAME_STAGE_LAST && gamew.scene == SCENE_LS02_CHAMBER) PlayerSpearInit();
    PlayerBattleHolySetScene();
    PlayerStickSetScene();

    /* his first pose */
    p->anim = sfCharacterAnime(p->obj);
    PlayerAnimeSetStart(p, PLAYER_ANIME_STAND);
    {
        sgVec4 q;
        sgVec4 trs;
        sgQuatFromAxisAngle(q, sg_vector_unit_y, p->v_rot[1]);
        sfCharacterSetRot(p->obj, q);
        sgVectorCopy(trs, p->v_pos);
        sfCharacterSetTrans(p->obj, trs);
    }
    PlayerAnimeProceed(p);
    {
        sgVec4 q;
        sgBone *b = sfCharacterBone(p->obj, PLAYER_BONE_HEAD);
        sgBoneGetLocalRot(b, q);
        sgQuatCopy(p->last_neck, q);
    }

    /* everything of a fight begins again */
    p->battle_stat = PB_STAT_NONE;
    p->holy_stat = HOLY_STAT_NONE;
    p->power_attack = 0.0f;
    p->target = 0;
    p->damage = PLAYER_DAMAGE_NONE;
    p->gotmode = 0;
    p->gun_ikset = 0;
    p->gun_angle = 0.0f;
    p->hold = HOLD_NONE;
    p->cld_entry = 0;
    p->autolock = 0;
    PlayerBattleHitRangeInit();
    PlayerBattleInitWork();
    PlayerBattleEnable();
    PlayerCurseSpotClear();
    PlayerCurseHolyClear();
    PlayerWeaponSetFinishCld();
    p->tire = 0.0f;
    p->dull_count = 0;
    p->dulls = 0;
    p->dull_motion = 0;
    p->hit_reduce = 0.0f;
    p->enemy_near = 0;
    p->sword_stat = SWORD_STAT_NONE;
    PlayerSEInit();
    PlayerUIInitLWork();
    PlayerFootInitLWork();
    PlayerHandInitLWork();
    PlayerCurseInitScene();
    sfCldObjectConstruct(&p->cld_obj);
    sfCharacterCldObjectCreate(p->obj, &p->cld_obj);
    sfCldEntryObject(&p->cld_obj);
    if (gamew.stage == GAME_STAGE_LAST && gamew.scene == SCENE_LS01_ARRIVAL) p->life = p->life_max;
    obj->step = 0;
    PlayerUIAnalogCut(2);
}

/* The height at which he is drawn (v_pos) goes after the height of the floor where he is (pos) by at most `limit` in this frame, so that stairs do
   not shake him. More than half a meter behind, he is put there at once.

   The limit fits his speed. When he walks it is 1.4 m in a second, in which he goes 1.95 m: he keeps up with stairs of up to 35 degrees. When he
   runs, both are twice as much. */
#define HEIGHT_FOLLOW(p, limit) \
    if (sgMathAbsF(p->pos[1] - p->v_pos[1]) < limit || sgMathAbsF(p->pos[1] - p->v_pos[1]) > METER(0.5f)) p->v_pos[1] = p->pos[1]; \
    else if (p->v_pos[1] < p->pos[1]) p->v_pos[1] += limit; \
    else p->v_pos[1] -= limit

/* One frame of Henry: what the player asks for, where he goes, where he turns, his motion, the fight (PlayerBattleMain), then feet, hands and head on
   top of the motion. */
// MATCH: the brackets in the lines of pos[0] and pos[2]. Far below, where he turns by rpf, the program reads v_rot[1] in each of the two branches; without
// the brackets the compiler reads it once in front of them. That hangs on the last two bits of a running number of expressions
// (docs/how-to-do-a-file.md, "Floats"): two more in front are needed, and a float in brackets is one. So the bytes do not say which two it were.
// XBOX 0x00133870 PC 0x00534ae0
void PlayerAnotherWorldNormalObj(sfObj *obj)
{
    _PLAYER_WORK *p = PLAYER_NOW;
    PlayerUIWork *ui_work;
    sgVec4 pos;
    int f;

    if (obj->step < 2) {
        if (obj->step == 1) PlayerUISetDefaultCameraZ();
        obj->step++;
    }

    /* what the player asks for */
    PlayerUISetPushCurrent();
    if (gamew.control == CONTROL_FLAT) ui_work = PlayerAnotherGetUI(0);    /* never, see move_normal */
    else ui_work = PlayerUISet();
    sgVectorCopy(p->prev_pos, p->pos);
    if (p->target && GameObjGetType(p->target) != GAME_OBJ_TYPE_ENEMY) p->target = 0;

    /* the ampoule still heals him, by 1 in a second */
    if (p->ampule_time > 0.0f) {
        if (p->battle_stat >= PB_STAT_DEAD || gamew.gameover) {
            p->ampule_time = 0.0f;
        } else {
            PlayerRecover(PLAYER_HENRY, sfSysEnvSPF());
            p->ampule_time -= sfSysEnvSPF();
            if (p->ampule_time < 0.0f) p->ampule_time = 0.0f;
        }
    }

    /* where he goes */
    if (p->battle_stat == PB_STAT_NONE) {
        if (p->damage == PLAYER_DAMAGE_NONE && p->holy_stat == HOLY_STAT_NONE && p->hold == HOLD_NONE && p->sword_stat == SWORD_STAT_NONE)
            move_normal(ui_work, pos);
        else sgVectorCopy(pos, p->pos);
    } else if (p->battle_stat == PB_STAT_NEUTRAL && p->damage == PLAYER_DAMAGE_NONE) {
        move_battle(ui_work, pos);
    } else {
        sgVectorCopy(pos, p->pos);
    }
    PlayerBattleSetUIMove(pos);
    if (ui_work->f_move != 0.0f && p->hold == HOLD_NONE) {
        float force = ui_work->f_move * sfSysEnvSPF();
        pos[0] += (force * sgMathSinF(ui_work->f_dir));         /* MATCH: the brackets in these two lines, see above */
        pos[2] += (force * sgMathCosF(ui_work->f_dir));
    }
    if (sgVector3Length(ui_work->f_push) != 0.0f) sgVector3Add(pos, pos, ui_work->f_push);
    if (p->hold == HOLD_NONE) {                 /* as far as the walls let him */
        sgVec4 pos_r, pos_l;
        sgVectorCopy(pos_l, p->pos);
        PlayerMaphitSetPos(pos_l, pos, pos_r);
        sgVectorCopy(p->pos, pos_r);
        PlayerMaphitFromMoves();
    }

    /* where he is drawn: the same place, but his height follows */
    p->v_pos[0] = p->pos[0];
    p->v_pos[2] = p->pos[2];
    p->v_pos[3] = p->pos[3];
    if (gamew.stage == GAME_STAGE_HOSPITAL && gamew.scene == 8) {
        p->v_pos[1] = p->v_pos[1] * 0.6f + p->pos[1] * 0.4f;   /* this scene has a rule of its own; why is not known */
    } else if (gamew.stage == GAME_STAGE_SUBWAY && gamew.scene == SCENE_SB13_ESCALATOR && p->damage) {
        /* hit on the long escalator he rolls down fast */
        float vl;
        if (p->battle_stat == PB_STAT_STEP) vl = METER(4.5f) * sfSysEnvSPF();
        else vl = METER(3.0f) * sfSysEnvSPF();
        HEIGHT_FOLLOW(p, vl);
    } else {
        float vl;
        float ra;                               /* 0 he walks, 1 he runs, or is thrown or jumps, which is as fast */
        if (p->damage) ra = 1.0f;
        else if (p->battle_stat == PB_STAT_STEP) ra = 1.0f;
        else ra = ui_work->run * ui_work->move;
        vl = (ra * METER(1.4f) + METER(1.4f)) * sfSysEnvSPF();
        HEIGHT_FOLLOW(p, vl);
    }

    /* where he turns: while the weapon is up, to his target; without one he stays as he is */
    if (p->battle_stat != PB_STAT_NONE && p->target) {
        sgVec4 pos_e;
        EnemyObjGetTargetPos(p->target, pos_e);
        p->rot[0] = 0.0f;
        p->rot[2] = 0.0f;
        sgVector4Sub(pos_e, pos_e, p->pos);
        p->rot[1] = sgMathAtan2F(pos_e[0], pos_e[2]);
    } else if (p->battle_stat >= PB_STAT_NEUTRAL) {
        p->rot[1] = p->v_rot[1];
    }

    /* and how far he turns to it in this frame. f 1: the weapon is on its way to the enemy, and he does not turn */
    f = 0;
    if (p->battle_stat == PB_STAT_NORMAL_ATTACK) {
        int num;
        if (p->target_mode == TARGET_MODE_LOW) num = ATTACK_LOW;
        else num = ATTACK_NORMAL;
        if (!PlayerWeaponAfterCancelTime(p, num) && PlayerWeaponIsHitStart(p, num)) f = 1;
    } else if (p->battle_stat == PB_STAT_STRONG_ATTACK) {
        if (!PlayerWeaponAfterCancelTime(p, ATTACK_STRONG) && PlayerWeaponIsHitStart(p, ATTACK_STRONG)) f = 1;
    }
    if (!f) {
        float sf = sgMathAngleRegulateF(p->rot[1] - p->v_rot[1]);
        float rpf;                              /* radians in this frame; 6 in a second is about a full turn */
        if (p->battle_stat == PB_STAT_NEUTRAL) {
            if (player_battle_work.retarget_time > 0.0f) rpf = 12.0f * sfSysEnvSPF();
            else rpf = 6.0f * sfSysEnvSPF();
        } else if (p->battle_stat == PB_STAT_NORMAL_ATTACK) {
            rpf = 8.0f * sfSysEnvSPF();
        } else if (p->battle_stat == PB_STAT_STEP) {
            rpf = 18.0f * sfSysEnvSPF();
        } else {
            rpf = 12.0f * sfSysEnvSPF();
        }
        if (sgMathAbsF(sf) < rpf) {
            sgVectorCopy(p->v_rot, p->rot);
        } else if (sf > 0.0f) {
            p->v_rot[0] = p->rot[0];
            p->v_rot[1] += rpf;
            p->v_rot[2] = p->rot[2];
        } else {
            p->v_rot[0] = p->rot[0];
            p->v_rot[1] -= rpf;
            p->v_rot[2] = p->rot[2];
        }
        if (player_battle_work.retarget_time > 0.0f) {
            player_battle_work.retarget_time -= sfSysEnvSPF();
            if (player_battle_work.retarget_time < 0.0f) player_battle_work.retarget_time = 0.0f;
        }
    }
    PlayerSESetPan();

    /* some floors are out of reach of the lights */
    {
        sgLine line;
        sgPolygon *pol;
        int no_light;
        sgVectorCopy(line.start, p->v_pos);
        sgVectorCopy(line.end, p->v_pos);
        line.start[1] -= 20.0f;
        line.end[1] += 100.0f;
        pol = sfMaphitHybTestLineFrontHit(&line);
        if (pol) {
            no_light = sfMaphitPolygonIsNoLight(pol);
            sfCharacterSetLightingOff(p->obj, no_light);
            if (p->weapon_kind && p->wp_chr) sfCharacterSetLightingOff(p->wp_chr, no_light);
        }
    }

    /* his model to its place, and the motion one frame on */
    {
        sgVec4 q;
        sgQuatFromAxisAngle(q, sg_vector_unit_y, p->v_rot[1]);
        if (p->v_rot[0] != 0.0f) {
            sgVec4 qx;
            sgQuatFromAxisAngle(qx, sg_vector_unit_x, p->v_rot[0]);
            sgQuatMul(q, q, qx);
        }
        if (p->v_rot[2] != 0.0f) {
            sgVec4 qz;
            sgQuatFromAxisAngle(qz, sg_vector_unit_z, p->v_rot[2]);
            sgQuatMul(q, q, qz);
        }
        sfCharacterSetRot(p->obj, q);
    }
    {
        sgVec4 trs;
        sgVectorCopy(trs, p->v_pos);
        trs[1] += PlayerFootHeightGetCurrent(); /* higher or lower, so that both feet reach the floor */
        sfCharacterSetTrans(p->obj, trs);
    }
    PlayerAnimeProceed(p);
    PlayerSESetFoot(p);

    PlayerBattleMain();
    PlayerMoveNeck(p);
    PlayerFootAddWalkTime();
    PlayerInfoSetHenry();

    /* On top of the motion: the left hand on the other end of a heavy weapon, the feet on the floor, and the head to what he looks at. What the bones
       were moved by here is gone with the next PlayerAnimeProceed. */
    if (p->weapon_kind == ITEM_SCOOP || p->weapon_kind == ITEM_PICK_OF_DESPAIR || p->weapon_kind == ITEM_CHAIN_SAW) {
        if (p->battle_stat == PB_STAT_NEUTRAL) {
            sgBone *wp = sfCharacterBone(p->wp_chr, 1);
            sgBone *hd = sfCharacterBone(p->obj, PLAYER_BONE_IK_HAND_L);
            sgVec4 pos_w, pos_h;
            sgVec4 tgt;
            sgBoneGetAbsTrans(wp, pos_w);
            sgBoneGetAbsTrans(hd, pos_h);
            sgVector3Sub(tgt, pos_w, pos_h);
            PlayerHandSetCurrent(sg_vector_zero, tgt);
        }
    }
    PlayerFootSetPos();
    PlayerHandSetPos();
    PlayerBattleStungunEffectSet();
    PlayerFootSetLastWork();
    if (sgVector3Length(p->eyerot) > 0.0f) {
        sgBone *b = sfCharacterBone(p->obj, PLAYER_BONE_HEAD);
        sgVec4 q_s, q_d;
        sgVec4 q;
        sgBoneGetLocalRot(b, q_s);
        sgQuatCopy(p->last_neck, q_s);
        sgQuatFromEulerZXY(q_d, p->eyerot);
        sgQuatMul(q, q_s, q_d);
        sgBoneSetLocalRot(b, q);
    } else {
        sgBone *b = sfCharacterBone(p->obj, PLAYER_BONE_HEAD);
        sgBoneGetLocalRot(b, p->last_neck);
    }

    sfCldObjectUpdate(&p->cld_obj);
    if (p->wp_cld) sfCldObjectUpdate(p->wp_cld);
    PlayerStickSetEffect();
}

// XBOX 0x00134160 PC 0x00535450
void PlayerAnotherWorldNormalObjDestruct(sfObj *obj)
{
    _PLAYER_WORK *p = PLAYER_NOW;

    PlayerWeaponRelease(PLAYER_HENRY);
    PlayerBattleHolyItemCharacterDestruct();
    GameObjEntryCharacter(p->ch_obj, 0);
    sfObjDestruct(p->ch_obj);
    sfAnimeControlDestruct(p->anim_ctrl);
    sfCldRemoveObject(&p->cld_obj);
    sfCldObjectDestruct(&p->cld_obj);
    sfCharacterDestruct(p->obj);
    PlayerWeaponReleaseFinishCld();
    PlayerStickSceneEnd();
    if (player_battle_work.spray) {
        player_battle_work.spray = 0;
        PlayerSplay_Stop(0);
    }
    if (gamew.stage == GAME_STAGE_LAST && gamew.scene == SCENE_LS02_CHAMBER) PlayerSpearSceneEnd();
    PlayerSEStopDamageLoop();
    PlayerSEStopBattleLoop();
    PlayerSEStopAttackLoop();
    PlayerSEStopDareaLoop();
}

/* his body is drawn by the objects' own loop; this draws the holy candle in his hand while he puts it down */
// XBOX 0x00134210 PC 0x00535500
void PlayerAnotherWorldNormalObjDraw(sfObj *obj)
{
    _PLAYER_WORK *p = PLAYER_NOW;
    if (p->target && GameObjGetType(p->target) != GAME_OBJ_TYPE_ENEMY) p->target = 0;
    PlayerBattleHolyItemCharacterDraw(p);
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
