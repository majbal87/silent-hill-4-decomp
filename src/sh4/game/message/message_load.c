/* sh4/game/message/message_load.c: loads the texts and the fonts, and finds a text by its pack and number.

   Packs 0 to 2 are for the whole game, the others belong to the stages. Each exists in seven languages; the language option selects
   one. MessageFontLoadAll loads the first three at the start, MessageDataFileLoad the stage's. MessageReload brings back what is missing: it is
   called when a scene has been loaded, and after a change of the language. */
#include "game_message.h"
#include "game_misc.h"
#include "sys_storage.h"

#define MESSAGE_PACK_COMMON 3                   /* so many packs are for the whole game. As a stage's pack, 3 means none */
#define FONT_EX_FILE    0xf000f1e2              /* the pictures in the texts, mostly buttons ... */
#define FONT_SKIP_FILE  0xf001f1e2              /* ... and in the same file the arrow that tells of another page */
#define MES_TRIAL_DEMO  0x220                   /* "This software is a trial demo.", in pack 0 */
#define PACK_0_ENGLISH  0xf007f20e

/* The files, by pack and language: Japanese, English, French, German, Italian, Spanish, Korean. The options offer only the middle five. */
const int message_dataid[14][7] = {
    { 0xf000f20e, 0xf007f20e, 0xf002f20e, 0xf003f20e, 0xf004f20e, 0xf005f20e, 0xf006f20e },     /* 0 menus and questions */
    { 0xf000f213, 0xf000f20f, 0xf000f210, 0xf000f211, 0xf000f212, 0xf000f214, 0xf000f215 },     /* 1 items */
    { 0xf000f21a, 0xf000f216, 0xf000f217, 0xf000f218, 0xf000f219, 0xf000f21b, 0xf000f21c },     /* 2 memos */
    { 0, 0, 0, 0, 0, 0, 0 },                                                                    /* 3 none */
    { 0xf000f013, 0xf000f00f, 0xf000f010, 0xf000f011, 0xf000f012, 0xf000f014, 0xf000f015 },     /* 4 room 302 */
    { 0xf000f221, 0xf000f21d, 0xf000f21e, 0xf000f21f, 0xf000f220, 0xf000f222, 0xf000f223 },     /* 5 subway */
    { 0xf000f0b2, 0xf000f0ae, 0xf000f0af, 0xf000f0b0, 0xf000f0b1, 0xf000f0b3, 0xf000f0b4 },     /* 6 forest */
    { 0xf000f228, 0xf000f224, 0xf000f225, 0xf000f226, 0xf000f227, 0xf000f229, 0xf000f22a },     /* 7 water prison */
    { 0xf000f115, 0xf000f111, 0xf000f112, 0xf000f113, 0xf000f114, 0xf000f116, 0xf000f117 },     /* 8 building */
    { 0xf000f22f, 0xf000f22b, 0xf000f22c, 0xf000f22d, 0xf000f22e, 0xf000f230, 0xf000f231 },     /* 9 apartments */
    { 0xf000f236, 0xf000f232, 0xf000f233, 0xf000f234, 0xf000f235, 0xf000f237, 0xf000f238 },     /* 10 hospital */
    { 0xf000f22f, 0xf000f22b, 0xf000f22c, 0xf000f22d, 0xf000f22e, 0xf000f230, 0xf000f231 },     /* 11 the past's apartments: the files of 9 */
    { 0xf000f242, 0xf000f23e, 0xf000f23f, 0xf000f240, 0xf000f241, 0xf000f243, 0xf000f244 },     /* 12 the last stage */
    { 0xf000f249, 0xf000f245, 0xf000f246, 0xf000f247, 0xf000f248, 0xf000f24a, 0xf000f24b },     /* 13 an empty pack that no stage has */
};
const int font_file[4] = { 0xf000f1e0, 0xf001f1e0, 0xf002f1e0, 0xf003f1e0 };
const int font_file_kr[4] = { 0xf000f1e1, 0xf001f1e1, 0xf002f1e1, 0xf003f1e1 };       /* fontdata_kr.bin: always this one, font_file is not used */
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
