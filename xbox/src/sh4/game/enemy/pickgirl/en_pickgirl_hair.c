/* sh4/game/enemy/pickgirl/en_pickgirl_hair.c: the long hair of the ghost PICKGIRL, type 0. Four lines of bones that fall, are held together by their
   lengths and kept out of the body and the floor. A line may also reach for a place in the world: so she catches the player (set_confront_target in
   en_pickgirl.c).

   EnemyPickgirlHairMove moves the bones once in a frame, and EnemyPickgirlHairRestore puts them back there each time the ghost's animation has moved
   them. Type 1 has no hair: all functions from EnemyPickgirlHairDeleteWork on do nothing if they are given 0. */
#include "en_pickgirl.h"

typedef struct {                            /* for one call of EnemyPickgirlHairMove */
    float crot[4];                          /* 00 the ghost's rotation */
    float rrot[4];                          /* 10 the opposite of it. Both are filled in, but nothing uses them */
    sfObj *obj;                             /* 20 */
    float floor_height;                     /* 24 of the floor under her, in the world */
} EnemyPickgirlHairObjData;                 /* 0x28 bytes (the PC version allocates 0x30) */
typedef struct {                            /* a capsule on a bone of her body */
    int bone_name;                          /* 00 */
    float pos1[3];                          /* 04 */
    float pos2[3];                          /* 10 */
    float radius;                           /* 1c */
} EnemyPickgirlLocalHit;                    /* 0x20 bytes */

static EnemyPickgirlHairSkeleton pickgirl_hair_bone_bkr[6] = {
    { 0x1a, 10.0f, 40.0f }, { 0x20, 10.0f, 38.0f }, { 0x26, 10.0f, 36.0f }, { 0x34, 10.0f, 34.0f }, { 0x42, 10.0f, 32.0f },
    { 0x50, 10.0f, 30.0f }
};
static EnemyPickgirlHairSkeleton pickgirl_hair_bone_bkl[6] = {
    { 0x19, 10.0f, 40.0f }, { 0x1f, 10.0f, 38.0f }, { 0x25, 10.0f, 36.0f }, { 0x33, 10.0f, 34.0f }, { 0x41, 10.0f, 32.0f },
    { 0x4f, 10.0f, 30.0f }
};
static EnemyPickgirlHairSkeleton pickgirl_hair_bone_fkr[8] = {
    { 0x1c, 10.0f, 40.0f }, { 0x22, 10.0f, 36.0f }, { 0x28, 10.0f, 32.0f }, { 0x36, 10.0f, 28.0f }, { 0x44, 10.0f, 26.0f },
    { 0x52, 10.0f, 24.0f }, { 0x54, 10.0f, 22.0f }, { 0x56, 10.0f, 20.0f }
};
static EnemyPickgirlHairSkeleton pickgirl_hair_bone_fkl[8] = {
    { 0x1b, 10.0f, 40.0f }, { 0x21, 10.0f, 36.0f }, { 0x27, 10.0f, 32.0f }, { 0x35, 10.0f, 28.0f }, { 0x43, 10.0f, 26.0f },
    { 0x51, 10.0f, 24.0f }, { 0x53, 10.0f, 22.0f }, { 0x55, 10.0f, 20.0f }
};
static EnemyPickgirlHairList pickgirl_hair[PICKGIRL_HAIR_LINES] = {
    { pickgirl_hair_bone_bkr, 6 }, { pickgirl_hair_bone_bkl, 6 }, { pickgirl_hair_bone_fkr, 8 }, { pickgirl_hair_bone_fkl, 8 }
};
static EnemyPickgirlLocalHit pickgirl_localhit[11] = {
    { 9, { 0.0f, -30.0f, -10.0f }, { 0.0f, 40.0f, 20.0f }, 20.0f },
    { 12, { -8.0f, 0.0f, -4.0f }, { 24.0f, 0.0f, -4.0f }, 10.0f },
    { 17, { 8.0f, 0.0f, -4.0f }, { -24.0f, 0.0f, -4.0f }, 10.0f },
    { 13, { 0.0f, 0.0f, 0.0f }, { 50.0f, 0.0f, -4.0f }, 10.0f },
    { 18, { 0.0f, 0.0f, 0.0f }, { -50.0f, 0.0f, -4.0f }, 10.0f },
    { 14, { 0.0f, 0.0f, 0.0f }, { 50.0f, 0.0f, 6.0f }, 10.0f },
    { 19, { 0.0f, 0.0f, 0.0f }, { -50.0f, 0.0f, 6.0f }, 10.0f },
    { 2, { 0.0f, 0.0f, 0.0f }, { 0.0f, 80.0f, 2.0f }, 10.0f },
    { 5, { 0.0f, 0.0f, 0.0f }, { 0.0f, 80.0f, 2.0f }, 10.0f },
    { 3, { 0.0f, 0.0f, 0.0f }, { 0.0f, 80.0f, -6.0f }, 10.0f },
    { 6, { 0.0f, 0.0f, 0.0f }, { 0.0f, 80.0f, -6.0f }, 10.0f }
};
static sgVec4 pickgirl_hair_target_pos[PICKGIRL_HAIR_LINES];        /* one for each line; all such ghosts share them */
static int pickgirl_hair_move_mode;         /* EnemyPickgirlHairWork.move_mode of the line that is moved now */

/* The hair's memory lies in obj itself; what does not fit goes into further objects. Returns 0 if there is none left. */
// XBOX 0x000bd050 PC 0x004b8800
static EnemyPickgirlHairObjWork *make_work(sfObj *obj, sfObj *obj2, EnemyPickgirlHairList *phl, int num)
{
    EnemyPickgirlHairObjWork *phow;
    EnemyPickgirlHairWork *ehw;
    sfObj *tobj;
    int i, s;

    phow = EnemyObjWorkAllocateDirect(obj, sizeof(EnemyPickgirlHairObjWork));
    phow->myobj = obj;
    phow->spare_obj = obj2;
    phow->hair_work = EnemyObjWorkAllocateDirect(obj, num * sizeof(EnemyPickgirlHairWork));
    phow->lines = num;
    ehw = phow->hair_work;
    obj->work_pt1 = 0;
    tobj = obj;
    for (i = 0; i < num; i++, ehw++) {
        ehw->hair_list = &phl[i];
        s = phl[i].data_number * sizeof(EnemyPickgirlHairData);
        if (!EnemyObjWorkRestCheck(tobj, s)) {
            sfObj *nobj = EnemySubObjAllocate();
            if (!nobj) {
                tobj = (sfObj *)obj->work_pt1;
                while (tobj) {
                    nobj = (sfObj *)tobj->work_pt1;
                    EnemySubObjDestruct(tobj);
                    tobj = nobj;
                }
                return 0;
            }
            tobj->work_pt1 = (sfWork *)nobj;
            nobj->work_pt1 = 0;
            tobj = nobj;
        }
        ehw->data_list = EnemyObjWorkAllocateDirect(tobj, s);
    }
    return phow;
}

// XBOX 0x000bd150 PC 0x004b8900
static EnemyLocalHitWork *make_localhit(sfObj *obj, EnemyPickgirlLocalHit *plh, int num)
{
    EnemyLocalHitWork *plhw;
    sgBone *bone;
    sgVec4 pos1, pos2;
    int i, id;

    plhw = EnemyLocalHitWorkNew(obj);
    if (!plhw) return 0;
    for (i = 0; i < num; i++, plh++) {
        id = EnemyLocalHitCapsuleNew(plhw);
        if (!id) break;
        bone = EnemyObjGetCharaBone(obj, plh->bone_name);
        sgVector3CopyW0(pos1, plh->pos1);
        sgVector3CopyW0(pos2, plh->pos2);
        EnemyLocalHitCapsuleSet(plhw, id, bone, pos1, pos2, plh->radius);
    }
    return plhw;
}

/* Makes the hair for the ghost obj: the same model twice, hung on the ghost's root and moved by its animation. Returns 0 if there are no objects
   left; if only the memory is missing (make_work), the two objects stay behind. */
// XBOX 0x000bd230 PC 0x004b89e0
EnemyPickgirlHairObjWork *EnemyPickgirlHairMakeWork(sfObj *obj)
{
    sfObj *myobj, *myobj2;
    EnemyPickgirlHairObjWork *phow;
    sfCharacter *chara, *chara2, *pchara;
    int type;

    myobj = EnemyMakeNewObj(0, 0, EnemyObjCharaPos(obj), EnemyObjCharaAngle(obj), 0, 0, 0, 0, 0);
    if (!myobj) return 0;
    myobj2 = EnemyMakeNewObj(0, 0, EnemyObjCharaPos(obj), EnemyObjCharaAngle(obj), 0, 0, 0, 0, 0);
    if (!myobj2) {
        EnemyDeleteObj(myobj);
        return 0;
    }
    /* never: the second object always lies behind the first. Probably meant so that the hair is drawn before its depth is written */
    if (myobj2 < myobj) {
        sfObj *tmp = myobj;
        myobj = myobj2;
        myobj2 = tmp;
    }
    EnemyObjConstruct(myobj, ENEMY_KIND_PICKGIRL);
    EnemyObjConstruct(myobj2, ENEMY_KIND_PICKGIRL);
    type = EnemyObjType(obj) + PICKGIRL_MODEL_HAIR;
    EnemyObjCharaConstruct(myobj, type, type);
    EnemyObjCharaConstruct(myobj2, type, type);
    chara = EnemyObjChara(myobj);
    chara2 = EnemyObjChara(myobj2);
    pchara = EnemyObjChara(obj);
    sgBoneSetParent(&chara->root, &pchara->root);
    sgBoneSetLocalTrans(&chara->root, sg_vector_zero);
    sgBoneSetLocalRot(&chara->root, sg_vector_unit_w);
    sfCharacterSetAnime(chara, EnemyObjCharaAnime(obj));
    sgBoneSetParent(&chara2->root, &pchara->root);
    sgBoneSetLocalTrans(&chara2->root, sg_vector_zero);
    sgBoneSetLocalRot(&chara2->root, sg_vector_unit_w);
    sfCharacterSetAnime(chara2, EnemyObjCharaAnime(obj));
    phow = make_work(myobj, myobj2, pickgirl_hair, PICKGIRL_HAIR_LINES);
    if (phow) {
        phow->parent = obj;
        phow->local_hit = make_localhit(myobj, pickgirl_localhit, 11);
    }
    return phow;
}

// XBOX 0x000bd3a0 PC 0x004b8b60
void EnemyPickgirlHairDeleteWork(EnemyPickgirlHairObjWork *phow)
{
    sfObj *obj, *nobj;

    if (!phow) return;
    EnemyLocalHitWorkDelete(phow->local_hit);
    sfCharacterDestruct(EnemyObjChara(phow->spare_obj));
    EnemyDeleteObj(phow->spare_obj);
    obj = phow->myobj;
    sfCharacterDestruct(EnemyObjChara(obj));
    obj = (sfObj *)obj->work_pt1;
    while (obj) {
        nobj = (sfObj *)obj->work_pt1;
        EnemySubObjDestruct(obj);
        obj = nobj;
    }
    EnemyDeleteObj(phow->myobj);
}

// XBOX 0x000bd420 PC 0x004b8be0
void EnemyPickgirlHairDraw(EnemyPickgirlHairObjWork *phow)
{
    if (!phow) return;
    EnemyObjCharaDrawReverse(phow->myobj);
    EnemyObjCharaDrawZBufferOnly(phow->spare_obj);
}

// XBOX 0x000bd450 PC 0x004b8c10
void EnemyPickgirlHairHidden(EnemyPickgirlHairObjWork *phow)
{
    if (!phow) return;
    EnemyObjCharaErase(phow->myobj);
    EnemyObjCharaErase(phow->spare_obj);
}

/* Another animation can bring another skeleton: the hair takes over the ghost's. */
// XBOX 0x000bd480 PC 0x004b8c40
void EnemyPickgirlHairAnimeChange(EnemyPickgirlHairObjWork *phow)
{
    sfObj *obj, *pobj;

    if (!phow) return;
    obj = phow->myobj;
    pobj = phow->parent;
    sfCharacterSetAnime(EnemyObjChara(obj), EnemyObjCharaAnime(pobj));
    obj = phow->spare_obj;
    sfCharacterSetAnime(EnemyObjChara(obj), EnemyObjCharaAnime(pobj));
}

// XBOX 0x000bd4d0 PC 0x004b8c90
void EnemyPickgirlHairReset(EnemyPickgirlHairObjWork *phow)
{
    EnemyPickgirlHairWork *ehw;
    EnemyPickgirlHairData *ehd;
    sgVec4 pos;
    float *rot;
    int i, j, m;

    if (!phow) return;
    ehw = phow->hair_work;
    rot = EnemyObjCharaRot(phow->myobj);
    for (i = 0; i < phow->lines; i++, ehw++) {
        m = ehw->hair_list->data_number;
        ehd = ehw->data_list;
        for (j = 0; j < m; j++, ehd++) {
            EnemyObjGetCharaBonePos(phow->myobj, ehw->hair_list->data_address[j].bone_name, pos);
            sgVector3CopyXYZ(ehd->pos, pos);
            sgVectorCopyInline(ehd->rot, rot);
            sgVector3CopyXYZ(ehd->move, sg_vector_zero);
        }
    }
}

// XBOX 0x000bd600 PC 0x004b8db0
void EnemyPickgirlHairSetTarget(EnemyPickgirlHairObjWork *phow, int num, float *pos)
{
    if (!phow) return;
    if (num < 0 || num >= phow->lines) return;
    sgVectorCopy(pickgirl_hair_target_pos[num], pos);
    phow->hair_work[num].move_mode = PICKGIRL_HAIR_REACHES;
}

// XBOX 0x000bd650 PC 0x004b8e00
void EnemyPickgirlHairIgnoreTarget(EnemyPickgirlHairObjWork *phow, int num)
{
    if (!phow) return;
    if (num < 0 || num >= phow->lines) return;
    phow->hair_work[num].move_mode = PICKGIRL_HAIR_HANGS;
}

// XBOX 0x000bd680 PC 0x004b8e30
void EnemyPickgirlHairIgnoreTargetSlow(EnemyPickgirlHairObjWork *phow, int num)
{
    if (!phow) return;
    if (num < 0 || num >= phow->lines) return;
    phow->hair_work[num].move_mode = PICKGIRL_HAIR_SINKS;
}

/* Moves one bone: it falls, is braked, and is kept within `length` of the bone above it (ppos), above the floor and out of her body. The slower modes
   fall with a fifth and a twentieth of the normal gravity, 9.8 m/s2; a line with a target is moved three times as fast. */
// XBOX 0x000bd6b0 PC 0x004b8e60
static void move_one(EnemyPickgirlHairData *ehd, sgBone *bone, float *ppos, float thickness, float length, float floor_height)
{
    float *tpos, *vec, *vec2, *move;
    float dt, d;

    tpos = EnemyScratchAllocate(4);
    vec = tpos + 4;
    vec2 = tpos + 8;
    move = tpos + 12;
    d = EnemySecondPerFrame();
    sgVector3CopyW0(tpos, ehd->pos);
    sgVector3CopyW0(move, ehd->move);
    switch (pickgirl_hair_move_mode) {      /* y points down */
    case PICKGIRL_HAIR_HANGS:
        move[1] += 1960.0f * d;
        dt = d;
        break;
    case PICKGIRL_HAIR_SINKS:
        move[1] += 1960.0f * d * 0.2f;
        dt = d;
        break;
    case PICKGIRL_HAIR_REACHES:
        move[1] += 1960.0f * d * 0.05f;
        dt = sgMathMinF(d * 3.0f, 1.0f);
        break;
    }
    sgVector3Scale(move, move, 0.9f);
    sgVector3Scale(vec, move, dt);
    sgVector3Add(tpos, tpos, vec);
    sgVector3Sub(vec, tpos, ppos);
    d = sgVector3Length(vec);
    if (d > length) {
        ehd->move[1] = 0.0f;                /* no effect: overwritten below */
        sgVector3Scale(vec, vec, 1.0f / d);
        sgVector3Scale(vec2, vec, d - length);
        sgVector3Scale(vec, vec, length);
        sgVector3Add(tpos, ppos, vec);
        sgVector3Sub(move, move, vec2);
    }
    floor_height -= thickness;
    if (tpos[1] > floor_height) {
        tpos[1] = floor_height;
        move[1] = 0.0f;
    }
    if (EnemyLocalHitTestSphere(tpos, thickness, ppos, tpos)) {
        if (tpos[1] > floor_height) {
            tpos[1] = floor_height;
            move[1] = 0.0f;
        }
    }
    sgVector3CopyXYZ(ehd->pos, tpos);
    sgVector3CopyXYZ(ehd->move, move);
    EnemyScratchFree(4);
}

/* Moves a whole line, from the head down. Each bone is turned so that the next one lies in its direction, but by 45 degrees at most. */
// XBOX 0x000bd8f0 PC 0x004b90e0
static void move_line(EnemyPickgirlHairObjData *hod, EnemyPickgirlHairWork *ehw)
{
    int i, m;
    EnemyPickgirlHairData *ehd;
    EnemyPickgirlHairSkeleton *ehs;
    sgBone *bone, *pbone, *ppbone;
    float *ppos, *pos, *vec, *trot, *prot;

    ppos = EnemyScratchAllocate(5);
    pos = ppos + 4;
    vec = ppos + 8;
    trot = ppos + 12;
    prot = ppos + 16;
    m = ehw->hair_list->data_number;
    ehs = ehw->hair_list->data_address;
    ehd = ehw->data_list;
    for (i = 0; i < m; i++, ehs++, ehd++) {
        bone = EnemyObjGetCharaBone(hod->obj, ehs->bone_name);
        if (i == 0) {
            pbone = sgBoneParent(bone);
            sgBoneGetAbsTrans(pbone, ppos);
            ppbone = sgBoneParent(pbone);
        }
        move_one(ehd, bone, ppos, ehs->thickness, ehs->length, hod->floor_height);
        sgVector3CopyW0(pos, ehd->pos);
        sgVector3Sub(vec, pos, ppos);
        sgQuatConjugate(prot, sgBoneAbsRot(ppbone));
        sgQuatMulVector(vec, prot, vec);
        if (sgVector3Length(vec) < 0.01f) sgVectorCopy(vec, sg_vector_unit_y);
        EnemyCalcRotLowerVector(trot, vec);
        EnemyQuatLimitAngle(trot, trot, RAD(45.0f));
        sgBoneSetLocalRot(pbone, trot);
        if (i != 0) {
            sgVector3Sub(vec, ppos, sgBoneAbsTrans(ppbone));
            sgQuatMulVector(vec, prot, vec);
            sgBoneSetLocalTrans(pbone, vec);
        }
        if (i == m - 1) {
            sgVector3Sub(vec, pos, ppos);
            sgQuatConjugate(trot, sgBoneAbsRot(pbone));
            sgQuatMulVector(vec, trot, vec);
            sgBoneSetLocalTrans(bone, vec);
            sgBoneSetLocalRot(bone, sg_vector_unit_w);
        }
        sgVectorCopy(ppos, pos);
        ppbone = pbone;
        pbone = bone;
    }
    EnemyScratchFree(5);
}

/* Pulls the last bone to the target, the others to where the one below them was, and then moves the line. */
// XBOX 0x000bdb00 PC 0x004b9370
static void move_line_target(EnemyPickgirlHairObjData *hod, EnemyPickgirlHairWork *ehw, float *target)
{
    EnemyPickgirlHairData *ehd;
    EnemyPickgirlHairSkeleton *ehs;
    sgBone *bone;
    float *tpos, *pos, *vec;
    int i, m;

    tpos = EnemyScratchAllocate(3);
    pos = tpos + 4;
    vec = tpos + 8;
    m = ehw->hair_list->data_number;
    sgVectorCopy(tpos, target);
    for (i = m - 1; i >= 0; i--) {
        ehs = &ehw->hair_list->data_address[i];
        ehd = &ehw->data_list[i];
        bone = EnemyObjGetCharaBone(hod->obj, ehs->bone_name);
        sgBoneGetAbsTrans(bone, pos);
        sgVector3Sub(vec, tpos, pos);
        sgVector3AddXYZInline(ehd->move, ehd->move, vec);
        sgVectorCopy(tpos, pos);
    }
    EnemyScratchFree(3);
    move_line(hod, ehw);
}

// XBOX 0x000bdc20 PC 0x004b94a0
void EnemyPickgirlHairMove(EnemyPickgirlHairObjWork *phow)
{
    EnemyPickgirlHairObjData *hod;
    EnemyMeasureResult mres;
    int i;

    if (!phow) return;
    hod = sgMalloc(0, sizeof(EnemyPickgirlHairObjData));
    hod->obj = phow->myobj;
    EnemyObjGetCharaRot(phow->parent, hod->crot);
    sgQuatConjugate(hod->rrot, hod->crot);
    if (EnemyMeasureMyFloor(&mres, phow->parent)) {
        hod->floor_height = mres.pos[1];
    } else {
        hod->floor_height = 1.7014118e38f;  /* no floor: endlessly deep, as y points down */
    }
    EnemyLocalHitTestPre(phow->local_hit);
    for (i = 0; i < phow->lines; i++) {
        pickgirl_hair_move_mode = (int)phow->hair_work[i].move_mode;
        if (pickgirl_hair_move_mode < PICKGIRL_HAIR_REACHES) {
            move_line(hod, &phow->hair_work[i]);
        } else {
            move_line_target(hod, &phow->hair_work[i], pickgirl_hair_target_pos[i]);
        }
    }
    EnemyLocalHitTestPost();
    sgFree(0, hod);
}

// XBOX 0x000bdd00 PC 0x004b95a0
void EnemyPickgirlHairRestore(EnemyPickgirlHairObjWork *phow)
{
    EnemyPickgirlHairWork *ehw;
    EnemyPickgirlHairData *ehd;
    sgBone *bone;
    sgVec4 pos, rot;
    int i, j, m;

    if (!phow) return;
    ehw = phow->hair_work;
    for (i = 0; i < phow->lines; i++, ehw++) {
        m = ehw->hair_list->data_number;
        ehd = ehw->data_list;
        for (j = 0; j < m; j++, ehd++) {
            int bone_name = ehw->hair_list->data_address[j].bone_name;
            bone = EnemyObjGetCharaBone(phow->myobj, bone_name);
            sgVector3CopyW0(pos, ehd->pos);
            sgVectorCopyInline(rot, ehd->rot);
            sgBoneSetAbsTrans(bone, pos);
            sgBoneSetAbsRot(bone, rot);
            sgBoneCalcLocalCoordinate(bone);
        }
    }
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
