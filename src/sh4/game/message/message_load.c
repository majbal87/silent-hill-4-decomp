/* sh4/game/message/message_load.c: loads the texts and the fonts, and finds a text by its pack and number.

   Packs 0 to 2 are for the whole game, the others belong to the stages. Each exists in seven languages; the language option selects
   one. MessageFontLoadAll loads the first three at the start, MessageDataFileLoad the stage's. MessageReload brings back what is missing: it is
   called when a scene has been loaded, and after a change of the language. */
#include "game_message.h"
#include "game_misc.h"
#include "sys_storage.h"

#define MESSAGE_PACK_COMMON 3                       /* so many packs are for the whole game. As a stage's pack, 3 means none */
#define FONT_EX_FILE    ARC(FILE_FONTDATA_EX, 0)    /* the pictures in the texts, mostly buttons ... */
#define FONT_SKIP_FILE  ARC(FILE_FONTDATA_EX, 1)    /* ... and in the same file the arrow that tells of another page */
#define MES_TRIAL_DEMO  0x220                       /* "This software is a trial demo.", in pack 0 */
#define PACK_0_ENGLISH  ARC(FILE_MESSAGE_COMMON_EU, 7)

/* The files, by pack and language: Japanese, English, French, German, Italian, Spanish, Korean. The options offer only the middle five. */
const int message_dataid[14][7] = {
    { ARC(FILE_MESSAGE_COMMON_EU, 0), ARC(FILE_MESSAGE_COMMON_EU, 7), ARC(FILE_MESSAGE_COMMON_EU, 2),           /* 0 menus and questions */
      ARC(FILE_MESSAGE_COMMON_EU, 3), ARC(FILE_MESSAGE_COMMON_EU, 4), ARC(FILE_MESSAGE_COMMON_EU, 5), ARC(FILE_MESSAGE_COMMON_EU, 6) },
    { FILE_MESSAGE_ITEM_MSG_J, FILE_MESSAGE_ITEM_MSG_B, FILE_MESSAGE_ITEM_MSG_F, FILE_MESSAGE_ITEM_MSG_G,       /* 1 items */
      FILE_MESSAGE_ITEM_MSG_I, FILE_MESSAGE_ITEM_MSG_S, FILE_MESSAGE_ITEM_MSG_K },
    { FILE_MESSAGE_MEMO_MSG_J, FILE_MESSAGE_MEMO_MSG_B, FILE_MESSAGE_MEMO_MSG_F, FILE_MESSAGE_MEMO_MSG_G,       /* 2 memos */
      FILE_MESSAGE_MEMO_MSG_I, FILE_MESSAGE_MEMO_MSG_S, FILE_MESSAGE_MEMO_MSG_K },
    { 0, 0, 0, 0, 0, 0, 0 },                                                                                    /* 3 none */
    { FILE_MESSAGE_ROOM0_J, FILE_MESSAGE_ROOM0_B, FILE_MESSAGE_ROOM0_F, FILE_MESSAGE_ROOM0_G,                   /* 4 room 302 */
      FILE_MESSAGE_ROOM0_I, FILE_MESSAGE_ROOM0_S, FILE_MESSAGE_ROOM0_K },
    { FILE_MESSAGE_SUBWAY0_J, FILE_MESSAGE_SUBWAY0_B, FILE_MESSAGE_SUBWAY0_F, FILE_MESSAGE_SUBWAY0_G,           /* 5 subway */
      FILE_MESSAGE_SUBWAY0_I, FILE_MESSAGE_SUBWAY0_S, FILE_MESSAGE_SUBWAY0_K },
    { FILE_MESSAGE_FOREST0_J, FILE_MESSAGE_FOREST0_B, FILE_MESSAGE_FOREST0_F, FILE_MESSAGE_FOREST0_G,           /* 6 forest */
      FILE_MESSAGE_FOREST0_I, FILE_MESSAGE_FOREST0_S, FILE_MESSAGE_FOREST0_K },
    { FILE_MESSAGE_WATER0_J, FILE_MESSAGE_WATER0_B, FILE_MESSAGE_WATER0_F, FILE_MESSAGE_WATER0_G,               /* 7 water prison */
      FILE_MESSAGE_WATER0_I, FILE_MESSAGE_WATER0_S, FILE_MESSAGE_WATER0_K },
    { FILE_MESSAGE_BUILDING0_J, FILE_MESSAGE_BUILDING0_B, FILE_MESSAGE_BUILDING0_F, FILE_MESSAGE_BUILDING0_G,   /* 8 building */
      FILE_MESSAGE_BUILDING0_I, FILE_MESSAGE_BUILDING0_S, FILE_MESSAGE_BUILDING0_K },
    { FILE_MESSAGE_HOME0_J, FILE_MESSAGE_HOME0_B, FILE_MESSAGE_HOME0_F, FILE_MESSAGE_HOME0_G,                   /* 9 apartments */
      FILE_MESSAGE_HOME0_I, FILE_MESSAGE_HOME0_S, FILE_MESSAGE_HOME0_K },
    { FILE_MESSAGE_HOSPITAL0_J, FILE_MESSAGE_HOSPITAL0_B, FILE_MESSAGE_HOSPITAL0_F, FILE_MESSAGE_HOSPITAL0_G,   /* 10 hospital */
      FILE_MESSAGE_HOSPITAL0_I, FILE_MESSAGE_HOSPITAL0_S, FILE_MESSAGE_HOSPITAL0_K },
    { FILE_MESSAGE_HOME0_J, FILE_MESSAGE_HOME0_B, FILE_MESSAGE_HOME0_F, FILE_MESSAGE_HOME0_G,           /* 11 the past's apartments: the files of 9 */
      FILE_MESSAGE_HOME0_I, FILE_MESSAGE_HOME0_S, FILE_MESSAGE_HOME0_K },
    { FILE_MESSAGE_LAST0_J, FILE_MESSAGE_LAST0_B, FILE_MESSAGE_LAST0_F, FILE_MESSAGE_LAST0_G,                   /* 12 the last stage */
      FILE_MESSAGE_LAST0_I, FILE_MESSAGE_LAST0_S, FILE_MESSAGE_LAST0_K },
    { FILE_MESSAGE_END0_J, FILE_MESSAGE_END0_B, FILE_MESSAGE_END0_F, FILE_MESSAGE_END0_G,                     /* 13 an empty pack that no stage has */
      FILE_MESSAGE_END0_I, FILE_MESSAGE_END0_S, FILE_MESSAGE_END0_K },
};
const int font_file[4] = { ARC(FILE_FONTDATA, 0), ARC(FILE_FONTDATA, 1), ARC(FILE_FONTDATA, 2), ARC(FILE_FONTDATA, 3) };
/* fontdata_kr.bin: always this one, font_file is not used */
const int font_file_kr[4] = { ARC(FILE_FONTDATA_KR, 0), ARC(FILE_FONTDATA_KR, 1), ARC(FILE_FONTDATA_KR, 2), ARC(FILE_FONTDATA_KR, 3) };
const short stage_message[13] = { 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 3, 3, 3 };         /* the pack of each stage, by GAME_STAGE_... */
static int message_stock;                              /* the stage's pack that was loaded last */

// PC 0x0050c380
static void MessageFontLoad(void)
{
    int i;
    const int *fontfilep = font_file_kr;

    for (i = 0; i < 4; i++) {
        if (fontfilep[i]) {
            if (sfFileArcCheck(fontfilep[i])) sfFileWait(0);
            sfMessageSetFontDataID(fontfilep[i], i);
        }
    }
}

// PC 0x0050c5b0
void MessageFontLoadAll(void)
{
    int i;

    sfFileWait(0);
    if (sfFileArcCheck(FONT_EX_FILE)) sfFileWait(0);
    MessageFontLoad();
    sfMessageSetExternalCharacterTextureID(FONT_EX_FILE);
    sfMessageSetSkipCharacterTextureID(FONT_SKIP_FILE);
    for (i = 0; i < MESSAGE_PACK_COMMON; i++) MessageLoad(i);
    message_stock = MESSAGE_PACK_COMMON;
}

/* Loads a pack if it is not there. Does not wait for it. */
void MessageLoad(int ID)
{
    int did;

    if (ID >= MESSAGE_PACK_COMMON) {
        message_stock = ID;
        if (ID == MESSAGE_PACK_COMMON) return;
    }
    did = message_dataid[ID][miscOptionGetPtr()->language];
    if (did) sfFileArcCheck(did);
}

// PC 0x0050c3c0
void MessageReload(void)
{
    int i;

    MessageFontLoad();
    for (i = 0; i < MESSAGE_PACK_COMMON; i++) MessageLoad(i);
    MessageLoad(message_stock);
}

/* Finds text num of a pack. If the pack is not loaded, the game waits here until it is. Returns 0 if that does not help: only packs 0 to 2 and the
   stage's own are loaded again. packid below 0: num is the text's address itself. */
// PC 0x0050c440
unsigned short *MessageAddress(int packid, int num)
{
    int did;
    void *packadr;

    if (packid < 0) return (unsigned short *)num;

    /* PC only: this text was not translated. No call that asks for it was found */
    if (packid == MES_PACK_COMMON && num == MES_TRIAL_DEMO && miscOptionGetPtr()->language > LANGUAGE_ENGLISH) did = PACK_0_ENGLISH;
    else did = message_dataid[packid][miscOptionGetPtr()->language];

    packadr = sfFileArcGetAddress(did);
    if (!packadr) {
        sfFileWait(0);
        packadr = sfFileArcGetAddress(did);
        if (!packadr) {
            MessageReload();
            sfFileWait(0);
            packadr = sfFileArcGetAddress(did);
            if (!packadr) return 0;
        }
    }
    return sfMessageAddressInPack(packadr, num);
}

/* The words "yes" (0) and "no" (1). */
// PC 0x0050c4d0
unsigned short *MessageYesNo(int yn)
{
    return MessageAddress(MES_PACK_COMMON, yn ? 1 : 0);
}

/* Returns the pack of this stage. */
int MessageDataFileGetId(void)
{
    int stage = gamew.stage;

    StageInfoGetStageGroup();                   /* the answer is not used */
    return stage_message[stage];
}

// PC 0x0050c560
void MessageDataFileLoad(void)
{
    int id = MessageDataFileGetId();

    if (id != -1) MessageLoad(id);              /* it never is -1 */
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
