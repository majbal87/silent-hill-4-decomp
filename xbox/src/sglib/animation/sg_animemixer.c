/* sglib/animation/sg_animemixer.c: blends from one animation to another by mixing the two (see sg_animemixer.h).
   No address of their own (put into their callers, or merged by the linker with identical functions of other files): sgAnimeMixerBaseAnime,
   sgAnimeMixerTargetAnime, sgAnimeMixerOutputAnime. */
#include "sg_animemixer.h"
#include "sg_utility.h"

// XBOX 0x00020f30 PC 0x004194a0
void sgAnimeMixerConstruct(sgAnimeMixer *mixer) { sgQzero(mixer, sizeof *mixer); }
// XBOX 0x00020f40 PC 0x004194b0
void sgAnimeMixerSetBase(sgAnimeMixer *mixer, sgAnime *base) { mixer->base_anime = base; }
sgAnime *sgAnimeMixerBaseAnime(sgAnimeMixer *mixer) { return mixer->base_anime; }
// XBOX 0x00020f60 PC 0x004194c0
void sgAnimeMixerSetTarget(sgAnimeMixer *mixer, sgAnime *target) { mixer->target_anime = target; }
sgAnime *sgAnimeMixerTargetAnime(sgAnimeMixer *mixer) { return mixer->target_anime; }
// XBOX 0x00024080 PC 0x004194d0
void sgAnimeMixerSetOutput(sgAnimeMixer *mixer, sgAnime *outanime) { mixer->out_anime = outanime; }
sgAnime *sgAnimeMixerOutputAnime(sgAnimeMixer *mixer) { return mixer->out_anime; }
// XBOX 0x00020f70 PC 0x004194e0
void sgAnimeMixerSetRatio(sgAnimeMixer *mixer, float ratio) { mixer->blend_ratio = ratio; }
// XBOX 0x00020f80 PC 0x004194f0
float sgAnimeMixerRatio(sgAnimeMixer *mixer) { return mixer->blend_ratio; }

// XBOX 0x00020f90 PC 0x00419500
void sgAnimeMixerSetProcessTime(sgAnimeMixer *mixer, float sec)
{
    if (sec == 0.0f) {
        mixer->blend_speed = 0.0f;
        return;
    }
    mixer->blend_speed = 1.0f / (sec * 30.0f);
    if (sec >= 0.0f) mixer->blend_ratio = 0.0f;
    else mixer->blend_ratio = 1.0f;
}

// XBOX 0x00020fe0 PC 0x00419560
int sgAnimeMixerIsOver(sgAnimeMixer *mixer) { if (mixer->blend_speed != 0.0f) return 0; return 1; }

/* The next step. SG_ANIMEMIXER_SYNC is never set: sf_animecontrol.c keeps two animations in step itself (LinkTimeUpdate). With it only
   the base's time would go on here, and UpdateMixer would work out the target's from it. */
// XBOX 0x00021000 PC 0x00419580
void sgAnimeMixerProceedTime(sgAnimeMixer *mixer)
{
    sgAnime *base = sgAnimeMixerBaseAnime(mixer);
    sgAnime *target = sgAnimeMixerTargetAnime(mixer);
    float base_delta;

    if (mixer->blend_speed != 0.0f) {
        mixer->blend_ratio += mixer->blend_speed;
        if (mixer->blend_ratio >= 1.0f) {
            mixer->blend_ratio = 1.0f;
            mixer->blend_speed = 0.0f;
        }
        if (mixer->blend_ratio <= 0.0f) {
            mixer->blend_ratio = 0.0f;
            mixer->blend_speed = 0.0f;
        }
    }
    if (!(mixer->flag & SG_ANIMEMIXER_SYNC)) {
        sgAnimeProceedTime(base);
        sgAnimeProceedTime(target);
    } else {
        base_delta = sgAnimeDeltaTime(base);
        base_delta += (base_delta / mixer->play_speed_ratio - base_delta) * mixer->blend_ratio;
        sgAnimeProceedDeltaTime(base, base_delta);
    }
}

/* Only the mixing goes on. sf_animecontrol.c, which calls this, moves the animations' time itself. */
// XBOX 0x000210a0 PC 0x00419620
void sgAnimeMixerProceedTimeWithoutAnime(sgAnimeMixer *mixer)
{
    if (mixer->blend_speed != 0.0f) {
        mixer->blend_ratio += mixer->blend_speed;
        if (mixer->blend_ratio >= 1.0f) {
            mixer->blend_ratio = 1.0f;
            mixer->blend_speed = 0.0f;
        }
        if (mixer->blend_ratio <= 0.0f) {
            mixer->blend_ratio = 0.0f;
            mixer->blend_speed = 0.0f;
        }
    }
}

/* The output's bones = between the base's and the target's. No bone ever has SG_BONE_MIXER or SG_BONE_MIXER_ABS, so the ratio is always the mixer's
   and sgBoneAbsLerp is never reached. */
// XBOX 0x000210f0 PC 0x00419670
void sgAnimeMixerMixerExecute(sgAnimeMixer *mixer)
{
    sgAnime *base = sgAnimeMixerBaseAnime(mixer);
    sgAnime *target = sgAnimeMixerTargetAnime(mixer);
    sgAnime *output = sgAnimeMixerOutputAnime(mixer);
    int idx;
    int n_bones;

    n_bones = sgAnimeNBones(base);
    if (n_bones > sgAnimeNBones(target)) n_bones = sgAnimeNBones(target);
    if (n_bones > sgAnimeNBones(output)) n_bones = sgAnimeNBones(output);
    for (idx = 0; idx < n_bones; idx++) {
        float ratio;
        sgBone *base_bone = sgAnimeBone(base, idx);
        sgBone *target_bone = sgAnimeBone(target, idx);
        sgBone *output_bone = sgAnimeBone(output, idx);
        if (sgBoneAnimeMixerCheck(output_bone)) ratio = sgBoneAnimeMixerRatio(output_bone) * sgAnimeMixerRatio(mixer);
        else ratio = sgAnimeMixerRatio(mixer);
        if (sgBoneAnimeMixerAbsLerp(output_bone)) {
            sgBoneAbsLerp(output_bone, base_bone, target_bone, ratio);
        } else {
            sgBoneCalcLocalCoordinate(target_bone);
            sgBoneCalcLocalCoordinate(base_bone);
            sgBoneLocalLerp(output_bone, base_bone, target_bone, ratio);
        }
    }
}

// XBOX 0x00021220 PC 0x004197a0
void sgAnimeMixerUpdateMixer(sgAnimeMixer *mixer)
{
    sgAnime *base = sgAnimeMixerBaseAnime(mixer);
    sgAnime *target = sgAnimeMixerTargetAnime(mixer);
    int cur_time;

    sgAnimeUpdateAnimation(base);
    if (!(mixer->flag & SG_ANIMEMIXER_SYNC)) {
        sgAnimeUpdateAnimation(target);
    } else {
        cur_time = sgAnimeCurrentTime(base);
        sgAnimeSetCurrentTime(target, cur_time * mixer->play_speed_ratio);
        sgAnimeUpdateAnimation(target);
    }
    sgAnimeMixerMixerExecute(mixer);
}

/* one step */
// XBOX 0x00021290 PC 0x00419810
void sgAnimeMixerProcess(sgAnimeMixer *mixer)
{
    sgAnimeMixerUpdateMixer(mixer);
    sgAnimeMixerProceedTime(mixer);
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
