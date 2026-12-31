/* sh4/sys/geometry/sf_animecontrol.c: plays a character's animations and blends from one to the next (see sf_geometry.h). Henry, Eileen, Cynthia
   and some characters in events are moved by it.

   The game starts an animation with sfAnimeControlNormal, ...Mix, ...PL_SubLowerBody and so on. Each start puts an AnimeProc into a free slot and
   makes it current_last, the top of the tree. To blend, the game calls sfAnimeControlDelay; or it starts LastPose (the pose of this moment), then
   the new animation, and then calls sfAnimeControlSetDelay, which puts a mixer of the two on top. Once a frame sfAnimeControlUpdate goes through
   the tree: time, poses, mixers that have finished. Then it frees the slots the tree did not reach, and copies the pose of the top to the
   character. */
#include "sf_geometry.h"
#include "sys_apps.h"
#include "sg_utility.h"

/* some bones of Henry's skeleton, as in player.h */
#define BONE_SHOULDER_R 12
#define BONE_SHOULDER_L 17
#define BONE_IK_HAND_L  28
#define BONE_IK_HAND_R  29

/* The bones of the upper body and a ratio for each (0 from the fifth on). They are copied to mixer_setting, which nobody reads. */
static int upper_body[19] = { 1, 0, 8, 9, 10, 11, 12, 13, 14, 15, 16, 29, 17, 18, 19, 20, 21, 28, -1 };
static float upper_body_ratios[19] = { 0.8f, 1.0f, 0.35f, 0.2f };
/* the types' names, for a function of the prototype that is not in the program */
static char *type_str[9] = { "NORMAL", "DELAY", "MIXER", "LINK MIXER", "SLOT MIXER", "SUB LOWER", "MIX LOWER", "SET DELAY", "POSE" };

/* What the slot holds, or 0. */
static __inline AnimeProc *SlotProc(sfAnimeControl *anm_ctrl, int slot)
{
    if (slot == SF_ANIME_SLOT_NONE) return 0;
    return (AnimeProc *)anm_ctrl->slots[slot];
}

/* Rounds to the nearest whole number. Xbox: by the processor's SSE instruction, where the PC version has fld and fistp; the result stays in eax
   (the function has no return statement for it, which the compiler allows after __asm).
   MATCH: the assembly. The compiler's own SSE functions do not give LinkTimeUpdate's bytes: _mm_cvtss_si32(_mm_set_ss(f)) 71 bytes
   differ, with _mm_load_ss(&f) 99. */
static __inline int RoundF(float f) { __asm { cvtss2si eax, f } }

static void DefaultTimeUpdate(AnimeProc *proc);
static void DefaultStatusUpdate(AnimeProc *proc);

static void AnimeProcConstruct(AnimeProc *anm_proc, sfCharacter *chara)
{
    sfCharacterAnimeConstruct(chara, &anm_proc->anime);
    sgAnimeMixerConstruct(&anm_proc->mixer);
    anm_proc->output = &anm_proc->anime;
    anm_proc->using_slot0 = SF_ANIME_SLOT_NONE;
    anm_proc->using_slot1 = SF_ANIME_SLOT_NONE;
    anm_proc->time_update = DefaultTimeUpdate;
    anm_proc->status_update = DefaultStatusUpdate;
}

static void AnimeProcDestruct(AnimeProc *anm_proc) { sgAnimeDestruct(&anm_proc->anime); }

/* One step of time for a slot of its own. The first call only sets the flag, so that an animation begins with its first frame. */
// XBOX 0x00157c50 PC 0x0055ae70
static void DefaultTimeUpdate(AnimeProc *proc)
{
    if (!(proc->status & ANIME_PROC_TIME_DONE)) {
        proc->status |= ANIME_PROC_TIME_DONE;
        return;
    }
    sgAnimeProceedTime(&proc->anime);
    sgAnimeMixerProceedTimeWithoutAnime(&proc->mixer);
}

/* for a slot whose time is set by the LinkTimeUpdate of the slot above it */
// XBOX 0x00157c80 PC 0x0055aea0
static void SkipTimeUpdate(AnimeProc *proc)
{
    if (!(proc->status & ANIME_PROC_TIME_DONE)) proc->status |= ANIME_PROC_TIME_DONE;
}

/* Keeps two animations of different length in step, such as walking and running. The target always stands at the same share of its length as the
   base. The more the ratio favors the target, the nearer the base's speed is to the one at which the target runs at its own normal speed. */
// XBOX 0x00157ca0 PC 0x0055aec0
static void LinkTimeUpdate(AnimeProc *proc)
{
    sgAnimeMixer *mixer;
    sgAnime *base;
    sgAnime *target;
    float ratio;
    float base_delta;
    int cur_time;
    int end_frame;
    float length_ratio;

    if (!(proc->status & ANIME_PROC_MIXER)) return;
    mixer = &proc->mixer;
    base = sgAnimeMixerBaseAnime(mixer);
    target = sgAnimeMixerTargetAnime(mixer);
    ratio = sgAnimeMixerRatio(mixer);
    end_frame = sgAnimeEndFrame(base);
    length_ratio = (float)sgAnimeEndFrame(target) / end_frame;

    if (proc->status & ANIME_PROC_TIME_DONE) {
        base_delta = sgAnimeDeltaTime(base);
        base_delta = base_delta + (base_delta / length_ratio - base_delta) * ratio;
        sgAnimeProceedDeltaTime(base, RoundF(base_delta));
    }
    cur_time = RoundF(sgAnimeCurrentTime(base) * length_ratio);
    sgAnimeSetCurrentTime(target, cur_time);
    if (proc->status & ANIME_PROC_TIME_DONE) sgAnimeMixerProceedTimeWithoutAnime(mixer);
    proc->status |= ANIME_PROC_TIME_DONE;
}

// XBOX 0x00157d80 PC 0x0055afb0
static void DefaultStatusUpdate(AnimeProc *proc)
{
    sgAnimeUpdateAnimation(&proc->anime);
    if (proc->status & ANIME_PROC_MIXER) sgAnimeMixerMixerExecute(&proc->mixer);
}

/* sgAnimeUpdateAnimation calls this after each animation file it has applied. After the main one (n 0) it hangs the goals of the hands (IK) on the
   shoulders, so that they go along when the second file, the one for the legs, moves the body. IKHandleToRoot hangs them back. */
// XBOX 0x00157db0 PC 0x0055afe0
static void IKHandleToChest(sgAnime *anm, int n)
{
    sgBone *ik_r;
    sgBone *ik_l;
    sgBone *sh_l;
    sgBone *sh_r;

    ik_r = sgAnimeBone(anm, BONE_IK_HAND_R);
    ik_l = sgAnimeBone(anm, BONE_IK_HAND_L);
    if (n == 0) {
        sh_r = sgAnimeBone(anm, BONE_SHOULDER_R);
        sh_l = sgAnimeBone(anm, BONE_SHOULDER_L);
        sgBoneSetParent(ik_r, sh_r);
        sgBoneSetParent(ik_l, sh_l);
    }
}

static void IKHandleToRoot(sgAnime *anm)
{
    sgBone *ik_r;
    sgBone *ik_l;

    ik_r = sgAnimeBone(anm, BONE_IK_HAND_R);
    ik_l = sgAnimeBone(anm, BONE_IK_HAND_L);
    sgBoneSetParent(ik_r, sgAnimeRoot(anm));
    sgBoneSetParent(ik_l, sgAnimeRoot(anm));
}

/* DefaultStatusUpdate for an animation whose legs come from a second file */
// XBOX 0x00157e10 PC 0x0055b040
static void IKChangeStatusUpdate(AnimeProc *proc)
{
    sgAnime *anm = &proc->anime;

    sgAnimeSetPostFunc(anm, IKHandleToChest);
    sgAnimeUpdateAnimation(anm);
    IKHandleToRoot(anm);
    if (proc->status & ANIME_PROC_MIXER) sgAnimeMixerMixerExecute(&proc->mixer);
}

/* Returns the first free slot, or SF_ANIME_SLOT_NONE. */
static __inline int FreeSlot(sfAnimeControl *anm_ctrl)
{
    int i;

    for (i = 0; i < SF_ANIME_SLOT_MAX; i++) if (!anm_ctrl->slots[i]) return i;
    return SF_ANIME_SLOT_NONE;
}

/* Takes a free slot and puts the default animation into it. Returns the slot, or SF_ANIME_SLOT_NONE if there is no room. */
// XBOX 0x001584f0 PC 0x0055b790
static int GetProc(sfAnimeControl *anm_ctrl)
{
    int slot;
    sfObj *optr;
    AnimeProc *proc;

    slot = FreeSlot(anm_ctrl);
    if (slot < 0) return SF_ANIME_SLOT_NONE;
    optr = sfObjAllocate();
    if (!optr) return SF_ANIME_SLOT_NONE;

    anm_ctrl->slots[slot] = optr;
    sfObjConstruct(optr, sfObjFuncDummy);
    proc = (AnimeProc *)optr;
    AnimeProcConstruct(proc, anm_ctrl->target);
    sgAnimeSetPlayData(&proc->anime, anm_ctrl->default_anime);
    sgAnimeUpdateAnimation(&proc->anime);
    return slot;
}

/* Frees a slot and those it mixes. */
// XBOX 0x00157e80 PC 0x0055b0b0
static void KillProc(sfAnimeControl *anm_ctrl, int slot)
{
    AnimeProc *proc;

    if (slot >= 0) {
        proc = SlotProc(anm_ctrl, slot);
        if (proc) {
            if (proc->using_slot0 != SF_ANIME_SLOT_NONE) KillProc(anm_ctrl, proc->using_slot0);
            if (proc->using_slot1 != SF_ANIME_SLOT_NONE) KillProc(anm_ctrl, proc->using_slot1);
            AnimeProcDestruct(proc);
            sfObjDestruct(anm_ctrl->slots[slot]);
            anm_ctrl->slots[slot] = 0;
            if (slot == anm_ctrl->current_last) anm_ctrl->current_last = SF_ANIME_SLOT_NONE;
        }
    }
}

// XBOX 0x00157f10 PC 0x0055b140
static void sfAnimeControlConstruct(sfAnimeControl *anm_ctrl, sfCharacter *chara, void *default_anime_data)
{
    sgAnime *anime;
    int i;
    int bone_no;
    float ratio;

    /* BUG (original): the size of the pointer was given, not of the structure, so only 4 bytes are cleared. It does no harm: sfObjConstruct has
       already cleared all of it. */
    sgQzero(anm_ctrl, 4);
    anm_ctrl->target = chara;
    anm_ctrl->default_anime = default_anime_data;
    anm_ctrl->current_last = SF_ANIME_SLOT_NONE;
    anm_ctrl->prev_last = SF_ANIME_SLOT_NONE;
    anm_ctrl->max_step = 99;
    anime = sfCharacterAnime(chara);
    sgAnimeSetPlayData(anime, default_anime_data);
    sgAnimeUpdateAnimation(anime);

    for (i = 0;; i++) {
        bone_no = upper_body[i];
        ratio = upper_body_ratios[i];
        if (bone_no < 0) break;
        anm_ctrl->mixer_setting[i].bone_no = bone_no;
        anm_ctrl->mixer_setting[i].ratio = ratio;
    }
    anm_ctrl->mixer_setting[i].bone_no = -1;
}

// XBOX 0x00157fa0 PC 0x0055b1d0
sfAnimeControl *sfAnimeControlAllocate(sfCharacter *chara, void *default_anime_data)
{
    sfObj *optr;
    sfAnimeControl *anm_ctrl;

    optr = sfObjAllocate();
    if (!optr) return 0;
    sfObjConstruct(optr, sfObjFuncDummy);
    optr->work_pt0 = sfObjWorkAllocate(optr, sizeof(sfAnimeControl));
    if (!optr->work_pt0) return 0;
    anm_ctrl = (sfAnimeControl *)optr;
    sfAnimeControlConstruct(anm_ctrl, chara, default_anime_data);
    return anm_ctrl;
}

// XBOX 0x00157ff0 PC 0x0055b220
void sfAnimeControlDestruct(sfAnimeControl *anm_ctrl)
{
    int i;

    for (i = 0; i < SF_ANIME_SLOT_MAX; i++) KillProc(anm_ctrl, i);
    sfObjDestruct((sfObj *)anm_ctrl);
}

/* Like sfAnimeControlNormal, but the slot does not become the current one: it is for a mixer that is made next. */
// XBOX 0x001585a0 PC 0x0055b840
static int sfAnimeControlNormalNoEntry(sfAnimeControl *anm_ctrl, void *play_data)
{
    int slot;
    AnimeProc *proc;

    slot = GetProc(anm_ctrl);
    if (slot < 0) return SF_ANIME_SLOT_NONE;
    proc = SlotProc(anm_ctrl, slot);
    sgAnimeSetPlayData(&proc->anime, play_data);
    proc->type = ANIME_PROC_NORMAL;
    return slot;
}

// XBOX 0x00158020 PC 0x0055b250
void sfAnimeControlSetMaxStep(sfAnimeControl *anm_ctrl, int max_step) { anm_ctrl->max_step = max_step; }

// XBOX 0x001585f0 PC 0x0055b890
int sfAnimeControlNormal(sfAnimeControl *anm_ctrl, void *play_data)
{
    int slot;
    AnimeProc *proc;

    slot = GetProc(anm_ctrl);
    if (slot < 0) return SF_ANIME_SLOT_NONE;
    proc = SlotProc(anm_ctrl, slot);
    anm_ctrl->prev_last = anm_ctrl->current_last;
    anm_ctrl->current_last = slot;
    sgAnimeSetPlayData(&proc->anime, play_data);
    proc->type = ANIME_PROC_NORMAL;
    return slot;
}

// XBOX 0x00158650 PC 0x0055b8f0
int sfAnimeControlLastPose(sfAnimeControl *anm_ctrl)
{
    int slot;
    AnimeProc *proc;

    slot = sfAnimeControlNormal(anm_ctrl, 0);
    if (slot == SF_ANIME_SLOT_NONE) return SF_ANIME_SLOT_NONE;
    proc = SlotProc(anm_ctrl, slot);
    sgAnimeCopyAll(&proc->anime, sfCharacterAnime(anm_ctrl->target));
    sgAnimeSetPlayData(&proc->anime, 0);
    sgAnimeSetPlaySpeedRatio(&proc->anime, 0.0f);
    proc->type = ANIME_PROC_LAST_POSE;
    return slot;
}

/* Blends from the start before the last one to the last one, in delay_sec seconds. When the mixer has finished, the last start takes its place
   (ANIME_PROC_OVER_TARGET).
   BUG (original): if there was only one start, its slot is lost. sfAnimeControlNormal makes the new slot the current one, and that is then mixed
   with itself. It does not happen in the game: each caller has started two by then. */
// XBOX 0x001588a0 PC 0x0055bb40
void sfAnimeControlSetDelay(sfAnimeControl *anm_ctrl, float delay_sec)
{
    int slot;
    int slot_pre;
    AnimeProc *proc;

    if (anm_ctrl->current_last == SF_ANIME_SLOT_NONE) return;
    slot_pre = anm_ctrl->prev_last;
    if (slot_pre == SF_ANIME_SLOT_NONE) {
        slot_pre = sfAnimeControlNormal(anm_ctrl, 0);
        if (slot_pre == SF_ANIME_SLOT_NONE) return;
        proc = SlotProc(anm_ctrl, slot_pre);
        sgAnimeCopyAll(&proc->anime, sfCharacterAnime(anm_ctrl->target));
    }

    slot = sfAnimeControlSlotMix(anm_ctrl, slot_pre, anm_ctrl->current_last);
    proc = SlotProc(anm_ctrl, slot);
    sgAnimeMixerSetProcessTime(&proc->mixer, delay_sec);
    proc->status |= ANIME_PROC_OVER_TARGET;
    proc->type = ANIME_PROC_SET_DELAY;
}

/* Starts an animation and blends to it from what is current, in one slot: its mixer has the old slot as base and its own animation as target.
   When the mixer has finished the slot goes on without it (ANIME_PROC_OVER_STAY). */
// XBOX 0x001586b0 PC 0x0055b950
int sfAnimeControlDelay(sfAnimeControl *anm_ctrl, void *play_data, float delay_sec)
{
    int slot;
    AnimeProc *proc;
    AnimeProc *prev;
    int prev_slot;
    sgAnimeMixer *mixer;

    slot = GetProc(anm_ctrl);
    if (slot < 0) return SF_ANIME_SLOT_NONE;
    proc = SlotProc(anm_ctrl, slot);
    prev_slot = anm_ctrl->current_last;
    anm_ctrl->prev_last = prev_slot;
    anm_ctrl->current_last = slot;
    mixer = &proc->mixer;
    sgAnimeSetPlayData(&proc->anime, play_data);
    sgAnimeMixerSetTarget(mixer, &proc->anime);
    sgAnimeMixerSetOutput(mixer, proc->output);
    sgAnimeMixerSetProcessTime(mixer, delay_sec);
    proc->status |= ANIME_PROC_MIXER;

    prev = SlotProc(anm_ctrl, prev_slot);
    if (prev) {
        sgAnimeMixerSetBase(mixer, prev->output);
        proc->using_slot0 = prev_slot;
    } else {                                                 /* nothing to come from */
        sgAnimeMixerSetBase(mixer, &proc->anime);
    }

    proc->status |= ANIME_PROC_OVER_STAY;
    proc->type = ANIME_PROC_DELAY;
    return slot;
}

// XBOX 0x00158940 PC 0x0055bbe0
int sfAnimeControlMix(sfAnimeControl *anm_ctrl, void *base, void *target)
{
    int slot0;
    int slot1;
    int slot;

    slot0 = sfAnimeControlNormalNoEntry(anm_ctrl, base);
    if (slot0 < 0) return SF_ANIME_SLOT_NONE;
    slot1 = sfAnimeControlNormalNoEntry(anm_ctrl, target);
    if (slot1 < 0) {
        KillProc(anm_ctrl, slot0);
        return SF_ANIME_SLOT_NONE;
    }
    slot = sfAnimeControlSlotMix(anm_ctrl, slot0, slot1);
    if (slot == SF_ANIME_SLOT_NONE) {
        KillProc(anm_ctrl, slot0);
        KillProc(anm_ctrl, slot1);
        return SF_ANIME_SLOT_NONE;
    }
    SlotProc(anm_ctrl, slot)->type = ANIME_PROC_MIX;
    return slot;
}

// XBOX 0x001589f0 PC 0x0055bc90
int sfAnimeControlLinkMix(sfAnimeControl *anm_ctrl, void *base, void *target)
{
    int slot;
    AnimeProc *proc;

    slot = sfAnimeControlMix(anm_ctrl, base, target);
    if (slot == SF_ANIME_SLOT_NONE) return SF_ANIME_SLOT_NONE;
    proc = SlotProc(anm_ctrl, slot);
    proc->time_update = LinkTimeUpdate;
    SlotProc(anm_ctrl, proc->using_slot0)->time_update = SkipTimeUpdate;
    SlotProc(anm_ctrl, proc->using_slot1)->time_update = SkipTimeUpdate;
    proc->type = ANIME_PROC_LINK_MIX;
    return slot;
}

// XBOX 0x00158780 PC 0x0055ba20
int sfAnimeControlSlotMix(sfAnimeControl *anm_ctrl, int base, int target)
{
    int slot;
    AnimeProc *proc;
    AnimeProc *base_proc;
    AnimeProc *target_proc;
    sgAnimeMixer *mixer;

    slot = GetProc(anm_ctrl);
    if (slot < 0) return SF_ANIME_SLOT_NONE;
    proc = SlotProc(anm_ctrl, slot);
    anm_ctrl->prev_last = anm_ctrl->current_last;
    anm_ctrl->current_last = slot;
    base_proc = SlotProc(anm_ctrl, base);
    target_proc = SlotProc(anm_ctrl, target);
    mixer = &proc->mixer;
    sgAnimeMixerSetBase(mixer, base_proc->output);
    sgAnimeMixerSetTarget(mixer, target_proc->output);
    sgAnimeMixerSetOutput(mixer, proc->output);
    proc->status |= ANIME_PROC_MIXER;
    proc->using_slot0 = base;
    proc->using_slot1 = target;
    proc->type = ANIME_PROC_SLOT_MIX;
    return slot;
}

// XBOX 0x00158840 PC 0x0055bae0
int sfAnimeControlPL_SubLowerBody(sfAnimeControl *anm_ctrl, void *base, void *lower)
{
    int slot;
    AnimeProc *proc;

    slot = sfAnimeControlNormal(anm_ctrl, base);
    if (slot == SF_ANIME_SLOT_NONE) return SF_ANIME_SLOT_NONE;
    proc = SlotProc(anm_ctrl, slot);
    sgAnimeSetSubPlayData(&proc->anime, lower, 1);
    proc->status_update = IKChangeStatusUpdate;
    IKChangeStatusUpdate(proc);
    proc->type = ANIME_PROC_SUB_LOWER_BODY;
    return slot;
}

/* ---------------------------------------------------------------- the frame's work on the tree of slots
   The next four functions go through the tree from the slot they are given. current_step is how deep they are; only StopOverProc looks at it. */

// XBOX 0x00158030 PC 0x0055b260
static void ProcProceedTime(sfAnimeControl *anm_ctrl, int slot, int current_step)
{
    AnimeProc *proc;

    if (slot == SF_ANIME_SLOT_NONE) return;
    proc = SlotProc(anm_ctrl, slot);
    if (proc->status & ANIME_PROC_TIME_VISITED) return;
    ProcProceedTime(anm_ctrl, proc->using_slot0, current_step + 1);
    ProcProceedTime(anm_ctrl, proc->using_slot1, current_step + 1);
    if (proc->time_update) proc->time_update(proc);
    proc->status |= ANIME_PROC_TIME_VISITED;
}

// XBOX 0x00158090 PC 0x0055b2c0
static void ProcUpdate(sfAnimeControl *anm_ctrl, int slot, int current_step)
{
    AnimeProc *proc;

    if (slot == SF_ANIME_SLOT_NONE) return;
    proc = SlotProc(anm_ctrl, slot);
    if (proc->status & ANIME_PROC_POSE_VISITED) return;
    ProcUpdate(anm_ctrl, proc->using_slot0, current_step + 1);
    ProcUpdate(anm_ctrl, proc->using_slot1, current_step + 1);
    if (proc->status_update) proc->status_update(proc);
    proc->status |= ANIME_PROC_POSE_VISITED;
}

/* Takes out the mixers that have finished. last_slot is the slot that uses this one, or SF_ANIME_SLOT_NONE at the top. */
// XBOX 0x001580f0 PC 0x0055b320
static void CheckProc(sfAnimeControl *anm_ctrl, int slot, int last_slot)
{
    AnimeProc *proc;
    sgAnimeMixer *mixer;
    int target_slot;

    if (slot == SF_ANIME_SLOT_NONE) return;
    proc = SlotProc(anm_ctrl, slot);
    if (proc->status & ANIME_PROC_MIXER) {
        mixer = &proc->mixer;

        /* the slot stays and takes the target's animation, if that is not its own */
        if (proc->status & ANIME_PROC_OVER_STAY && sgAnimeMixerIsOver(mixer)) {
            proc->status &= ~ANIME_PROC_MIXER;
            proc->using_slot0 = SF_ANIME_SLOT_NONE;
            proc->using_slot1 = SF_ANIME_SLOT_NONE;
            if (sgAnimeMixerTargetAnime(mixer) != &proc->anime) sgAnimeCopyAll(&proc->anime, sgAnimeMixerTargetAnime(mixer));
            proc->output = &proc->anime;
        }

        /* the target's slot takes this one's place, at the top or in the slot above */
        if (proc->status & ANIME_PROC_OVER_TARGET && sgAnimeMixerIsOver(mixer)) {
            target_slot = proc->using_slot1;
            if (last_slot == SF_ANIME_SLOT_NONE) {
                anm_ctrl->current_last = target_slot;
            } else {
                AnimeProc *last_proc = SlotProc(anm_ctrl, last_slot);
                sgAnimeMixer *last_mixer = &last_proc->mixer;
                if (last_proc->using_slot0 == slot) {
                    last_proc->using_slot0 = target_slot;
                    sgAnimeMixerSetBase(last_mixer, SlotProc(anm_ctrl, target_slot)->output);
                }
                if (last_proc->using_slot1 == slot) {
                    last_proc->using_slot1 = target_slot;
                    sgAnimeMixerSetTarget(last_mixer, SlotProc(anm_ctrl, target_slot)->output);
                }
            }
            proc->status &= ~ANIME_PROC_MIXER;
            proc->using_slot0 = SF_ANIME_SLOT_NONE;
            proc->using_slot1 = SF_ANIME_SLOT_NONE;
        }
    }
    CheckProc(anm_ctrl, proc->using_slot0, slot);
    CheckProc(anm_ctrl, proc->using_slot1, slot);
}

/* Freezes what lies max_step deep or deeper: such a slot keeps its present pose and lets go of the slots it mixed. Without this, many starts
   one after the other would make the tree deeper and deeper. */
// XBOX 0x00158250 PC 0x0055b480
static void StopOverProc(sfAnimeControl *anm_ctrl, int slot, int current_step)
{
    AnimeProc *proc;

    if (slot == SF_ANIME_SLOT_NONE) return;
    proc = SlotProc(anm_ctrl, slot);
    StopOverProc(anm_ctrl, proc->using_slot0, current_step + 1);
    StopOverProc(anm_ctrl, proc->using_slot1, current_step + 1);
    if (current_step >= anm_ctrl->max_step) {
        if (proc->status & ANIME_PROC_MIXER) {
            sgAnimeMixer *mixer = &proc->mixer;
            if (sgAnimeMixerOutputAnime(mixer) != &proc->anime) sgAnimeCopyAll(&proc->anime, sgAnimeMixerOutputAnime(mixer));
            proc->status &= ~ANIME_PROC_MIXER;
        }
        sgAnimeSetPlayData(&proc->anime, 0);
        sgAnimeSetPlaySpeedRatio(&proc->anime, 0.0f);
        proc->using_slot0 = SF_ANIME_SLOT_NONE;
        proc->using_slot1 = SF_ANIME_SLOT_NONE;
        proc->type = ANIME_PROC_LAST_POSE;
        proc->time_update = 0;
        proc->status_update = 0;
    }
}

/* The frame's work, see the head of the file. */
// XBOX 0x00158300 PC 0x0055b530
void sfAnimeControlUpdate(sfAnimeControl *anm_ctrl)
{
    int i;
    AnimeProc *proc;
    sgAnime *output;

    for (i = 0; i < SF_ANIME_SLOT_MAX; i++) {
        proc = SlotProc(anm_ctrl, i);
        if (proc) proc->status &= ~(ANIME_PROC_TIME_VISITED | ANIME_PROC_POSE_VISITED);
    }

    StopOverProc(anm_ctrl, anm_ctrl->current_last, 0);
    ProcProceedTime(anm_ctrl, anm_ctrl->current_last, 0);
    ProcUpdate(anm_ctrl, anm_ctrl->current_last, 0);
    CheckProc(anm_ctrl, anm_ctrl->current_last, SF_ANIME_SLOT_NONE);

    /* what ProcUpdate did not come to is not in the tree any more */
    for (i = 0; i < SF_ANIME_SLOT_MAX; i++) {
        proc = SlotProc(anm_ctrl, i);
        if (proc && !(proc->status & ANIME_PROC_POSE_VISITED)) KillProc(anm_ctrl, i);
    }

    proc = SlotProc(anm_ctrl, anm_ctrl->current_last);
    if (proc) {
        output = proc->output;
        sgAnimeCopyAll(sfCharacterAnime(anm_ctrl->target), output);
    }
}

// XBOX 0x001584a0 PC 0x0055b740
sgAnime *sfAnimeControlGetAnime(sfAnimeControl *anm_ctrl, int slot)
{
    AnimeProc *proc = SlotProc(anm_ctrl, slot);

    if (proc) return &proc->anime;
    return 0;
}

// XBOX 0x001584c0 PC 0x0055b760
sgAnimeMixer *sfAnimeControlGetMixer(sfAnimeControl *anm_ctrl, int slot)
{
    AnimeProc *proc = SlotProc(anm_ctrl, slot);

    if (proc && proc->status & ANIME_PROC_MIXER) return &proc->mixer;
    return 0;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
