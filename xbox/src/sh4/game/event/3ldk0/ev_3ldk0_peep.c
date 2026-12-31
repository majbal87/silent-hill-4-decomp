/* sh4/game/event/3ldk0/ev_3ldk0_peep.c: what Eileen does in her room, which Henry sees through the hole in the wall. Each thing she does is
   a demo; which one follows which is decided by chance, with three sets of chances for three parts of the story (ev_3ldk_get_peep_level).

   ev_peep_next_demo_decide is asked when Henry looks through the hole, unless ev_3ldk0_peeproom.c, which plays the demo, shows a scene of the story or
   the empty room without asking. It goes by what was chosen last (gamew.pre_demo_index), looks up the function demo_after_... for that, and this draws
   the next from its table. While he goes on looking, demos of the first type follow each other in the same way
   (EileenDemoGetNextDemoIndex_ChangableUndress).

   Her demos are of three types (EIL_DEMO_TYPE_...). Until the end of the building (EVENT_BD_LAST_DEMO_OVER) there are the first two, after it only the
   third. */
#include "ev_3ldk0.h"

/* In the order of EilDemoIndex. is_loop counts only for the first type: 1: another demo may follow it while he looks */
typedef struct { unsigned short demo_no; unsigned char is_loop, demo_type; } EilDemoInfo;
static const EilDemoInfo eil_demo_info[EIL_DEMO_NUM] = {
    { 102, 0, EIL_DEMO_TYPE_CHANGABLE_UNDRESS },
    { 103, 1, EIL_DEMO_TYPE_SINGLE_UNDRESS },
    { 104, 0, EIL_DEMO_TYPE_CHANGABLE_UNDRESS },
    { 105, 1, EIL_DEMO_TYPE_SINGLE_UNDRESS },
    { 107, 0, EIL_DEMO_TYPE_CHANGABLE_UNDRESS },
    { 108, 1, EIL_DEMO_TYPE_SINGLE_DRESSUP },
    { 109, 1, EIL_DEMO_TYPE_SINGLE_UNDRESS },
    { 110, 1, EIL_DEMO_TYPE_SINGLE_UNDRESS },
    { 111, 0, EIL_DEMO_TYPE_CHANGABLE_UNDRESS },
    { 112, 0, EIL_DEMO_TYPE_CHANGABLE_UNDRESS },
    { 113, 1, EIL_DEMO_TYPE_CHANGABLE_UNDRESS },
    { 114, 1, EIL_DEMO_TYPE_CHANGABLE_UNDRESS },
    { 115, 1, EIL_DEMO_TYPE_SINGLE_DRESSUP },
    { 116, 1, EIL_DEMO_TYPE_SINGLE_DRESSUP },
    { 117, 1, EIL_DEMO_TYPE_SINGLE_UNDRESS },
    { 118, 1, EIL_DEMO_TYPE_SINGLE_UNDRESS },
    { 119, 1, EIL_DEMO_TYPE_SINGLE_UNDRESS },
    { 120, 1, EIL_DEMO_TYPE_SINGLE_DRESSUP },
    { 121, 1, EIL_DEMO_TYPE_CHANGABLE_UNDRESS },
    { 123, 1, EIL_DEMO_TYPE_CHANGABLE_UNDRESS },
    { 124, 0, EIL_DEMO_TYPE_CHANGABLE_UNDRESS },
    { 127, 1, EIL_DEMO_TYPE_CHANGABLE_UNDRESS },
    { 128, 1, EIL_DEMO_TYPE_CHANGABLE_UNDRESS },
    { 140, 1, EIL_DEMO_TYPE_CHANGABLE_UNDRESS },
    { 141, 1, EIL_DEMO_TYPE_CHANGABLE_UNDRESS },
    { 142, 1, EIL_DEMO_TYPE_CHANGABLE_UNDRESS },
    { 143, 1, EIL_DEMO_TYPE_CHANGABLE_UNDRESS },
    { 144, 1, EIL_DEMO_TYPE_CHANGABLE_UNDRESS },
    { 145, 1, EIL_DEMO_TYPE_CHANGABLE_UNDRESS },
    { 146, 1, EIL_DEMO_TYPE_CHANGABLE_UNDRESS },
    { 147, 1, EIL_DEMO_TYPE_CHANGABLE_UNDRESS },
    { 148, 1, EIL_DEMO_TYPE_SINGLE_DRESSUP },
    { 149, 1, EIL_DEMO_TYPE_SINGLE_DRESSUP },
    { 0, 0, EIL_DEMO_TYPE_CHANGABLE_UNDRESS }
};

/* For each type: after how many minutes, counted from the last change of the demo, it is drawn again which of the first two types comes; at least, and
   at random up to so much more. The lines for the third type and the two after it are never used; the third has 3 and 5 in the code. */
static const struct { unsigned char base, range; } interval_tbl[] = { { 3, 5 }, { 3, 5 }, { 3, 5 }, { 0, 5 }, { 0, 0 } };

// XBOX 0x000d9da0 PC 0x004d6bf0
int EileenDemoDemoNoToDemoType(int demo_no)
{
    int i;
    int rtv = EIL_DEMO_TYPE_NONE;
    const EilDemoInfo *p = eil_demo_info;

    for (i = 0; i < sizeof(eil_demo_info) / sizeof(eil_demo_info[0]); p++, i++) {
        if (p->demo_no == demo_no) {
            rtv = p->demo_type;
            break;
        }
    }
    return rtv;
}

// XBOX 0x000d9dd0 PC 0x004d6c20
int EileenDemoIndexToDemoNo(EilDemoIndex index)
{
    int demo_no = 0;
    if (index >= 0 && index < EIL_DEMO_NUM) demo_no = eil_demo_info[index].demo_no;
    return demo_no;
}

int EileenDemoIndexToDemoType(EilDemoIndex index)
{
    int demo_type = EIL_DEMO_TYPE_NONE;
    if (index >= 0 && index < EIL_DEMO_NUM) demo_type = eil_demo_info[index].demo_type;
    return demo_type;
}

// XBOX 0x000d9df0 PC 0x004d6c40
int ev_peep_is_loop_demo(int demo_no)
{
    int i;
    const EilDemoInfo *p = eil_demo_info;

    for (i = 0; i < sizeof(eil_demo_info) / sizeof(eil_demo_info[0]); p++, i++) {
        if (p->demo_no == demo_no) return p->is_loop;
    }
    return 0;
}

/* Remembers what she does now. If it is another thing than before, the time begins again (interval_tbl). */
// XBOX 0x000d9e20 PC 0x004d6c70
void Eileen3ldkDemoSet(EilDemoIndex demo_index)
{
    int demo_type;
    unsigned int interval;

    demo_type = EileenDemoIndexToDemoType(demo_index);
    if (demo_type == EIL_DEMO_TYPE_SINGLE_DRESSUP) {
        if (gamew.pre_demo_index != demo_index) {
            gamew.pre_eil_timer = GameGetPlayTime();
            interval = sgMathRandI() % (sfSysEnvFPS() * 300) + sfSysEnvFPS() * 180;
            gamew.eil_interval = interval;
        }
    } else {
        if (gamew.pre_demo_type != demo_type || gamew.pre_demo_index != demo_index) {
            gamew.pre_eil_timer = GameGetPlayTime();
            interval = sgMathRandI() % (interval_tbl[demo_type].range * sfSysEnvFPS() * 60) + interval_tbl[demo_type].base * sfSysEnvFPS() * 60;
            gamew.eil_interval = interval;
        }
    }
    gamew.pre_demo_index = demo_index;
    gamew.pre_demo_type = demo_type;
}

/* Can she be in her room? Not while she sweeps the hallway, before event 18 (he wakes up after the subway), while what belongs to the bell
   (21) or the voice (34b) waits at the front door, or after event 43. */
static int is_event_flag_ok(void)
{
    if (EvIsEileenSweeping()) return 0;
    if (!EVENT_FLAG_CHECK(EVENT_WOKE_AFTER_SUBWAY)) return 0;
    if (ev_3ldk_peepdoor_check_21()) return 0;
    if (ev_3ldk_peepdoor_check_34b()) return 0;
    if (EVENT_FLAG_CHECK(EVENT_PEEPROOM_43_SEEN)) return 0;
    return 1;
}

typedef struct {
    float prob[3];                              /* 0 for each part of the story: up to the water prison, up to the building, after that */
    EilDemoIndex index;                         /* c */
} EilDemoNext;                                  /* 0x10 bytes */

/* Draws one of the n lines by their chances for this part of the story. If these do not add up to 1, the rest stands for "nobody there". It begins at
   a random line, which makes no difference as long as they do not add up to more than 1 (demo_after_nobody_2). */
// XBOX 0x000d9ee0 PC 0x004d6d60
static EilDemoIndex prob_check(const EilDemoNext *s0, int n)
{
    int i;
    float prob;
    float prob_sum;
    int pl;
    int start;
    const EilDemoNext *s;

    prob = sgMathRandF();
    prob_sum = 0.0f;
    pl = ev_3ldk_get_peep_level();
    start = sgMathRandI() % n;
    for (i = 0; i < n; i++) {
        s = &s0[(start + i) % n];
        prob_sum += s->prob[pl];
        if (prob_sum >= prob) return s->index;
    }
    return EIL_DEMO_NOBODY;
}

// XBOX 0x000d9f60 PC 0x004d6de0
static EilDemoIndex demo_after_with_super(void)
{
    static const EilDemoNext state[] = {
        { { 1.0f, 1.0f, 1.0f }, EIL_DEMO_NOBODY }
    };
    return prob_check(state, sizeof(state) / sizeof(state[0]));
}

// XBOX 0x000d9f80 PC 0x004d6e00
static EilDemoIndex demo_after_standup_and_runaway(void)
{
    static const EilDemoNext state[] = {
        { { 0.0f, 0.0f, 0.02f }, EIL_DEMO_WITH_SUPER }, { { 0.4f, 0.4f, 0.39f }, EIL_DEMO_L_TO_R_FAST },
        { { 0.3f, 0.3f, 0.3f }, EIL_DEMO_TELEPHONE }, { { 0.3f, 0.3f, 0.29f }, EIL_DEMO_NOBODY }
    };
    return prob_check(state, sizeof(state) / sizeof(state[0]));
}

// XBOX 0x000d9fa0 PC 0x004d6e20
static EilDemoIndex demo_after_r_to_l(void)
{
    static const EilDemoNext state[] = {
        { { 0.0f, 0.0f, 0.02f }, EIL_DEMO_WITH_SUPER }, { { 0.4f, 0.4f, 0.39f }, EIL_DEMO_L_TO_R_FAST },
        { { 0.3f, 0.3f, 0.3f }, EIL_DEMO_TELEPHONE }, { { 0.3f, 0.3f, 0.29f }, EIL_DEMO_NOBODY }
    };
    return prob_check(state, sizeof(state) / sizeof(state[0]));
}

// XBOX 0x000d9fc0 PC 0x004d6e40
static EilDemoIndex demo_after_r_to_l_fast(void)
{
    static const EilDemoNext state[] = {
        { { 0.0f, 0.0f, 0.02f }, EIL_DEMO_WITH_SUPER }, { { 0.4f, 0.4f, 0.39f }, EIL_DEMO_L_TO_R_FAST },
        { { 0.3f, 0.3f, 0.3f }, EIL_DEMO_TELEPHONE }, { { 0.3f, 0.3f, 0.29f }, EIL_DEMO_NOBODY }
    };
    return prob_check(state, sizeof(state) / sizeof(state[0]));
}

// XBOX 0x000d9fe0 PC 0x004d6e60
static EilDemoIndex demo_after_telephon(void)
{
    static const EilDemoNext state[] = {
        { { 0.0f, 0.0f, 0.0f }, EIL_DEMO_WITH_SUPER }, { { 0.65f, 0.65f, 0.65f }, EIL_DEMO_L_TO_R_FAST },
        { { 0.35f, 0.35f, 0.35f }, EIL_DEMO_NOBODY }
    };
    return prob_check(state, sizeof(state) / sizeof(state[0]));
}

// XBOX 0x000da000 PC 0x004d6e80
static EilDemoIndex demo_after_cross_leg(void)
{
    static const EilDemoNext state[] = {
        { { 0.2f, 0.0f, 0.03f }, EIL_DEMO_CROSS_LEGS }, { { 0.5f, 0.15f, 0.02f }, EIL_DEMO_BLANK },
        { { 0.0f, 0.0f, 0.1f }, EIL_DEMO_NOTICE }, { { 0.0f, 0.15f, 0.0f }, EIL_DEMO_TV1 }, { { 0.0f, 0.15f, 0.0f }, EIL_DEMO_TV2 },
        { { 0.0f, 0.15f, 0.0f }, EIL_DEMO_TV3 }, { { 0.0f, 0.15f, 0.0f }, EIL_DEMO_TV4 }, { { 0.0f, 0.15f, 0.0f }, EIL_DEMO_TV5 },
        { { 0.0f, 0.0f, 0.15f }, EIL_DEMO_TV6 }, { { 0.0f, 0.0f, 0.15f }, EIL_DEMO_TV7 }, { { 0.0f, 0.0f, 0.15f }, EIL_DEMO_TV8 },
        { { 0.0f, 0.0f, 0.15f }, EIL_DEMO_TV9 }, { { 0.0f, 0.0f, 0.15f }, EIL_DEMO_TV10 },
        { { 0.3f, 0.1f, 0.1f }, EIL_DEMO_STANDUP_AND_RUNAWAY }
    };

    return prob_check(state, sizeof(state) / sizeof(state[0]));
}

// XBOX 0x000da020 PC 0x004d6ea0
static EilDemoIndex demo_after_blank(void)
{
    static const EilDemoNext state[] = {
        { { 0.3f, 0.2f, 0.05f }, EIL_DEMO_CROSS_LEGS }, { { 0.4f, 0.0f, 0.0f }, EIL_DEMO_BLANK },
        { { 0.0f, 0.0f, 0.15f }, EIL_DEMO_NOTICE }, { { 0.0f, 0.15f, 0.0f }, EIL_DEMO_TV1 }, { { 0.0f, 0.15f, 0.0f }, EIL_DEMO_TV2 },
        { { 0.0f, 0.15f, 0.0f }, EIL_DEMO_TV3 }, { { 0.0f, 0.15f, 0.0f }, EIL_DEMO_TV4 }, { { 0.0f, 0.15f, 0.0f }, EIL_DEMO_TV5 },
        { { 0.0f, 0.0f, 0.15f }, EIL_DEMO_TV6 }, { { 0.0f, 0.0f, 0.15f }, EIL_DEMO_TV7 }, { { 0.0f, 0.0f, 0.15f }, EIL_DEMO_TV8 },
        { { 0.0f, 0.0f, 0.15f }, EIL_DEMO_TV9 }, { { 0.0f, 0.0f, 0.15f }, EIL_DEMO_TV10 },
        { { 0.3f, 0.05f, 0.05f }, EIL_DEMO_STANDUP_AND_RUNAWAY }
    };

    return prob_check(state, sizeof(state) / sizeof(state[0]));
}

// XBOX 0x000da040 PC 0x004d6ec0
static EilDemoIndex demo_after_notice(void)
{
    static const EilDemoNext state[] = {
        { { 0.0f, 0.0f, 0.1f }, EIL_DEMO_CROSS_LEGS }, { { 0.0f, 0.0f, 0.1f }, EIL_DEMO_BLANK },
        { { 0.0f, 0.0f, 0.0f }, EIL_DEMO_NOTICE }, { { 0.0f, 0.0f, 0.0f }, EIL_DEMO_TV1 }, { { 0.0f, 0.0f, 0.0f }, EIL_DEMO_TV2 },
        { { 0.0f, 0.0f, 0.0f }, EIL_DEMO_TV3 }, { { 0.0f, 0.0f, 0.0f }, EIL_DEMO_TV4 }, { { 0.0f, 0.0f, 0.0f }, EIL_DEMO_TV5 },
        { { 0.0f, 0.0f, 0.15f }, EIL_DEMO_TV6 }, { { 0.0f, 0.0f, 0.15f }, EIL_DEMO_TV7 }, { { 0.0f, 0.0f, 0.1f }, EIL_DEMO_TV8 },
        { { 0.0f, 0.0f, 0.1f }, EIL_DEMO_TV9 }, { { 0.0f, 0.0f, 0.1f }, EIL_DEMO_TV10 },
        { { 0.0f, 0.0f, 0.2f }, EIL_DEMO_STANDUP_AND_RUNAWAY }
    };

    return prob_check(state, sizeof(state) / sizeof(state[0]));
}

// XBOX 0x000da060 PC 0x004d6ee0
static EilDemoIndex demo_after_tv1(void)
{
    static const EilDemoNext state[] = {
        { { 0.0f, 0.05f, 0.0f }, EIL_DEMO_CROSS_LEGS }, { { 1.0f, 0.05f, 1.0f }, EIL_DEMO_BLANK },
        { { 0.0f, 0.05f, 0.0f }, EIL_DEMO_NOTICE }, { { 0.0f, 0.16f, 0.0f }, EIL_DEMO_TV1 }, { { 0.0f, 0.16f, 0.0f }, EIL_DEMO_TV2 },
        { { 0.0f, 0.16f, 0.0f }, EIL_DEMO_TV3 }, { { 0.0f, 0.16f, 0.0f }, EIL_DEMO_TV4 }, { { 0.0f, 0.16f, 0.0f }, EIL_DEMO_TV5 },
        { { 0.0f, 0.0f, 0.0f }, EIL_DEMO_TV6 }, { { 0.0f, 0.0f, 0.0f }, EIL_DEMO_TV7 }, { { 0.0f, 0.0f, 0.0f }, EIL_DEMO_TV8 },
        { { 0.0f, 0.0f, 0.0f }, EIL_DEMO_TV9 }, { { 0.0f, 0.0f, 0.0f }, EIL_DEMO_TV10 },
        { { 0.0f, 0.05f, 0.0f }, EIL_DEMO_STANDUP_AND_RUNAWAY }
    };

    return prob_check(state, sizeof(state) / sizeof(state[0]));
}

// XBOX 0x000da080 PC 0x004d6f00
static EilDemoIndex demo_after_tv2(void)
{
    static const EilDemoNext state[] = {
        { { 0.0f, 0.05f, 0.0f }, EIL_DEMO_CROSS_LEGS }, { { 1.0f, 0.05f, 1.0f }, EIL_DEMO_BLANK },
        { { 0.0f, 0.05f, 0.0f }, EIL_DEMO_NOTICE }, { { 0.0f, 0.16f, 0.0f }, EIL_DEMO_TV1 }, { { 0.0f, 0.16f, 0.0f }, EIL_DEMO_TV2 },
        { { 0.0f, 0.16f, 0.0f }, EIL_DEMO_TV3 }, { { 0.0f, 0.16f, 0.0f }, EIL_DEMO_TV4 }, { { 0.0f, 0.16f, 0.0f }, EIL_DEMO_TV5 },
        { { 0.0f, 0.0f, 0.0f }, EIL_DEMO_TV6 }, { { 0.0f, 0.0f, 0.0f }, EIL_DEMO_TV7 }, { { 0.0f, 0.0f, 0.0f }, EIL_DEMO_TV8 },
        { { 0.0f, 0.0f, 0.0f }, EIL_DEMO_TV9 }, { { 0.0f, 0.0f, 0.0f }, EIL_DEMO_TV10 },
        { { 0.0f, 0.05f, 0.0f }, EIL_DEMO_STANDUP_AND_RUNAWAY }
    };

    return prob_check(state, sizeof(state) / sizeof(state[0]));
}

// XBOX 0x000da0a0 PC 0x004d6f20
static EilDemoIndex demo_after_tv3(void)
{
    static const EilDemoNext state[] = {
        { { 0.0f, 0.05f, 0.0f }, EIL_DEMO_CROSS_LEGS }, { { 1.0f, 0.05f, 1.0f }, EIL_DEMO_BLANK },
        { { 0.0f, 0.05f, 0.0f }, EIL_DEMO_NOTICE }, { { 0.0f, 0.16f, 0.0f }, EIL_DEMO_TV1 }, { { 0.0f, 0.16f, 0.0f }, EIL_DEMO_TV2 },
        { { 0.0f, 0.16f, 0.0f }, EIL_DEMO_TV3 }, { { 0.0f, 0.16f, 0.0f }, EIL_DEMO_TV4 }, { { 0.0f, 0.16f, 0.0f }, EIL_DEMO_TV5 },
        { { 0.0f, 0.0f, 0.0f }, EIL_DEMO_TV6 }, { { 0.0f, 0.0f, 0.0f }, EIL_DEMO_TV7 }, { { 0.0f, 0.0f, 0.0f }, EIL_DEMO_TV8 },
        { { 0.0f, 0.0f, 0.0f }, EIL_DEMO_TV9 }, { { 0.0f, 0.0f, 0.0f }, EIL_DEMO_TV10 },
        { { 0.0f, 0.05f, 0.0f }, EIL_DEMO_STANDUP_AND_RUNAWAY }
    };

    return prob_check(state, sizeof(state) / sizeof(state[0]));
}

// XBOX 0x000da0c0 PC 0x004d6f40
static EilDemoIndex demo_after_tv4(void)
{
    static const EilDemoNext state[] = {
        { { 0.0f, 0.05f, 0.0f }, EIL_DEMO_CROSS_LEGS }, { { 1.0f, 0.05f, 1.0f }, EIL_DEMO_BLANK },
        { { 0.0f, 0.05f, 0.0f }, EIL_DEMO_NOTICE }, { { 0.0f, 0.16f, 0.0f }, EIL_DEMO_TV1 }, { { 0.0f, 0.16f, 0.0f }, EIL_DEMO_TV2 },
        { { 0.0f, 0.16f, 0.0f }, EIL_DEMO_TV3 }, { { 0.0f, 0.16f, 0.0f }, EIL_DEMO_TV4 }, { { 0.0f, 0.16f, 0.0f }, EIL_DEMO_TV5 },
        { { 0.0f, 0.0f, 0.0f }, EIL_DEMO_TV6 }, { { 0.0f, 0.0f, 0.0f }, EIL_DEMO_TV7 }, { { 0.0f, 0.0f, 0.0f }, EIL_DEMO_TV8 },
        { { 0.0f, 0.0f, 0.0f }, EIL_DEMO_TV9 }, { { 0.0f, 0.0f, 0.0f }, EIL_DEMO_TV10 },
        { { 0.0f, 0.05f, 0.0f }, EIL_DEMO_STANDUP_AND_RUNAWAY }
    };

    return prob_check(state, sizeof(state) / sizeof(state[0]));
}

// XBOX 0x000da0e0 PC 0x004d6f60
static EilDemoIndex demo_after_tv5(void)
{
    static const EilDemoNext state[] = {
        { { 0.0f, 0.05f, 0.0f }, EIL_DEMO_CROSS_LEGS }, { { 1.0f, 0.05f, 1.0f }, EIL_DEMO_BLANK },
        { { 0.0f, 0.05f, 0.0f }, EIL_DEMO_NOTICE }, { { 0.0f, 0.16f, 0.0f }, EIL_DEMO_TV1 }, { { 0.0f, 0.16f, 0.0f }, EIL_DEMO_TV2 },
        { { 0.0f, 0.16f, 0.0f }, EIL_DEMO_TV3 }, { { 0.0f, 0.16f, 0.0f }, EIL_DEMO_TV4 }, { { 0.0f, 0.16f, 0.0f }, EIL_DEMO_TV5 },
        { { 0.0f, 0.0f, 0.0f }, EIL_DEMO_TV6 }, { { 0.0f, 0.0f, 0.0f }, EIL_DEMO_TV7 }, { { 0.0f, 0.0f, 0.0f }, EIL_DEMO_TV8 },
        { { 0.0f, 0.0f, 0.0f }, EIL_DEMO_TV9 }, { { 0.0f, 0.0f, 0.0f }, EIL_DEMO_TV10 },
        { { 0.0f, 0.05f, 0.0f }, EIL_DEMO_STANDUP_AND_RUNAWAY }
    };

    return prob_check(state, sizeof(state) / sizeof(state[0]));
}

// XBOX 0x000da100 PC 0x004d6f80
static EilDemoIndex demo_after_tv6(void)
{
    static const EilDemoNext state[] = {
        { { 0.0f, 0.0f, 0.05f }, EIL_DEMO_CROSS_LEGS }, { { 1.0f, 1.0f, 0.05f }, EIL_DEMO_BLANK },
        { { 0.0f, 0.0f, 0.05f }, EIL_DEMO_NOTICE }, { { 0.0f, 0.0f, 0.0f }, EIL_DEMO_TV1 }, { { 0.0f, 0.0f, 0.0f }, EIL_DEMO_TV2 },
        { { 0.0f, 0.0f, 0.0f }, EIL_DEMO_TV3 }, { { 0.0f, 0.0f, 0.0f }, EIL_DEMO_TV4 }, { { 0.0f, 0.0f, 0.0f }, EIL_DEMO_TV5 },
        { { 0.0f, 0.0f, 0.16f }, EIL_DEMO_TV6 }, { { 0.0f, 0.0f, 0.16f }, EIL_DEMO_TV7 }, { { 0.0f, 0.0f, 0.16f }, EIL_DEMO_TV8 },
        { { 0.0f, 0.0f, 0.16f }, EIL_DEMO_TV9 }, { { 0.0f, 0.0f, 0.16f }, EIL_DEMO_TV10 },
        { { 0.0f, 0.0f, 0.05f }, EIL_DEMO_STANDUP_AND_RUNAWAY }
    };

    return prob_check(state, sizeof(state) / sizeof(state[0]));
}

// XBOX 0x000da120 PC 0x004d6fa0
static EilDemoIndex demo_after_tv7(void)
{
    static const EilDemoNext state[] = {
        { { 0.0f, 0.0f, 0.05f }, EIL_DEMO_CROSS_LEGS }, { { 1.0f, 1.0f, 0.05f }, EIL_DEMO_BLANK },
        { { 0.0f, 0.0f, 0.05f }, EIL_DEMO_NOTICE }, { { 0.0f, 0.0f, 0.0f }, EIL_DEMO_TV1 }, { { 0.0f, 0.0f, 0.0f }, EIL_DEMO_TV2 },
        { { 0.0f, 0.0f, 0.0f }, EIL_DEMO_TV3 }, { { 0.0f, 0.0f, 0.0f }, EIL_DEMO_TV4 }, { { 0.0f, 0.0f, 0.0f }, EIL_DEMO_TV5 },
        { { 0.0f, 0.0f, 0.16f }, EIL_DEMO_TV6 }, { { 0.0f, 0.0f, 0.16f }, EIL_DEMO_TV7 }, { { 0.0f, 0.0f, 0.16f }, EIL_DEMO_TV8 },
        { { 0.0f, 0.0f, 0.16f }, EIL_DEMO_TV9 }, { { 0.0f, 0.0f, 0.16f }, EIL_DEMO_TV10 },
        { { 0.0f, 0.0f, 0.05f }, EIL_DEMO_STANDUP_AND_RUNAWAY }
    };

    return prob_check(state, sizeof(state) / sizeof(state[0]));
}

// XBOX 0x000da140 PC 0x004d6fc0
static EilDemoIndex demo_after_tv8(void)
{
    static const EilDemoNext state[] = {
        { { 0.0f, 0.0f, 0.05f }, EIL_DEMO_CROSS_LEGS }, { { 1.0f, 1.0f, 0.05f }, EIL_DEMO_BLANK },
        { { 0.0f, 0.0f, 0.05f }, EIL_DEMO_NOTICE }, { { 0.0f, 0.0f, 0.0f }, EIL_DEMO_TV1 }, { { 0.0f, 0.0f, 0.0f }, EIL_DEMO_TV2 },
        { { 0.0f, 0.0f, 0.0f }, EIL_DEMO_TV3 }, { { 0.0f, 0.0f, 0.0f }, EIL_DEMO_TV4 }, { { 0.0f, 0.0f, 0.0f }, EIL_DEMO_TV5 },
        { { 0.0f, 0.0f, 0.16f }, EIL_DEMO_TV6 }, { { 0.0f, 0.0f, 0.16f }, EIL_DEMO_TV7 }, { { 0.0f, 0.0f, 0.16f }, EIL_DEMO_TV8 },
        { { 0.0f, 0.0f, 0.16f }, EIL_DEMO_TV9 }, { { 0.0f, 0.0f, 0.16f }, EIL_DEMO_TV10 },
        { { 0.0f, 0.0f, 0.05f }, EIL_DEMO_STANDUP_AND_RUNAWAY }
    };

    return prob_check(state, sizeof(state) / sizeof(state[0]));
}

// XBOX 0x000da160 PC 0x004d6fe0
static EilDemoIndex demo_after_tv9(void)
{
    static const EilDemoNext state[] = {
        { { 0.0f, 0.0f, 0.05f }, EIL_DEMO_CROSS_LEGS }, { { 1.0f, 1.0f, 0.05f }, EIL_DEMO_BLANK },
        { { 0.0f, 0.0f, 0.05f }, EIL_DEMO_NOTICE }, { { 0.0f, 0.0f, 0.0f }, EIL_DEMO_TV1 }, { { 0.0f, 0.0f, 0.0f }, EIL_DEMO_TV2 },
        { { 0.0f, 0.0f, 0.0f }, EIL_DEMO_TV3 }, { { 0.0f, 0.0f, 0.0f }, EIL_DEMO_TV4 }, { { 0.0f, 0.0f, 0.0f }, EIL_DEMO_TV5 },
        { { 0.0f, 0.0f, 0.16f }, EIL_DEMO_TV6 }, { { 0.0f, 0.0f, 0.16f }, EIL_DEMO_TV7 }, { { 0.0f, 0.0f, 0.16f }, EIL_DEMO_TV8 },
        { { 0.0f, 0.0f, 0.16f }, EIL_DEMO_TV9 }, { { 0.0f, 0.0f, 0.16f }, EIL_DEMO_TV10 },
        { { 0.0f, 0.0f, 0.05f }, EIL_DEMO_STANDUP_AND_RUNAWAY }
    };

    return prob_check(state, sizeof(state) / sizeof(state[0]));
}

// XBOX 0x000da180 PC 0x004d7000
static EilDemoIndex demo_after_tv10(void)
{
    static const EilDemoNext state[] = {
        { { 0.0f, 0.0f, 0.05f }, EIL_DEMO_CROSS_LEGS }, { { 1.0f, 1.0f, 0.05f }, EIL_DEMO_BLANK },
        { { 0.0f, 0.0f, 0.05f }, EIL_DEMO_NOTICE }, { { 0.0f, 0.0f, 0.0f }, EIL_DEMO_TV1 }, { { 0.0f, 0.0f, 0.0f }, EIL_DEMO_TV2 },
        { { 0.0f, 0.0f, 0.0f }, EIL_DEMO_TV3 }, { { 0.0f, 0.0f, 0.0f }, EIL_DEMO_TV4 }, { { 0.0f, 0.0f, 0.0f }, EIL_DEMO_TV5 },
        { { 0.0f, 0.0f, 0.16f }, EIL_DEMO_TV6 }, { { 0.0f, 0.0f, 0.16f }, EIL_DEMO_TV7 }, { { 0.0f, 0.0f, 0.16f }, EIL_DEMO_TV8 },
        { { 0.0f, 0.0f, 0.16f }, EIL_DEMO_TV9 }, { { 0.0f, 0.0f, 0.16f }, EIL_DEMO_TV10 },
        { { 0.0f, 0.0f, 0.05f }, EIL_DEMO_STANDUP_AND_RUNAWAY }
    };

    return prob_check(state, sizeof(state) / sizeof(state[0]));
}

// XBOX 0x000da1a0 PC 0x004d7020
static EilDemoIndex demo_after_l_to_r_fast(void)
{
    static const EilDemoNext state[] = {
        { { 0.65f, 0.3f, 0.3f }, EIL_DEMO_R_TO_L }, { { 0.0f, 0.35f, 0.3f }, EIL_DEMO_R_TO_L_FAST },
        { { 0.0f, 0.0f, 0.1f }, EIL_DEMO_STRETCH }, { { 0.35f, 0.35f, 0.3f }, EIL_DEMO_NOBODY }
    };
    return prob_check(state, sizeof(state) / sizeof(state[0]));
}

// XBOX 0x000da1c0 PC 0x004d7040
static EilDemoIndex demo_after_stretch(void)
{
    static const EilDemoNext state[] = {
        { { 0.65f, 0.35f, 0.35f }, EIL_DEMO_R_TO_L }, { { 0.0f, 0.3f, 0.3f }, EIL_DEMO_R_TO_L_FAST },
        { { 0.35f, 0.35f, 0.35f }, EIL_DEMO_NOBODY }
    };
    return prob_check(state, sizeof(state) / sizeof(state[0]));
}

/* These two are for a room that was empty: this one if the last type was the first ... */
static EilDemoIndex demo_after_nobody_1(void)
{
    static const EilDemoNext state[] = {
        { { 0.3f, 0.1f, 0.1f }, EIL_DEMO_CROSS_LEGS }, { { 0.35f, 0.1f, 0.1f }, EIL_DEMO_BLANK },
        { { 0.0f, 0.0f, 0.0f }, EIL_DEMO_NOTICE }, { { 0.0f, 0.1f, 0.0f }, EIL_DEMO_TV1 }, { { 0.0f, 0.1f, 0.0f }, EIL_DEMO_TV2 },
        { { 0.0f, 0.1f, 0.0f }, EIL_DEMO_TV3 }, { { 0.0f, 0.1f, 0.0f }, EIL_DEMO_TV4 }, { { 0.0f, 0.1f, 0.0f }, EIL_DEMO_TV5 },
        { { 0.0f, 0.0f, 0.1f }, EIL_DEMO_TV6 }, { { 0.0f, 0.0f, 0.1f }, EIL_DEMO_TV7 }, { { 0.0f, 0.0f, 0.1f }, EIL_DEMO_TV8 },
        { { 0.0f, 0.0f, 0.1f }, EIL_DEMO_TV9 }, { { 0.0f, 0.0f, 0.1f }, EIL_DEMO_TV10 },
        { { 0.0f, 0.0f, 0.1f }, EIL_DEMO_STANDUP_AND_RUNAWAY }, { { 0.35f, 0.3f, 0.2f }, EIL_DEMO_NOBODY }
    };

    return prob_check(state, sizeof(state) / sizeof(state[0]));
}

// XBOX 0x000da1e0 PC 0x004d7060
static EilDemoIndex demo_after_sleeping(void)
{
    static const EilDemoNext state[] = {
        { { 0.8f, 0.4f, 0.4f }, EIL_DEMO_SLEEPING }, { { 0.1f, 0.1f, 0.1f }, EIL_DEMO_LIE_READING },
        { { 0.0f, 0.0f, 0.0f }, EIL_DEMO_SITTING }, { { 0.0f, 0.4f, 0.4f }, EIL_DEMO_SLEEPING2 },
        { { 0.0f, 0.0f, 0.0f }, EIL_DEMO_SHAVING }, { { 0.0f, 0.0f, 0.0f }, EIL_DEMO_READING },
        { { 0.0f, 0.0f, 0.0f }, EIL_DEMO_EATING }, { { 0.1f, 0.1f, 0.1f }, EIL_DEMO_NOBODY }
    };

    return prob_check(state, sizeof(state) / sizeof(state[0]));
}

// XBOX 0x000da200 PC 0x004d7080
static EilDemoIndex demo_after_lie_reading(void)
{
    static const EilDemoNext state[] = {
        { { 0.3f, 0.1f, 0.1f }, EIL_DEMO_SLEEPING }, { { 0.6f, 0.3f, 0.3f }, EIL_DEMO_LIE_READING },
        { { 0.0f, 0.0f, 0.0f }, EIL_DEMO_SITTING }, { { 0.0f, 0.1f, 0.1f }, EIL_DEMO_SLEEPING2 },
        { { 0.0f, 0.0f, 0.0f }, EIL_DEMO_SHAVING }, { { 0.0f, 0.4f, 0.4f }, EIL_DEMO_READING },
        { { 0.0f, 0.0f, 0.0f }, EIL_DEMO_EATING }, { { 0.1f, 0.1f, 0.1f }, EIL_DEMO_NOBODY }
    };

    return prob_check(state, sizeof(state) / sizeof(state[0]));
}

// XBOX 0x000da220 PC 0x004d70a0
static EilDemoIndex demo_after_shaving(void)
{
    static const EilDemoNext state[] = {
        { { 0.0f, 0.0f, 0.0f }, EIL_DEMO_SLEEPING }, { { 0.0f, 0.0f, 0.0f }, EIL_DEMO_LIE_READING },
        { { 0.0f, 0.0f, 0.2f }, EIL_DEMO_SITTING }, { { 0.0f, 0.0f, 0.0f }, EIL_DEMO_SLEEPING2 },
        { { 0.0f, 0.0f, 0.6f }, EIL_DEMO_SHAVING }, { { 0.0f, 0.0f, 0.0f }, EIL_DEMO_READING },
        { { 0.0f, 0.0f, 0.0f }, EIL_DEMO_EATING }, { { 1.0f, 1.0f, 0.2f }, EIL_DEMO_NOBODY }
    };

    return prob_check(state, sizeof(state) / sizeof(state[0]));
}

// XBOX 0x000da240 PC 0x004d70c0
static EilDemoIndex demo_after_eating(void)
{
    static const EilDemoNext state[] = {
        { { 0.0f, 0.0f, 0.1f }, EIL_DEMO_SLEEPING }, { { 0.0f, 0.0f, 0.0f }, EIL_DEMO_LIE_READING },
        { { 0.0f, 0.0f, 0.1f }, EIL_DEMO_SITTING }, { { 0.0f, 0.0f, 0.1f }, EIL_DEMO_SLEEPING2 },
        { { 0.0f, 0.0f, 0.0f }, EIL_DEMO_SHAVING }, { { 0.0f, 0.0f, 0.0f }, EIL_DEMO_READING },
        { { 0.0f, 0.0f, 0.35f }, EIL_DEMO_EATING }, { { 1.0f, 1.0f, 0.35f }, EIL_DEMO_NOBODY }
    };

    return prob_check(state, sizeof(state) / sizeof(state[0]));
}

// XBOX 0x000da260 PC 0x004d70e0
static EilDemoIndex demo_after_sleeping2(void)
{
    static const EilDemoNext state[] = {
        { { 0.0f, 0.4f, 0.4f }, EIL_DEMO_SLEEPING }, { { 0.0f, 0.1f, 0.1f }, EIL_DEMO_LIE_READING },
        { { 0.0f, 0.0f, 0.0f }, EIL_DEMO_SITTING }, { { 0.0f, 0.4f, 0.4f }, EIL_DEMO_SLEEPING2 },
        { { 0.0f, 0.0f, 0.0f }, EIL_DEMO_SHAVING }, { { 0.0f, 0.0f, 0.0f }, EIL_DEMO_READING },
        { { 0.0f, 0.0f, 0.0f }, EIL_DEMO_EATING }, { { 1.0f, 0.1f, 0.1f }, EIL_DEMO_NOBODY }
    };

    return prob_check(state, sizeof(state) / sizeof(state[0]));
}

// XBOX 0x000da280 PC 0x004d7100
static EilDemoIndex demo_after_sitting(void)
{
    static const EilDemoNext state[] = {
        { { 0.0f, 0.1f, 0.1f }, EIL_DEMO_SLEEPING }, { { 0.0f, 0.3f, 0.1f }, EIL_DEMO_LIE_READING },
        { { 0.0f, 0.05f, 0.2f }, EIL_DEMO_SITTING }, { { 0.0f, 0.05f, 0.1f }, EIL_DEMO_SLEEPING2 },
        { { 0.0f, 0.0f, 0.1f }, EIL_DEMO_SHAVING }, { { 0.0f, 0.4f, 0.3f }, EIL_DEMO_READING },
        { { 0.0f, 0.0f, 0.0f }, EIL_DEMO_EATING }, { { 1.0f, 0.1f, 0.1f }, EIL_DEMO_NOBODY }
    };

    return prob_check(state, sizeof(state) / sizeof(state[0]));
}

// XBOX 0x000da2a0 PC 0x004d7120
static EilDemoIndex demo_after_reading(void)
{
    static const EilDemoNext state[] = {
        { { 0.0f, 0.05f, 0.05f }, EIL_DEMO_SLEEPING }, { { 0.0f, 0.3f, 0.3f }, EIL_DEMO_LIE_READING },
        { { 0.0f, 0.0f, 0.0f }, EIL_DEMO_SITTING }, { { 0.0f, 0.05f, 0.05f }, EIL_DEMO_SLEEPING2 },
        { { 0.0f, 0.0f, 0.0f }, EIL_DEMO_SHAVING }, { { 0.0f, 0.5f, 0.5f }, EIL_DEMO_READING },
        { { 0.0f, 0.0f, 0.0f }, EIL_DEMO_EATING }, { { 1.0f, 0.1f, 0.1f }, EIL_DEMO_NOBODY }
    };

    return prob_check(state, sizeof(state) / sizeof(state[0]));
}

/* ... and this one if it was the second.
   BUG (original): the chances of the second part of the story add up to 1.5. So some come more rarely than the table says, depending on where
   prob_check begins; a player cannot tell. */
static EilDemoIndex demo_after_nobody_2(void)
{
    static const EilDemoNext state[] = {
        { { 0.3f, 0.0f, 0.0f }, EIL_DEMO_SLEEPING }, { { 0.3f, 0.0f, 0.0f }, EIL_DEMO_LIE_READING },
        { { 0.0f, 0.3f, 0.0f }, EIL_DEMO_SITTING }, { { 0.0f, 0.2f, 0.0f }, EIL_DEMO_SLEEPING2 },
        { { 0.0f, 0.3f, 0.15f }, EIL_DEMO_SHAVING }, { { 0.0f, 0.5f, 0.4f }, EIL_DEMO_READING },       /* XBOX: 0.15; the PC has 0.2 */
        { { 0.0f, 0.0f, 0.05f }, EIL_DEMO_EATING }, { { 0.4f, 0.2f, 0.4f }, EIL_DEMO_NOBODY }           /* XBOX: 0.05; the PC has 0 */
    };

    return prob_check(state, sizeof(state) / sizeof(state[0]));
}

// XBOX 0x000da2c0 PC 0x004d7140
static EilDemoIndex demo_after_makeup(void)
{
    static const EilDemoNext state[] = {
        { { 0.6f, 0.6f, 0.6f }, EIL_DEMO_MAKEUP }, { { 0.0f, 0.0f, 0.0f }, EIL_DEMO_MANICURE },
        { { 0.0f, 0.0f, 0.0f }, EIL_DEMO_PEDICURE }, { { 0.2f, 0.2f, 0.2f }, EIL_DEMO_THINKING },
        { { 0.0f, 0.0f, 0.0f }, EIL_DEMO_SLEEPING3 }, { { 0.0f, 0.0f, 0.0f }, EIL_DEMO_SLEEPING4 },
        { { 0.2f, 0.2f, 0.2f }, EIL_DEMO_NOBODY }
    };

    return prob_check(state, sizeof(state) / sizeof(state[0]));
}

// XBOX 0x000da2e0 PC 0x004d7160
static EilDemoIndex demo_after_manicure(void)
{
    static const EilDemoNext state[] = {
        { { 0.0f, 0.0f, 0.0f }, EIL_DEMO_MAKEUP }, { { 0.6f, 0.6f, 0.6f }, EIL_DEMO_MANICURE },
        { { 0.2f, 0.2f, 0.2f }, EIL_DEMO_PEDICURE }, { { 0.1f, 0.1f, 0.1f }, EIL_DEMO_THINKING },
        { { 0.0f, 0.0f, 0.0f }, EIL_DEMO_SLEEPING3 }, { { 0.0f, 0.0f, 0.0f }, EIL_DEMO_SLEEPING4 },
        { { 0.1f, 0.1f, 0.1f }, EIL_DEMO_NOBODY }
    };

    return prob_check(state, sizeof(state) / sizeof(state[0]));
}

// XBOX 0x000da300 PC 0x004d7180
static EilDemoIndex demo_after_pedicure(void)
{
    static const EilDemoNext state[] = {
        { { 0.2f, 0.2f, 0.2f }, EIL_DEMO_MAKEUP }, { { 0.0f, 0.0f, 0.0f }, EIL_DEMO_MANICURE },
        { { 0.6f, 0.6f, 0.6f }, EIL_DEMO_PEDICURE }, { { 0.1f, 0.1f, 0.1f }, EIL_DEMO_THINKING },
        { { 0.0f, 0.0f, 0.0f }, EIL_DEMO_SLEEPING3 }, { { 0.0f, 0.0f, 0.0f }, EIL_DEMO_SLEEPING4 },
        { { 0.1f, 0.1f, 0.1f }, EIL_DEMO_NOBODY }
    };

    return prob_check(state, sizeof(state) / sizeof(state[0]));
}

// XBOX 0x000da320 PC 0x004d71a0
static EilDemoIndex demo_after_round(void)
{
    static const EilDemoNext state[] = {
        { { 0.05f, 0.05f, 0.05f }, EIL_DEMO_MAKEUP }, { { 0.05f, 0.05f, 0.05f }, EIL_DEMO_MANICURE },
        { { 0.05f, 0.05f, 0.05f }, EIL_DEMO_PEDICURE }, { { 0.4f, 0.4f, 0.4f }, EIL_DEMO_THINKING },
        { { 0.1f, 0.1f, 0.1f }, EIL_DEMO_SLEEPING3 }, { { 0.1f, 0.1f, 0.1f }, EIL_DEMO_SLEEPING4 },
        { { 0.25f, 0.25f, 0.25f }, EIL_DEMO_NOBODY }
    };

    return prob_check(state, sizeof(state) / sizeof(state[0]));
}

// XBOX 0x000da340 PC 0x004d71c0
static EilDemoIndex demo_after_sleeping_3(void)
{
    static const EilDemoNext state[] = {
        { { 0.0f, 0.0f, 0.0f }, EIL_DEMO_MAKEUP }, { { 0.0f, 0.0f, 0.0f }, EIL_DEMO_MANICURE },
        { { 0.0f, 0.0f, 0.0f }, EIL_DEMO_PEDICURE }, { { 0.3f, 0.3f, 0.3f }, EIL_DEMO_THINKING },
        { { 0.3f, 0.3f, 0.3f }, EIL_DEMO_SLEEPING3 }, { { 0.3f, 0.3f, 0.3f }, EIL_DEMO_SLEEPING4 },
        { { 0.1f, 0.1f, 0.1f }, EIL_DEMO_NOBODY }
    };

    return prob_check(state, sizeof(state) / sizeof(state[0]));
}

// XBOX 0x000da360 PC 0x004d71e0
static EilDemoIndex demo_after_sleeping_4(void)
{
    static const EilDemoNext state[] = {
        { { 0.0f, 0.0f, 0.0f }, EIL_DEMO_MAKEUP }, { { 0.0f, 0.0f, 0.0f }, EIL_DEMO_MANICURE },
        { { 0.0f, 0.0f, 0.0f }, EIL_DEMO_PEDICURE }, { { 0.3f, 0.3f, 0.3f }, EIL_DEMO_THINKING },
        { { 0.3f, 0.3f, 0.3f }, EIL_DEMO_SLEEPING3 }, { { 0.3f, 0.3f, 0.3f }, EIL_DEMO_SLEEPING4 },
        { { 0.1f, 0.1f, 0.1f }, EIL_DEMO_NOBODY }
    };

    return prob_check(state, sizeof(state) / sizeof(state[0]));
}

/* and this one for the third type, after the building */
static EilDemoIndex demo_after_nobody_3(void)
{
    static const EilDemoNext state[] = {
        { { 0.05f, 0.05f, 0.05f }, EIL_DEMO_MAKEUP }, { { 0.05f, 0.05f, 0.05f }, EIL_DEMO_MANICURE },
        { { 0.05f, 0.05f, 0.05f }, EIL_DEMO_PEDICURE }, { { 0.5f, 0.5f, 0.5f }, EIL_DEMO_THINKING },
        { { 0.1f, 0.1f, 0.1f }, EIL_DEMO_SLEEPING3 }, { { 0.1f, 0.1f, 0.1f }, EIL_DEMO_SLEEPING4 },
        { { 0.15f, 0.15f, 0.15f }, EIL_DEMO_NOBODY }
    };

    return prob_check(state, sizeof(state) / sizeof(state[0]));
}

/* BUG (original): an empty room counts as a demo of the first type (eil_demo_info), and Eileen3ldkDemoSet notes that as pre_demo_type. So
   demo_after_nobody_2 is only reached at the first choice after a game was begun or loaded, and only if Peep3ldkInit has drawn the second type (one
   time in two). Once "nobody" has been chosen, Eileen is not seen sleeping, reading, shaving or at the other things of that type any more. */
// XBOX 0x000da380 PC 0x004d7200
static EilDemoIndex demo_after_nobody(void)
{
    EilDemoIndex next_demo_index;

    if (EVENT_FLAG_CHECK(EVENT_BD_LAST_DEMO_OVER)) {
        next_demo_index = demo_after_nobody_3();
    } else {
        if (gamew.pre_demo_type == EIL_DEMO_TYPE_CHANGABLE_UNDRESS) next_demo_index = demo_after_nobody_1();
        else next_demo_index = demo_after_nobody_2();
    }
    return next_demo_index;
}

typedef struct { EilDemoIndex (*func)(void); EilDemoIndex index; } EilDemoFunc;

/* What follows after what she did last, for each of the three types. If that was a demo of another type, it is not in the list: then nobody is there,
   so between two types the room is empty at least once. */
// XBOX 0x000da3d0 PC 0x004d7250
EilDemoIndex EileenDemoGetNextDemoIndex_ChangableUndress(void)
{
    static EilDemoFunc d[] = {
        { demo_after_telephon, EIL_DEMO_TELEPHONE },
        { demo_after_r_to_l, EIL_DEMO_R_TO_L },
        { demo_after_with_super, EIL_DEMO_WITH_SUPER },
        { demo_after_r_to_l_fast, EIL_DEMO_R_TO_L_FAST },
        { demo_after_l_to_r_fast, EIL_DEMO_L_TO_R_FAST },
        { demo_after_blank, EIL_DEMO_BLANK },
        { demo_after_stretch, EIL_DEMO_STRETCH },
        { demo_after_notice, EIL_DEMO_NOTICE },
        { demo_after_standup_and_runaway, EIL_DEMO_STANDUP_AND_RUNAWAY },
        { demo_after_tv1, EIL_DEMO_TV1 },
        { demo_after_tv2, EIL_DEMO_TV2 },
        { demo_after_tv3, EIL_DEMO_TV3 },
        { demo_after_tv4, EIL_DEMO_TV4 },
        { demo_after_tv5, EIL_DEMO_TV5 },
        { demo_after_tv6, EIL_DEMO_TV6 },
        { demo_after_tv7, EIL_DEMO_TV7 },
        { demo_after_tv8, EIL_DEMO_TV8 },
        { demo_after_tv9, EIL_DEMO_TV9 },
        { demo_after_tv10, EIL_DEMO_TV10 },
        { demo_after_cross_leg, EIL_DEMO_CROSS_LEGS },
        { demo_after_nobody, EIL_DEMO_NOBODY }
    };
    EilDemoFunc *p;
    EilDemoIndex pre;
    int i;

    p = d;
    pre = gamew.pre_demo_index;
    for (i = 0; i < sizeof(d) / sizeof(d[0]); p++, i++) {
        if (p->index == pre) return p->func();
    }
    return EIL_DEMO_NOBODY;
}

// XBOX 0x000da400 PC 0x004d7280
EilDemoIndex EileenDemoGetNextDemoIndex_SingleUndress(void)
{
    static EilDemoFunc d[] = {
        { demo_after_sleeping, EIL_DEMO_SLEEPING },
        { demo_after_lie_reading, EIL_DEMO_LIE_READING },
        { demo_after_sitting, EIL_DEMO_SITTING },
        { demo_after_sleeping2, EIL_DEMO_SLEEPING2 },
        { demo_after_shaving, EIL_DEMO_SHAVING },
        { demo_after_reading, EIL_DEMO_READING },
        { demo_after_eating, EIL_DEMO_EATING },
        { demo_after_nobody, EIL_DEMO_NOBODY }
    };
    EilDemoFunc *p;
    EilDemoIndex pre;
    int i;

    p = d;
    pre = gamew.pre_demo_index;
    for (i = 0; i < sizeof(d) / sizeof(d[0]); p++, i++) {
        if (p->index == pre) return p->func();
    }
    return EIL_DEMO_NOBODY;
}

// XBOX 0x000da430 PC 0x004d72b0
EilDemoIndex EileenDemoGetNextDemoIndex_SingleDressup(void)
{
    static EilDemoFunc d[] = {
        { demo_after_makeup, EIL_DEMO_MAKEUP },
        { demo_after_manicure, EIL_DEMO_MANICURE },
        { demo_after_pedicure, EIL_DEMO_PEDICURE },
        { demo_after_round, EIL_DEMO_THINKING },
        { demo_after_sleeping_3, EIL_DEMO_SLEEPING3 },
        { demo_after_sleeping_4, EIL_DEMO_SLEEPING4 },
        { demo_after_nobody, EIL_DEMO_NOBODY }
    };
    EilDemoFunc *p;
    EilDemoIndex pre;
    int i;

    p = d;
    pre = gamew.pre_demo_index;
    for (i = 0; i < sizeof(d) / sizeof(d[0]); p++, i++) {
        if (p->index == pre) return p->func();
    }
    return EIL_DEMO_NOBODY;
}

/* What Henry sees now. Returns the demo's number, 0: nobody. */
// XBOX 0x000da460 PC 0x004d72e0
int ev_peep_next_demo_decide(void)
{
    EilDemoIndex next_demo_index = EIL_DEMO_NOBODY;
    unsigned __int64 interval;
    int demo_type;

    if (is_event_flag_ok()) {
        interval = PlayTimeSince(gamew.pre_eil_timer);

        if (EVENT_FLAG_CHECK(EVENT_BD_LAST_DEMO_OVER)) {            /* the third type; she goes on with the same thing until the time is over */
            if (gamew.pre_demo_index == EIL_DEMO_NOBODY) {
                next_demo_index = demo_after_nobody_3();
            } else {
                if (EileenDemoIndexToDemoType(gamew.pre_demo_index) == EIL_DEMO_TYPE_SINGLE_DRESSUP && interval <= gamew.eil_interval)
                    next_demo_index = gamew.pre_demo_index;
                else
                    next_demo_index = EileenDemoGetNextDemoIndex_SingleDressup();
            }
        } else {
            if (interval > gamew.eil_interval) {        /* long enough: one of the two types by chance, be it the same */
                if (sgMathRandI() & 1) demo_type = EIL_DEMO_TYPE_CHANGABLE_UNDRESS;
                else demo_type = EIL_DEMO_TYPE_SINGLE_UNDRESS;
            } else {
                demo_type = gamew.pre_demo_type;
            }
            if (demo_type == EIL_DEMO_TYPE_CHANGABLE_UNDRESS) next_demo_index = EileenDemoGetNextDemoIndex_ChangableUndress();
            else next_demo_index = EileenDemoGetNextDemoIndex_SingleUndress();
        }

        Eileen3ldkDemoSet(next_demo_index);
    } else {
        gamew.pre_eil_timer = GameGetPlayTime();
    }
    return eil_demo_info[next_demo_index].demo_no;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
