/* sh4/game/enemy/en_external.c: what the rest of the game calls: the enemies' part of the start, of each frame and of each scene.
   Some of the functions called here have no content; they are kept as the prototype has them. */
#include "enemy.h"
#include "en_texture.h"

// XBOX 0x00066b20 PC 0x004628f0
void EnemyInit(void)
{
    EnemyStageDataInit();
    EnemyManageDataInit();
    EnemyItemInit();
    EnemyEventClearAll();
}

/* each frame, before the enemies' objects run ... */
// XBOX 0x00066b40 PC 0x00462910
void EnemyExecute(void)
{
    if (!EnemyManageInMainStep()) return;
    if (EnemyManageInPause()) {
        EnemySystemPrepare();
        EnemyDrawEnvStore();
        EnemySystemPutAway();
        return;
    }
    EnemySystemPrepare();
    EnemyDrawEnvStore();
    EnemySetDeltaFrame(1);
    EnemyCollisionReset();
    EnemyCommunicationTimePasses();
    EnemySenseTimePasses();
    EnemySoundHandle();
    EnemyManageExecute();
    EnemyGetPlayerInfo();
    EnemyEventDriven();
    EnemySystemPutAway();
}

/* ... and after */
// XBOX 0x00066ba0 PC 0x00462970
void EnemyExecuteAfter(void)
{
    if (!EnemyManageInMainStep() || EnemyManageInPause()) return;
    EnemySystemPrepare();
    EnemyCollide();
    EnemyBattleExecute();
    EnemySystemPutAway();
}

// XBOX 0x00066bd0 PC 0x004629a0
void EnemySceneInit(void)
{
    EnemySystemPrepare();
    EnemyManageSceneInit();
    EnemyControlReset();
    EnemyCollisionWorkInit();
    EnemyBattleWorkInit();
    EnemyAnimeWorkInit();
    EnemySenseWorkInit();
    EnemySearchWorkInit();
    EnemyCommunicationWorkInit();
    EnemyEventDriveWorkInit();
    EnemyPacketWorkInit();
    EnemyAiWorkInit();
    EnemySoundWorkInit();
    EnemyEffectWorkInit();
    EnemyEffectObjWorkInit();
    EnemyParticleInit();
    EnemyEventClearAll();
    EnemySystemPutAway();
}

// XBOX 0x00066c30 PC 0x00462a00
void EnemySceneSet(void)
{
    EnemySystemPrepare();
    EnemyManageSceneSet();
    EnemyLostItemReplace();
    EnemySystemPutAway();
}

// XBOX 0x00066c50 PC 0x00462a20
void EnemyDestructAll(void)
{
    EnemySystemPrepare();
    EnemyControlAllDestruct();
    EnemyCollisionWorkAllDestruct();
    EnemyBattleWorkAllDestruct();
    EnemyAnimeWorkAllDestruct();
    EnemySenseDataWorkAllDestruct();
    EnemySearchDataWorkAllDestruct();
    EnemyCommunicationWorkAllDestruct();
    EnemyEventDriveWorkAllDestruct();
    EnemyPacketWorkAllDestruct();
    EnemyAiWorkAllDestruct();
    EnemySoundWorkAllDestruct();
    EnemyEffectObjWorkAllDestruct();
    EnemyParticleAllDestruct();
    EnemyManageSceneEnd();
    EnemyTexDestructAll();
    EnemySystemPutAway();
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
