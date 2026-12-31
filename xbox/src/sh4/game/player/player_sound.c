/* sh4/game/player/player_sound.c: the sounds Henry makes: his steps, his weapons, his cries and his breath; and the hum of the curse. Some of them
   also shake the pad.

   They are heard from where the camera is: PlayerSESetPan works out direction and volume (player_pan, player_vol) once a frame, and se_call_player
   uses them. While the player has no control of him (PlayerUIMotion) he makes no sound, but for the spears of the last fight, the curse, and what is
   played without a place.

   The fight does not start a sound, it asks for it, once or in many frames in a row: PlayerSESetBattleGeneral for what happens to him,
   PlayerSESetWeapon for his weapon. Here it is remembered that it has begun. PlayerSEPostBattleGeneral and PlayerSECheckWeapon, once a frame at
   the end of PlayerBattleMain, notice that nobody asks any more.

   Long sounds go on until they are stopped. Each has a pair of variables: its number (..._no) and the slot in which it plays (..._loop). */
#include "player.h"
#include "sys_sound.h"
#include "game_effect.h"
#include "player_battle.h"

/* A number with odd thousands (41000, 43027, 61250) goes on until it is stopped: sdTrgPlay */
#define SE_STEP_FLESH      0x9c4b
#define SE_STEP_WATER      0x9c4f
#define SE_PANT            0x9c55
#define SE_DIE             0x9c56
#define SE_CRY_ATTACK1     0x9c57               /* his voice at an attack, one of the two */
#define SE_CRY_ATTACK2     0x9c58
#define SE_CRY_STRONG      0x9c59               /* and at a strong one */
#define SE_HELD            0x9c5a               /* these up to HURT: see the PLAYER_SE_... of the same name in player.h */
#define SE_HURT_HARD       0x9c5d
#define SE_HURT_LIGHT      0x9c5e
#define SE_HURT_SUCKED     0x9c5f
#define SE_HURT            0x9c60
#define SE_SWING_LIGHT     0x9c61               /* a weapon goes through the air: knife, bottle, wooden club */
#define SE_SWING_PIPE      0x9c62               /* pipe, bat, pick */
#define SE_SWING_GOLF_CLUB 0x9c63               /* golf clubs, scoop, hatchet */
#define SE_WEAPON_BREAKS   0x9c64
#define SE_BOTTLE_BREAKS   0x9c65
#define SE_STUN_GUN        0x9c66
#define SE_STUN_GUN_READY  0x9c67
#define SE_PISTOL_SILVER   0x9c69               /* the handgun with a silver bullet */
#define SE_PISTOL_RELOAD   0x9c6a
#define SE_PISTOL_EMPTY    0x9c6b
#define SE_PISTOL_READY    0x9c6c
#define SE_REVOLVER_RELOAD 0x9c6e
#define SE_FALL            0x9c74
#define SE_EQUIP           0xa474               /* he takes something in hand or puts it away */
#define SE_HELD_LOOP       0xa813               /* an enemy holds him by a foot, until he is free */
#define SE_HELD_HEART_LOOP 0xa814               /* a ghost has its hand in his chest, until he is free */
#define SE_SPEAR_PULL      0xc670
#define SE_SPEAR_STAB      0xc671

/* The index is what the floor or the wall is made of (sfMaphitMaterialType): nothing, concrete, earth, grass, iron, water, wood, carpet, wire
   netting, glass, curtain, flesh, rubble. 0: no sound. */
static int foot_se[13] = { 0, 0x9c4a, 0x9c4e, 0x9c4d, 0x9c4c, SE_STEP_WATER, 0x9c50, 0x9c51, 0x9c52, 0x9c53, 0, SE_STEP_FLESH, 0x9c54 };
/* his weapon hits a wall: the knife, the pick, and all the others */
static int wall_pipe_se[13] = { 0, 0x9c76, 0, 0, 0x9c77, 0, 0x9c78, 0x9c7b, 0x9c79, 0x9c77, 0x9c7b, SE_FLESH_PIPE, 0 };
static int wall_pick_se[13] = { 0, 0x9c7c, 0, 0, 0x9c7d, 0, 0x9c7e, 0x9c7b, 0x9c7f, 0x9c77, 0x9c81, SE_FLESH_PICK, 0 };
static int wall_knife_se[13] = { 0, 0x9c82, 0, 0, 0x9c83, 0, 0x9c84, 0x9c7b, 0x9c85, 0x9c77, 0x9c87, SE_FLESH_KNIFE, 0 };

/* the long sounds: number and slot; slot 0: it does not play. battle: the chainsaw while it runs, or the spray while he sprays. attack: the chainsaw
   at full power. damage: an enemy holds him. darea, "damage area": the curse. ORDER */
static int battle_no;
static int damage_no2;                          /* with damage_loop2: a second one that nothing starts */
static int battle_loop;
static int damage_loop;
static int damage_no;
static int darea_loop;
static int attack_no;
static struct {
    unsigned char r_foot;                       /* 00 1: the foot is on the floor */
    unsigned char l_foot;                       /* 01 */
    unsigned char tire;                         /* 02 frames until he may pant again */
    unsigned char die;                          /* 03 1: his last cry has been heard */
    unsigned char b_general;                    /* 04 1: a sound of PlayerSESetBattleGeneral has begun, and its cause still lasts */
    unsigned char b_g_val;                      /* 05 1: in this frame somebody has asked for one */
    unsigned char weapon;                       /* 06 WEAPON_SE_... that has begun; 0: none */
    unsigned char weapon_val;                   /* 07 1: in this frame PlayerSESetWeapon was asked */
    unsigned char wall;                         /* 08 1: this attack has hit a wall already */
    int weapon_slot;                            /* 0c not used */
    float player_pan;                           /* 10 where he is, seen from the camera: radians, 0 straight ahead */
    float player_vol;                           /* 14 0 to 1 */
    float gaoh_time;                            /* 18 set to 2 seconds when the curse begins, and counted down; nobody asks for it */
} flags;
static int darea_no;
static int attack_loop;
static int damage_loop2;

static void set_attack_loop_se(int no);

/* Plays a sound at his place. vol: 0 to 1. Returns its slot; 0 if nothing plays or he is to be silent, -1 if sound is off or no slot
   is free. */
// XBOX 0x00134250 PC 0x00535540
static int se_call_player(int no, float vol)
{
    float vol_ls02;

    if (PlayerUIMotion() && no != SE_SPEAR_PULL && no != SE_SPEAR_STAB) return 0;
    if (gamew.stage == GAME_STAGE_LAST && gamew.scene == SCENE_LS02_CHAMBER) {   /* the same as below: neither of the two is ever above 1 */
        vol_ls02 = flags.player_vol * vol;
        if (vol_ls02 > 1.0f) vol_ls02 = 1.0f;
        return sfSeCallEx(no, vol_ls02, flags.player_pan, 0, 1);
    }
    return sfSeCallEx(no, flags.player_vol * vol, flags.player_pan, 0, 1);
}

/* Plays a sound at the worst place of the curse. The direction and the distance worked out here are not used:
   sfSePosCallEx does that itself. If no place reaches him pos stays without a value, but nobody asks then. The name is ours. */
// XBOX 0x001342f0
static int se_call_curse(int no, float vol)
{
    sgVec4 pos;
    float d_pan;

    if (PlayerCurseGetMaxSpot(pos)) {
        sgVec4 cam_Z;
        sgVec4 cam_pos;
        sgVec4 vec;
        float at1, at2;
        float dist;
        sfCameraGetDirZ(cam_Z);
        sfCameraGetPos(cam_pos);
        sgVectorSub(vec, pos, cam_pos);
        at1 = sgMathAtan2F(cam_Z[0], cam_Z[2]);
        at2 = sgMathAtan2F(vec[0], vec[2]);
        d_pan = sgMathAngleRegulateF(at2 - at1);
        dist = sgMathSqrtF(vec[0] * vec[0] + vec[1] * vec[1] + vec[2] * vec[2]);
    }
    return sfSePosCallEx(no, vol, pos, 0, 0, METER(20.0f), 1);
}

/* The same for the hum that plays already: it goes with the worst place. d_pan and dist are never read here either. */
// XBOX 0x001343d0 PC 0x005355e0
static void change_curse(void)
{
    sgVec4 pos;
    float d_pan;
    int no = darea_no;

    if (PlayerCurseGetMaxSpot(pos)) {
        sgVec4 cam_Z;
        sgVec4 cam_pos;
        sgVec4 vec;
        float at1, at2;
        float dist;
        sfCameraGetDirZ(cam_Z);
        sfCameraGetPos(cam_pos);
        sgVectorSub(vec, pos, cam_pos);
        at1 = sgMathAtan2F(cam_Z[0], cam_Z[2]);
        at2 = sgMathAtan2F(vec[0], vec[2]);
        d_pan = sgMathAngleRegulateF(at2 - at1);
        dist = sgMathSqrtF(vec[0] * vec[0] + vec[1] * vec[1] + vec[2] * vec[2]);
    }
    sfSePosChangeEx(no, 1.0f, pos, 0, 0, METER(20.0f), darea_loop);
}

/* Once a frame outside the flat: direction and volume for all his sounds, by the camera, and the long ones that play already follow. He is heard at
   full volume up to 5 m from the camera, and from there on less and less until 20 m, in the last stage 55 m. In room 302 and in the tunnel this is
   called only when a scene begins and when he dies. */
// XBOX 0x00135790 PC 0x00536ba0
void PlayerSESetPan(void)
{
    _PLAYER_WORK *p = &playerw[0];
    sgVec4 cam_Z;
    sgVec4 cam_pos;
    sgVec4 p_vec;
    float rot;
    float vol;
    float dist;

    sfCameraGetDirZ(cam_Z);
    sfCameraGetPos(cam_pos);
    sgVectorSub(p_vec, p->v_pos, cam_pos);

    {                                           /* the direction: his place in the camera's own space */
        sgVec4 pos_tmp;
        sgMat4 wv_mat;
        sgVector3Copy(pos_tmp, p->v_pos);
        pos_tmp[3] = 1.0f;
        sgMatrixInverse(wv_mat, gamew.current_camera_mtx);
        sgMatrixMulVector(pos_tmp, wv_mat, pos_tmp);
        rot = sgMathAtanV(pos_tmp);
    }

    dist = sgMathSqrtF(p_vec[0] * p_vec[0] + p_vec[1] * p_vec[1] + p_vec[2] * p_vec[2]);
    if (dist < METER(5.0f)) {
        vol = 1.0f;
    } else if (gamew.stage != GAME_STAGE_LAST) {
        vol = (METER(15.0f) - (dist - METER(5.0f))) / METER(15.0f);
        if (vol < 0.0f) vol = 0.0f;
    } else {
        vol = (METER(50.0f) - (dist - METER(5.0f))) / METER(50.0f);
        if (vol < 0.0f) vol = 0.0f;
    }
    flags.player_pan = rot;
    flags.player_vol = vol;

    if (damage_loop) sfSeChangeEx(damage_no, vol, rot, 0, damage_loop);
    if (damage_loop2) sfSeChangeEx(damage_no2, vol, rot, 0, damage_loop2);
    if (battle_loop) sfSeChangeEx(battle_no, vol, rot, 0, battle_loop);
    if (attack_loop) sfSeChangeEx(attack_no, vol, rot, 0, attack_loop);

    /* the hum of the curse; it begins again here if an event had stopped it */
    if (darea_loop) change_curse();
    else if (PlayerCurseGetDamageTotal() > 0.0f) PlayerSESetDamageArea(PLAYER_SE_CURSE, p);
}

/* The pad shakes as he strikes. The name is ours. */
// XBOX 0x001344c0
static void set_attack_vib(void)
{
    if (playerw[0].battle_stat == PB_STAT_STRONG_ATTACK) GamePadVibKindSet(PAD_VIB_STRONG_ATTACK);
    else GamePadVibKindSet(PAD_VIB_ATTACK);
}

/* Returns what the floor at pos is made of, looked for from half a meter above to half a meter below; MH_MATERIAL_MUON, no sound, if there is
   none. */
// XBOX 0x001344e0 PC 0x005356e0
static sfMaphitMaterialType foot_pol_check(float *pos)
{
    sgPolygon *pol;
    sgLine line;
    sfMaphitMaterialType ret;

    sgVectorCopy(line.start, pos);
    sgVectorCopy(line.end, pos);
    line.start[1] -= METER(0.5f);
    line.end[1] += METER(0.5f);
    pol = sfMaphitHybTestLineFrontHit(&line);
    if (pol) ret = sfMaphitPolygonMaterial(pol);
    else ret = MH_MATERIAL_MUON;
    return ret;
}

/* When a scene begins. Both feet are on the floor, so that nobody hears a step before he moves. */
// XBOX 0x001359a0 PC 0x00536dc0
void PlayerSEInit(void)
{
    sgQzero(&flags, sizeof(flags));
    flags.r_foot = 1;
    flags.l_foot = 1;
    damage_loop = 0;
    damage_no = 0;
    damage_loop2 = 0;
    damage_no2 = 0;
    battle_loop = 0;
    battle_no = 0;
    attack_loop = 0;
    attack_no = 0;
    darea_loop = 0;
    darea_no = 0;
    PlayerSESetPan();
    flags.gaoh_time = 0.0f;
}

/* the height at which his model stands */
static __inline float player_height(void)
{
    sgVec4 trs;
    sfCharacterGetTrans(playerw[0].obj, trs);
    return trs[1];
}

/* His steps: once a frame, when his motion has moved on. A step is heard when the toes of a foot come nearer than 4.5 cm to the floor. If both feet
   come down in the same frame there is one sound. The floor decides which. */
// XBOX 0x00134550 PC 0x00535760
void PlayerSESetFoot(_PLAYER_WORK *p)
{
    sgBone *bone;
    sgVec4 pos;
    float height_r;
    float check_r;
    float height_l;
    int f;
    sgVec4 eff_pos;
    PlayerUIWork *ui_work;
    sfMaphitMaterialType mtr;

    ui_work = PlayerUIGet();
    f = 0;
    mtr = MH_MATERIAL_MUON;

    /* the finishing attack: the right foot counts as down from 14 cm on. Probably because it comes down on the enemy, not on the floor */
    if (p->battle_stat == PB_STAT_FINISH || p->battle_stat == PB_STAT_FINISH_FROM_NONE) check_r = 28.0f;
    else check_r = 9.0f;

    bone = sfCharacterBone(p->obj, PLAYER_BONE_TOE_R);
    sgBoneGetAbsTrans(bone, pos);
    height_r = player_height() - pos[1];
    if (height_r < check_r) {
        if (!flags.r_foot) {
            sgBone *f_bone;
            f = 1;
            f_bone = sfCharacterBone(p->obj, PLAYER_BONE_ANKLE_R);
            sgBoneGetAbsTrans(f_bone, eff_pos);
            eff_pos[1] = pos[1];
            mtr = foot_pol_check(pos);
        }
        flags.r_foot = 1;
    } else {
        flags.r_foot = 0;
    }

    bone = sfCharacterBone(p->obj, PLAYER_BONE_TOE_L);
    sgBoneGetAbsTrans(bone, pos);
    height_l = player_height() - pos[1];
    if (height_l < 9.0f) {
        if (!flags.l_foot) {
            sgBone *f_bone;
            f = 1;
            f_bone = sfCharacterBone(p->obj, PLAYER_BONE_ANKLE_L);
            sgBoneGetAbsTrans(f_bone, eff_pos);
            eff_pos[1] = pos[1];
            mtr = foot_pol_check(pos);
        }
        flags.l_foot = 1;
    } else {
        flags.l_foot = 0;
    }

    if (f && gamew.stage == GAME_STAGE_HOSPITAL && gamew.scene == SCENE_HS12_FLESH_FLOOR) {
        /* A floor of flesh: at each step his motion nearly stops and gets back to its speed within 19 frames (hit_reduce); PlayerUISet makes his way
           shorter with it. anim_speed is lost while he walks: battle_anotherworld writes its own over it, still in this frame. */
        se_call_player(SE_STEP_FLESH, 1.0f);
        if (p->battle_stat == PB_STAT_NONE) {
            p->hit_reduce = 20.0f;
            if (ui_work->move > 0.0f) p->anim_speed = 0.3f;
        }
    } else if (f && mtr) {
        if (gamew.stage == GAME_STAGE_WATER
            && (gamew.scene == SCENE_MZ01_CORRIDOR_1F || gamew.scene == SCENE_MZ11_CORRIDOR_2F || gamew.scene == SCENE_MZ21_CORRIDOR_3F)
            && GameWaterIsFloorWet(gamew.scene)) {
            float speed;                        /* in a second */
            sgVec4 sb;
            float fps;

            se_call_player(SE_STEP_WATER, 1.0f);
            sgVector3Sub(sb, p->v_pos, p->prev_pos);
            sb[1] = 0.0f;
            fps = itof(sfSysEnvFPS());
            speed = sgVector3Length(sb) * fps;
            FallWaterParticle_WalkSplash(eff_pos, speed, p->v_rot[1], 55.0f);
        } else {
            if (foot_se[mtr]) se_call_player(foot_se[mtr], 1.0f);
        }
    }
}

/* He pants, once in 41 frames. Called in every frame in which he rests and is tired; in the others PlayerSEResetTire: the time runs on
   there too. It is hard to hear: 15 of 127 in sound_tables.h, less than any other effect. */
// XBOX 0x001348c0 PC 0x00535ab0
void PlayerSESetTire(void)
{
    if (!flags.tire) {
        se_call_player(SE_PANT, 1.0f);
        flags.tire = sfSysEnvFPS() * 40 / 30;
    } else {
        flags.tire--;
        if (flags.tire <= 0) flags.tire = 0;
    }
}

// XBOX 0x00134970 PC 0x00535b70
void PlayerSEResetTire(void)
{
    if (flags.tire) flags.tire--;
    if (flags.tire <= 0) flags.tire = 0;
}

/* His last cry, once in a scene. */
// XBOX 0x00134990 PC 0x00535b90
void PlayerSESetDie(void)
{
    if (!flags.die) {
        se_call_player(SE_DIE, 1.0f);
        flags.die = 1;
    }
}

// XBOX 0x00134a10 PC 0x00535c20
static void set_damage_loop_se(int no)
{
    if (damage_loop) sfSeStop(damage_no, damage_loop);
    damage_no = no;
    damage_loop = se_call_player(no, 1.0f);
}

// XBOX 0x00134a50 PC 0x00535c60
static void set_darea_loop_se(int no)
{
    if (darea_loop) sfSeStop(darea_no, darea_loop);
    darea_no = no;
    darea_loop = se_call_curse(no, 1.0f);
}

// XBOX 0x00134a90 PC 0x00535d80
void PlayerSEStopDamageLoop(void)
{
    if (damage_loop) sfSeStop(damage_no, damage_loop);
    if (damage_loop2) sfSeStop(damage_no2, damage_loop2);
    damage_no = 0;
    damage_loop = 0;
    damage_no2 = 0;
    damage_loop2 = 0;
}

// XBOX 0x00134ae0 PC 0x00535dd0
void PlayerSEStopDareaLoop(void)
{
    if (darea_loop) sfSeStop(darea_no, darea_loop);
    darea_no = 0;
    darea_loop = 0;
}

/* The curse begins to work on him. In room 302 darea_loop stays 0: the sound there ends by itself. The parameters are those of
   PlayerSESetBattleGeneral, which does the same for PLAYER_SE_CURSE, and do nothing. */
// XBOX 0x00134b10 PC 0x00535e00
void PlayerSESetDamageArea(int type, _PLAYER_WORK *p)
{
    if (!darea_loop) {
        if (gamew.stage == GAME_STAGE_3LDK) se_call_curse(SE_CURSE_3LDK, 1.0f);
        else set_darea_loop_se(SE_CURSE);
        flags.gaoh_time = 2.0f;
    }
}

/* What happens to him. type: PLAYER_SE_... However many frames in a row it is asked for, it begins only in the first. It can be heard
   again only after a frame in which nobody asked for anything. Until then no other type is heard either: b_general does not say which one it is.
   Of two that are asked for in the same frame the first counts. */
// XBOX 0x00135a00 PC 0x00536e20
void PlayerSESetBattleGeneral(int type, _PLAYER_WORK *p)
{
    if (flags.b_g_val) return;
    flags.b_g_val = 1;
    if (flags.b_general) return;
    flags.b_general = 1;

    switch (type) {
    default:
        flags.b_general = 0;
        break;
    case PLAYER_SE_GUN_EMPTY:
        if (p->weapon_kind == ITEM_HANDGUN) se_call_player(SE_PISTOL_EMPTY, 1.0f);      /* the empty revolver makes no sound */
        break;
    case PLAYER_SE_RELOAD:
        if (p->weapon_kind == ITEM_HANDGUN) se_call_player(SE_PISTOL_RELOAD, 1.0f);
        else se_call_player(SE_REVOLVER_RELOAD, 1.0f);
        break;
    case PLAYER_SE_HELD:                        /* a cry, and then the long sound until he is free */
        se_call_player(SE_HELD, 1.0f);
        set_damage_loop_se(SE_HELD_LOOP);
        GamePadVibKindSet(PAD_VIB_HURT);
        break;
    case PLAYER_SE_HELD_HEART:
        set_damage_loop_se(SE_HELD_HEART_LOOP);
        GamePadVibKindSet(PAD_VIB_HURT);
        break;
    case PLAYER_SE_HELD_PICKGIRL:
        set_damage_loop_se(SE_HELD_HEART_LOOP);
        GamePadVibKindSet(PAD_VIB_HURT);
        break;
    case PLAYER_SE_HURT_LIGHT:
        se_call_player(SE_HURT_LIGHT, 1.0f);
        GamePadVibKindSet(PAD_VIB_HURT);
        break;
    case PLAYER_SE_HURT_SUCKED:
        se_call_player(SE_HURT_SUCKED, 1.0f);
        GamePadVibKindSet(PAD_VIB_HURT);
        break;
    case PLAYER_SE_HURT:
        se_call_player(SE_HURT, 1.0f);
        GamePadVibKindSet(PAD_VIB_HURT);
        break;
    case 9:                                     /* nobody asks for this one */
        se_call_player(0x9c73, 1.0f);
        GamePadVibKindSet(PAD_VIB_HURT);
        break;
    case PLAYER_SE_FALL:
        se_call_player(SE_FALL, 1.0f);
        GamePadVibKindSet(PAD_VIB_HURT);
        break;
    case 0xb:                                   /* nor for this */
        se_call_player(0x9c75, 1.0f);
        GamePadVibKindSet(PAD_VIB_HURT);
        break;
    case PLAYER_SE_HURT_HARD:
        se_call_player(SE_HURT_HARD, 1.0f);
        GamePadVibKindSet(PAD_VIB_HURT);
        break;
    case PLAYER_SE_BOTTLE_BREAKS:
        se_call_player(SE_BOTTLE_BREAKS, 1.0f);
        break;
    case PLAYER_SE_WEAPON_BREAKS:
        se_call_player(SE_WEAPON_BREAKS, 1.0f);
        break;
    case PLAYER_SE_FINISH:                      /* only the pad shakes */
        GamePadVibKindSet(PAD_VIB_FINISH_START);
        break;
    case PLAYER_SE_CHANGE:
        sfSeCallEx(SE_EQUIP, 1.0f, 0.0f, 0, 1);
        break;
    case PLAYER_SE_CURSE:
        if (!darea_loop) {
            if (gamew.stage == GAME_STAGE_3LDK) se_call_curse(SE_CURSE_3LDK, 1.0f);
            else set_darea_loop_se(SE_CURSE);
            flags.gaoh_time = 2.0f;
        }
        break;
    case PLAYER_SE_CRAWL:
        sfSeCallEx(SE_CRAWL, 1.0f, 0.0f, 0, 1);
        break;
    case PLAYER_SE_SPEAR_PULL:
        se_call_player(SE_SPEAR_PULL, 1.0f);
        break;
    case PLAYER_SE_SPEAR_STAB:
        se_call_player(SE_SPEAR_STAB, 1.0f);
        break;
    case PLAYER_SE_CANDLE_FAILS:
        sfSeCallEx(SE_CANCEL, 1.0f, 0.0f, 0, 1);
        break;
    case PLAYER_SE_CANDLE_SET:
        if (gamew.stage == GAME_STAGE_3LDK) sfSeCallEx(SE_CANDLE_SET, 1.0f, 0.0f, 0, 1);
        else se_call_player(SE_CANDLE_SET, 1.0f);
        break;
    case PLAYER_SE_CHAINSAW:
        set_attack_loop_se(SE_CHAINSAW_ATTACK);
        break;
    }
}

/* Once a frame, at the end of PlayerBattleMain: if nobody has asked for a sound since the last time, the next one may begin. */
// XBOX 0x00134b80 PC 0x00535f40
void PlayerSEPostBattleGeneral(void)
{
    if (!flags.b_g_val) flags.b_general = 0;
    flags.b_g_val = 0;
    flags.gaoh_time -= sfSysEnvSPF();
    if (flags.gaoh_time < 0.0f) flags.gaoh_time = 0.0f;
}

// XBOX 0x00134bc0 PC 0x00535f80
static void set_battle_loop_se(int no)
{
    if (battle_loop) sfSeStop(battle_no, battle_loop);
    battle_no = no;
    battle_loop = se_call_player(no, 1.0f);
}

// XBOX 0x00134c00 PC 0x00535fc0
static void set_attack_loop_se(int no)
{
    if (attack_loop) sfSeStop(attack_no, attack_loop);
    attack_no = no;
    attack_loop = se_call_player(no, 1.0f);
}

// XBOX 0x00134c40 PC 0x00536000
void PlayerSEStopBattleLoop(void)
{
    if (battle_loop) sfSeStop(battle_no, battle_loop);
    battle_no = 0;
    battle_loop = 0;
}

// XBOX 0x00134c70 PC 0x00536030
void PlayerSEStopAttackLoop(void)
{
    if (attack_loop) sfSeStop(attack_no, attack_loop);
    attack_no = 0;
    attack_loop = 0;
}

/* The sound of raising his weapon. Returns 0 if this weapon has none. */
// XBOX 0x00134ca0 PC 0x00536060
static int set_ready_se(_PLAYER_WORK *p)
{
    int ret;

    switch (p->weapon_kind) {
    default:
        ret = 0;
        break;
    case ITEM_STUN_GUN:
        se_call_player(SE_STUN_GUN_READY, 1.0f);
        ret = 1;
        break;
    case ITEM_HANDGUN:
        se_call_player(SE_PISTOL_READY, 1.0f);
        ret = 1;
        break;
    case ITEM_REVOLVER:
        se_call_player(SE_REVOLVER_READY, 1.0f);
        ret = 1;
        break;
    case ITEM_CHAIN_SAW:
        set_battle_loop_se(SE_CHAINSAW_IDLE);
        ret = 1;
        break;
    }
    return ret;
}

/* His voice at an attack: always at a strong one. At others one of two cries in 2 of `feed` attacks, with feed 3 so in two of three (on the PC in
   every one, because its random number % 3 is never 2). */
// XBOX 0x00134e70 PC 0x00536250
static void se_call_swing(_PLAYER_WORK *p, int feed)
{
    int r;

    if (p->battle_stat == PB_STAT_STRONG_ATTACK) {
        se_call_player(SE_CRY_STRONG, 1.0f);
    } else {
        r = sgMathRandI() % feed;
        if (r == 0) se_call_player(SE_CRY_ATTACK1, 0.8f);
        else if (r == 1) se_call_player(SE_CRY_ATTACK2, 0.8f);
    }
}

/* The sound of an attack: the shot, or the weapon going through the air, and his voice, more often the heavier it is. mode, a WEAPON_MODE_..., is
   not used. */
// XBOX 0x00135040 PC 0x00536430
static void set_attack_se(int mode, _PLAYER_WORK *p)
{
    GameItem item = p->weapon_kind;

    if (item == ITEM_HANDGUN) {
        if (player_battle_work.bullet == ITEM_SILVER_BULLET) se_call_player(SE_PISTOL_SILVER, 1.0f);
        else se_call_player(SE_PISTOL, 1.0f);
        GamePadVibKindSet(PAD_VIB_SHOT);
    } else if (item == ITEM_REVOLVER) {
        se_call_player(SE_REVOLVER, 1.0f);
        GamePadVibKindSet(PAD_VIB_SHOT);
    } else if (item == ITEM_IRON_PIPE || item == ITEM_METAL_BAT || item == ITEM_PICK_OF_DESPAIR) {
        se_call_player(SE_SWING_PIPE, 1.0f);
        if (item == ITEM_PICK_OF_DESPAIR) se_call_swing(p, 3);
        else se_call_swing(p, 7);
        set_attack_vib();
    } else if (item == ITEM_CUTTER_KNIFE || item == ITEM_WINE_BOTTLE || item == ITEM_CLUB || item == ITEM_WINE_BOTTLE_BROKEN) {
        se_call_player(SE_SWING_LIGHT, 1.0f);
        se_call_swing(p, 7);
        set_attack_vib();
    } else if ((item >= ITEM_DRIVER && item <= ITEM_PUTTER) || item == ITEM_SCOOP || item == ITEM_RUSTY_HATCHET) {
        se_call_player(SE_SWING_GOLF_CLUB, 1.0f);
        if (item == ITEM_SCOOP || item == ITEM_RUSTY_HATCHET) se_call_swing(p, 5);
        else se_call_swing(p, 7);
        set_attack_vib();
    } else if (item == ITEM_STUN_GUN) {
        se_call_player(SE_STUN_GUN, 1.0f);
        set_attack_vib();
    } else if (item == ITEM_SPRAY) {
        set_battle_loop_se(SE_SPRAY);
    } else if (item == ITEM_CHAIN_SAW) {
        set_attack_loop_se(SE_CHAINSAW_ATTACK);
    }
}

/* What his weapon does. type: WEAPON_SE_... However many frames in a row it is asked for, it begins once. Another type begins at once; the same one
   again after another, or after a frame in which nobody asked (PlayerSECheckWeapon). */
// XBOX 0x00135500 PC 0x005368f0
void PlayerSESetWeapon(int type, _PLAYER_WORK *p)
{
    flags.weapon_val = 1;
    if (flags.weapon != type) {
        flags.weapon = type;
        switch (type) {
        default:
            flags.weapon = 0;
            break;
        case WEAPON_SE_READY:
            if (!set_ready_se(p)) flags.weapon = 0;
            break;
        case WEAPON_SE_NORMAL:
            set_attack_se(WEAPON_MODE_NORMAL, p);
            break;
        case WEAPON_SE_STRONG:
            set_attack_se(WEAPON_MODE_STRONG, p);
            break;
        case WEAPON_SE_END:
            if (p->weapon_kind != ITEM_CHAIN_SAW) {
                PlayerSEStopBattleLoop();
            } else {
                PlayerSEStopBattleLoop();
                se_call_player(SE_CHAINSAW_STOP, 1.0f);
            }
            break;
        case WEAPON_SE_OFF:
            PlayerSEStopBattleLoop();
            PlayerSEStopAttackLoop();
            break;
        }
    }
}

/* the pad shakes with the chainsaw, stronger at full power */
// XBOX 0x00135600 PC 0x00536a10
void PlayerSECheckChainsawVib(void)
{
    if (attack_loop) GamePadVibKindSet(PAD_VIB_CHAINSAW_ATTACK);
    else if (battle_loop) GamePadVibKindSet(PAD_VIB_CHAINSAW);
}

/* Once a frame, at the end of PlayerBattleMain: stops the long sounds that no longer fit. In PB_STAT_NONE both. While the weapon is raised
   but he does not attack, only the one of the attack; the chainsaw goes on running. */
// XBOX 0x00135630 PC 0x00536a40
void PlayerSECheckWeapon(_PLAYER_WORK *p)
{
    if (p->battle_stat == PB_STAT_NONE) {
        PlayerSEStopBattleLoop();
        PlayerSEStopAttackLoop();
    } else if (p->battle_stat <= PB_STAT_NEUTRAL || p->battle_stat > PB_STAT_FINISH_FROM_NONE) {
        PlayerSEStopAttackLoop();
    }

    if (!flags.weapon_val) flags.weapon = 0;
    flags.weapon_val = 0;
    if (p->weapon_kind == ITEM_CHAIN_SAW) PlayerSECheckChainsawVib();
}

/* His weapon has hit a wall: one sound for each attack; the next one begins with PlayerSEResetWall. */
// XBOX 0x00135700 PC 0x00536b10
void PlayerSESetWall(sfMaphitMaterialType mtr, _PLAYER_WORK *p)
{
    int *seno;
    int se_id;

    if (!flags.wall) {
        if (p->weapon_kind == ITEM_CUTTER_KNIFE) seno = wall_knife_se;
        else if (p->weapon_kind == ITEM_PICK_OF_DESPAIR) seno = wall_pick_se;
        else seno = wall_pipe_se;
        se_id = seno[mtr];
        if (se_id) {
            se_call_player(se_id, 1.0f);
            flags.wall = 1;
        }
    }
}

// XBOX 0x00135750 PC 0x00536b60
void PlayerSEResetWall(void) { flags.wall = 0; }

/* Once a frame: keeps _PLAYER_WORK.enemy_near, whether enemies are near. While it is 1 the music shows its "page" for enemies (sdGetBgmPage in
   sd_track.c). expect_dull_motion in player_battle.c asks for it too. */
// XBOX 0x00135760 PC 0x00536b70
void PlayerSoundSetPage(void)
{
    _PLAYER_WORK *p = &playerw[0];

    if (p->enemy_near) {
        if (!PlayerBattleSearchNearEnemies()) p->enemy_near = 0;
    } else {
        if (PlayerBattleSearchNearEnemies()) p->enemy_near = 1;
    }
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
