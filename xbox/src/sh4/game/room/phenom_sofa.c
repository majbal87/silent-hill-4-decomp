/* sh4/game/room/phenom_sofa.c: the haunted sofa of the living room: something fades in there, once Henry has looked at the sofa (while it has at
   least half its strength) or a holy candle or the saint medallion has worked on it, and fades out as it gets weak. */
#include "game_room.h"
#include "sys_storage.h"

static sgEMModel em_model_work;
static int phenom_sofa_timer;                   /* comes in: 0 to 128 */
static int phenom_sofa_access;                  /* one of these: */
#define SOFA_NOT_NOTICED        0
#define SOFA_APPEARS            1
#define SOFA_THERE              2

static int ev_sofa_check_trgchk(sfObj *obj);
static int ev_sofa_check_init(sfObj *obj);
static int ev_sofa_check_exec(sfObj *obj);
_EventDriver ev_sofa_check = { 0, ev_sofa_check_trgchk, ev_sofa_check_init, ev_sofa_check_exec };       /* the player looks at the sofa */

// XBOX 0x001487d0 PC 0x0054a620
void PhenomSofaWhenSave(PhenomSofaSave *ss)
{
    ss->access = phenom_sofa_access;
    ss->timer = phenom_sofa_timer;
}

// XBOX 0x001487f0 PC 0x0054a640
void PhenomSofaWhenLoad(PhenomSofaSave *ss)
{
    phenom_sofa_access = ss->access;
    phenom_sofa_timer = ss->timer;
}

// XBOX 0x00148810 PC 0x0054a660
int PhenomSofaAccessed(void) { return phenom_sofa_access; }

// XBOX 0x00148820 PC 0x0054a670
void PhenomSofaAccess(void)
{
    phenom_sofa_access = SOFA_APPEARS;
    phenom_sofa_timer = 0;
}
static void PhenomSofaMain(sfObj *obj);

// XBOX 0x00148a30 PC 0x0054a8e0
static int ev_sofa_check_trgchk(sfObj *obj)
{
    PhenomWork *pptr;

    if (!sfObjSearchFunc(PhenomSofaMain)) return 0;
    pptr = GetPhenomWork(PHENOM_SOFA);
    if (pptr->stat != PHENOM_STAT_ON) return 0;
    if (pptr->level < 5000.0f) return 0;
    if (PhenomSofaAccessed()) return 0;
    return 1;
}

static int ev_sofa_check_init(sfObj *obj) { return 1; }

// XBOX 0x00148840 PC 0x0054a690
static int ev_sofa_check_exec(sfObj *obj)
{
    PhenomSofaAccess();
    return 1;
}

// XBOX 0x00148860 PC 0x0054a6b0
static void PhenomSofaDraw(sfObj *obj)
{
    PhenomObj *ppptr = (PhenomObj *)obj->work_pt0;
    PhenomWork *pptr = GetPhenomWork(ppptr->n);
    int level = pptr->level;
    sgEMModel *em_model = &em_model_work;
    unsigned char c_level;

    if (level < 0) level = 0;
    c_level = 128;
    if (phenom_sofa_access == SOFA_APPEARS) {
        phenom_sofa_timer++;
        if (phenom_sofa_timer >= 128) {
            phenom_sofa_timer = 128;
            phenom_sofa_access = SOFA_THERE;
        }
        c_level = phenom_sofa_timer;
    }
    if (level < 2000) c_level = level % 2000 * 255 / 2000 / 2;
    if (phenom_sofa_access == SOFA_NOT_NOTICED) c_level = 0;
    sgEMRenderStateSetGS_ALPHA((unsigned __int64)c_level << 32 | ALPHA_MIX_FIX);
    sgEMRenderStateSetZValueOffset(100000);     /* XBOX: the PC has 1 here */
    sgEMRenderDraw(em_model);
    sgEMRenderStateSetZValueOffset(0);
    sgEMRenderStateResetGS_ALPHA();
    sgEMRenderStateResetGS_TEST();
    if (IsPhenomDebugMode()) {
        GetPhenomDebugNum();
        PhenomDebugDrawFunc(obj);
    }
}

// XBOX 0x00148940 PC 0x0054a7e0
static void PhenomSofaMain(sfObj *obj)
{
    PhenomObj *ppptr = (PhenomObj *)obj->work_pt0;
    PhenomWork *pptr = GetPhenomWork(ppptr->n);
    sgEMModel *em_model = &em_model_work;

    switch (pptr->stat) {
    case PHENOM_STAT_ON:
        switch (obj->step) {
        case PHENOM_STEP_BEGIN:
            sgEMModelConstruct(em_model);
            sgEMModelSetModelData(em_model, sfFileArcGetAddress(PHENOM_FILE(18)));
            sgEMModelSetTexture(em_model, sfFileArcGetAddress(PHENOM_FILE(15)));
            GameObjSetRenderFunc(obj, PhenomSofaDraw);
            obj->step++;
            break;
        }
        break;
    case PHENOM_STAT_END:
        obj->step = PHENOM_STEP_BEGIN;
        break;
    }
}

// XBOX 0x001489c0 PC 0x0054a860
void PhenomSofaStart(void) { phenom_sofa_access = SOFA_NOT_NOTICED; }

// XBOX 0x001489d0 PC 0x0054a870
void PhenomSofaInit(int n)
{
    PhenomObj *ppptr;
    sfObj *optr;

    optr = sfObjAllocate();
    sfObjConstruct(optr, PhenomSofaMain);
    ppptr = (PhenomObj *)sfObjWorkAllocateAlign16(optr, sizeof(PhenomObj));
    optr->work_pt0 = (sfWork *)ppptr;
    sgVectorCopy(ppptr->pos0, phenom_data[n].pos0);
    ppptr->n = n;
    GameObjConstruct(optr, GAME_OBJ_TYPE_EFFECT);
    GameObjSetRenderFunc(optr, PhenomDebugDrawFunc);
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
