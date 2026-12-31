/* sh4/sys/sound/sd_merge.c: from the number of a stream (sf_sound.c) to its place in the packed files of the disc version. There each stage's file
   also holds the streams the stage needs. Each stage has its own table; what is not there is looked up in the common one.

   Never reached: sdMergeGetAdxNoFromBgmNo is only called if DataPathType says 0, and it always says 1 (pc/main.c). The streams are found with
   sfSeGetAdxInfo.

   All functions: *id becomes the place in the packed file, *pt which file that is: SD_PART_STAGE or SD_PART_OTR. They return 1 if they
   know the number. Most streams have no name in the source, so the numbers stand here as they are. */
#include "sys_sound.h"
#include "pc_settings.h"

static int sdMergeRL(int *pt, int *id, int no);
static int sdMergeSB(int *pt, int *id, int no);
static int sdMergeFR(int *pt, int *id, int no);
static int sdMergeMZ(int *pt, int *id, int no);
static int sdMergeBD(int *pt, int *id, int no);
static int sdMergeIE(int *pt, int *id, int no);
static int sdMergeHS(int *pt, int *id, int no);
static int sdMergeCM(int *pt, int *id, int no);
static int sdMergeLS(int *pt, int *id, int no);
static int sdMergeGT(int *pt, int *id, int no);
static int sdMergeST(int *pt, int *id, int no);

int (*sd_merge_func[14])(int *pt, int *id, int no) = {              /* by stage */
    0, sdMergeRL, sdMergeSB, sdMergeFR, sdMergeMZ, sdMergeBD, sdMergeIE, sdMergeHS, sdMergeCM, sdMergeLS, sdMergeGT, sdMergeST, 0, 0,
};

/* the room (3LDK) */
// XBOX 0x001658a0 PC 0x00569940
static int sdMergeRL(int *pt, int *id, int no)
{
    int afs_id;

    switch (no) {
    case 10047: afs_id = 0; break;  case 10048: afs_id = 1; break;  case 10049: afs_id = 2; break;
    case 10050: afs_id = 3; break;  case 10051: afs_id = 4; break;  case 10052: afs_id = 5; break;
    case 10053: afs_id = 6; break;  case 10057: afs_id = 10; break;  case 10060: afs_id = 11; break;
    case 10054: afs_id = 7; break;  case 10061: afs_id = 12; break;  case 10055: afs_id = 8; break;
    case 10056: afs_id = 9; break;  case SD_STREET: afs_id = 13; break;  case 20092: afs_id = 16; break;
    case 20096: afs_id = 17; break;  case 20097: afs_id = 18; break;  case 20099: afs_id = 19; break;
    case 20100: afs_id = 20; break;  case 20090: afs_id = 14; break;  case 20091: afs_id = 15; break;
    case 20110: afs_id = 21; break;  case 20216: afs_id = 22; break;  case 20217: afs_id = 23; break;
    case 20219: afs_id = 24; break;  case 20222: afs_id = 25; break;  case 20243: afs_id = 26; break;
    case 30260: afs_id = 27; break;
    default: afs_id = -1; break;
    }
    *id = afs_id;
    *pt = SD_PART_STAGE;
    return afs_id != -1;
}

/* the subway */
// XBOX 0x00165a90 PC 0x00569b30
static int sdMergeSB(int *pt, int *id, int no)
{
    int afs_id;

    switch (no) {
    case 10031: afs_id = 0; break;  case 10009: afs_id = 1; break;  case 20180: afs_id = 2; break;
    case 20152: afs_id = 3; break;  case 20199: afs_id = 4; break;  case 20056: afs_id = 5; break;
    case 10027: afs_id = 6; break;  case 10040: afs_id = 7; break;  case 10013: afs_id = 9; break;
    case 20179: afs_id = 10; break;  case 10011: afs_id = 11; break;  case 20030: afs_id = 12; break;
    case 30205: afs_id = 13; break;  case 30206: afs_id = 14; break;  case 30207: afs_id = 15; break;
    case 30259: afs_id = 16; break;  case 30112: afs_id = 17; break;  case 30113: afs_id = 18; break;
    case 30114: afs_id = 19; break;  case 30115: afs_id = 20; break;  case 30116: afs_id = 21; break;
    case 30117: afs_id = 22; break;  case 30118: afs_id = 23; break;  case 30119: afs_id = 24; break;
    case 30120: afs_id = 25; break;  case 30121: afs_id = 26; break;  case 30122: afs_id = 27; break;
    case 30123: afs_id = 28; break;  case 30124: afs_id = 29; break;  case 30125: afs_id = 30; break;
    default: afs_id = -1; break;
    }
    *id = afs_id;
    *pt = SD_PART_STAGE;
    return afs_id != -1;
}

/* the forest */
// XBOX 0x00165d20 PC 0x00569dc0
static int sdMergeFR(int *pt, int *id, int no)
{
    int afs_id;

    switch (no) {
    case 20081: afs_id = 0; break;  case 10015: afs_id = 1; break;  case 20088: afs_id = 2; break;
    case 10033: afs_id = 3; break;  case 20033: afs_id = 4; break;  case 20138: afs_id = 5; break;
    case 20069: afs_id = 6; break;  case 20144: afs_id = 7; break;  case 20190: afs_id = 8; break;
    case 20064: afs_id = 9; break;  case 20143: afs_id = 10; break;  case 30191: afs_id = 11; break;
    case 30192: afs_id = 12; break;  case 30193: afs_id = 13; break;  case 30195: afs_id = 14; break;
    case 30196: afs_id = 15; break;  case 30198: afs_id = 16; break;  case 30199: afs_id = 17; break;
    case 30200: afs_id = 18; break;  case 30201: afs_id = 19; break;  case 30202: afs_id = 20; break;
    case 30204: afs_id = 21; break;  case 30214: afs_id = 22; break;  case 30126: afs_id = 23; break;
    case 30127: afs_id = 24; break;  case 30128: afs_id = 25; break;  case 30129: afs_id = 26; break;
    case 30130: afs_id = 27; break;  case 30131: afs_id = 28; break;  case 30132: afs_id = 29; break;
    case 30133: afs_id = 30; break;  case 30134: afs_id = 31; break;  case 30216: afs_id = 32; break;
    case 30217: afs_id = 33; break;  case 30218: afs_id = 34; break;  case 30219: afs_id = 35; break;
    case 30220: afs_id = 36; break;  case 30221: afs_id = 37; break;  case 30222: afs_id = 38; break;
    case 30223: afs_id = 39; break;  case 30224: afs_id = 40; break;  case 30225: afs_id = 41; break;
    case 30226: afs_id = 42; break;  case 30227: afs_id = 43; break;  case 30228: afs_id = 44; break;
    case 30229: afs_id = 45; break;  case 30230: afs_id = 46; break;  case 30231: afs_id = 47; break;
    case 30232: afs_id = 48; break;  case 30233: afs_id = 49; break;  case 30234: afs_id = 50; break;
    case 30235: afs_id = 51; break;  case 30236: afs_id = 52; break;  case 30237: afs_id = 53; break;
    case 30238: afs_id = 54; break;  case 30239: afs_id = 55; break;  case 30240: afs_id = 56; break;
    case 30241: afs_id = 57; break;  case 30242: afs_id = 58; break;  case 30243: afs_id = 59; break;
    case 30244: afs_id = 60; break;  case 30245: afs_id = 61; break;  case 30246: afs_id = 62; break;
    case 30247: afs_id = 63; break;  case 30248: afs_id = 64; break;
    default: afs_id = -1; break;
    }
    *id = afs_id;
    *pt = SD_PART_STAGE;
    return afs_id != -1;
}

/* the water prison */
// XBOX 0x00166180 PC 0x0056a220
static int sdMergeMZ(int *pt, int *id, int no)
{
    int afs_id;

    switch (no) {
    case 20101: afs_id = 0; break;  case 10016: afs_id = 1; break;  case 10029: afs_id = 2; break;
    case 20211: afs_id = 3; break;  case 10018: afs_id = 4; break;  case 20047: afs_id = 5; break;
    case 20038: afs_id = 6; break;  case 20143: afs_id = 7; break;  case 20025: afs_id = 8; break;
    case 20117: afs_id = 9; break;  case 20118: afs_id = 10; break;  case 20119: afs_id = 11; break;
    case 20120: afs_id = 12; break;  case 20121: afs_id = 13; break;  case 20122: afs_id = 14; break;
    case 20123: afs_id = 15; break;  case 20124: afs_id = 16; break;  case 20125: afs_id = 17; break;
    case 20126: afs_id = 18; break;  case 20127: afs_id = 19; break;  case 20109: afs_id = 20; break;
    case 30208: afs_id = 21; break;  case 30209: afs_id = 22; break;  case 30135: afs_id = 23; break;
    case 30136: afs_id = 24; break;  case 30137: afs_id = 25; break;  case 30138: afs_id = 26; break;
    case 30139: afs_id = 27; break;  case 30140: afs_id = 28; break;  case 30141: afs_id = 29; break;
    case 30142: afs_id = 30; break;  case 30143: afs_id = 31; break;  case 30144: afs_id = 32; break;
    case 30145: afs_id = 33; break;
    default: afs_id = -1; break;
    }
    *id = afs_id;
    *pt = SD_PART_STAGE;
    return afs_id != -1;
}

/* the building */
// XBOX 0x00166430 PC 0x0056a4d0
static int sdMergeBD(int *pt, int *id, int no)
{
    int afs_id;

    switch (no) {
    case 20075: afs_id = 0; break;  case 20079: afs_id = 1; break;  case 20084: afs_id = 2; break;
    case 20085: afs_id = 3; break;  case 20076: afs_id = 4; break;  case 20034: afs_id = 5; break;
    case 10025: afs_id = 6; break;  case 10008: afs_id = 7; break;  case 10021: afs_id = 8; break;
    case 20209: afs_id = 9; break;  case 20141: afs_id = 10; break;  case 20142: afs_id = 11; break;
    case 20145: afs_id = 12; break;  case 20148: afs_id = 13; break;  case 20211: afs_id = 14; break;
    case 20218: afs_id = 28; break;  case 10035: afs_id = 15; break;  case 10026: afs_id = 16; break;
    case 10045: afs_id = 17; break;  case 10044: afs_id = 18; break;  case 20238: afs_id = 19; break;
    case 10040: afs_id = 20; break;  case 20146: afs_id = 21; break;  case 10042: afs_id = 22; break;
    case 20019: afs_id = 23; break;  case 20020: afs_id = 24; break;  case 20073: afs_id = 25; break;
    case 20014: afs_id = 26; break;  case 20015: afs_id = 27; break;  case 20214: afs_id = 29; break;
    case 20215: afs_id = 30; break;  case 30146: afs_id = 31; break;  case 30147: afs_id = 32; break;
    case 30148: afs_id = 33; break;  case 30149: afs_id = 34; break;  case 30150: afs_id = 35; break;
    case 30151: afs_id = 36; break;  case 30152: afs_id = 37; break;  case 30153: afs_id = 38; break;
    case 30154: afs_id = 39; break;  case 30155: afs_id = 40; break;
    default: afs_id = -1; break;
    }
    *id = afs_id;
    *pt = SD_PART_STAGE;
    return afs_id != -1;
}

/* The past home. Place 3 is missing and 5 is there twice: it seems a number is wrong here. */
// XBOX 0x001667d0 PC 0x0056a870
static int sdMergeCM(int *pt, int *id, int no)
{
    int afs_id;

    switch (no) {
    case 10022: afs_id = 0; break;  case 10038: afs_id = 1; break;  case 20109: afs_id = 2; break;
    case 20204: afs_id = 4; break;  case 20178: afs_id = 5; break;  case 20111: afs_id = 5; break;
    case 20175: afs_id = 6; break;  case 20174: afs_id = 7; break;  case 30251: afs_id = 8; break;
    case 30252: afs_id = 9; break;  case 30253: afs_id = 10; break;  case 30254: afs_id = 11; break;
    case 30255: afs_id = 12; break;  case 30256: afs_id = 13; break;  case 30257: afs_id = 14; break;
    case 30258: afs_id = 15; break;  case 30156: afs_id = 16; break;  case 30157: afs_id = 17; break;
    case 30158: afs_id = 18; break;  case 30159: afs_id = 19; break;  case 30160: afs_id = 20; break;
    case 30161: afs_id = 21; break;  case 30162: afs_id = 22; break;  case 30163: afs_id = 23; break;
    case 30164: afs_id = 24; break;  case 30165: afs_id = 25; break;  case 30166: afs_id = 26; break;
    default: afs_id = -1; break;
    }
    *id = afs_id;
    *pt = SD_PART_STAGE;
    return afs_id != -1;
}

/* the hospital */
// XBOX 0x001669f0 PC 0x0056aa90
static int sdMergeHS(int *pt, int *id, int no)
{
    int afs_id;

    switch (no) {
    case 10020: afs_id = 0; break;  case 10044: afs_id = 1; break;  case 20000: afs_id = 2; break;
    case 20177: afs_id = 3; break;  case 20194: afs_id = 4; break;  case 20212: afs_id = 5; break;
    case 20186: afs_id = 6; break;  case 20086: afs_id = 7; break;  case 10038: afs_id = 8; break;
    case 20213: afs_id = 9; break;  case 20223: afs_id = 10; break;  case 10014: afs_id = 11; break;
    case 30096: afs_id = 12; break;  case 30097: afs_id = 13; break;  case 30098: afs_id = 14; break;
    case 30099: afs_id = 15; break;  case 30100: afs_id = 16; break;  case 30101: afs_id = 17; break;
    case 30102: afs_id = 18; break;  case 30103: afs_id = 19; break;  case 30104: afs_id = 20; break;
    case 30105: afs_id = 21; break;
    default: afs_id = -1; break;
    }
    *id = afs_id;
    *pt = SD_PART_STAGE;
    return afs_id != -1;
}

/* the home */
// XBOX 0x00166ba0 PC 0x0056ac40
static int sdMergeIE(int *pt, int *id, int no)
{
    int afs_id;

    switch (no) {
    case 10019: afs_id = 0; break;  case 20179: afs_id = 1; break;  case 20149: afs_id = 2; break;
    case 20157: afs_id = 3; break;  case 20181: afs_id = 4; break;  case 20111: afs_id = 5; break;
    case 20220: afs_id = 6; break;  case 20221: afs_id = 7; break;  case 30211: afs_id = 8; break;
    case 30212: afs_id = 9; break;  case 30258: afs_id = 10; break;
    default: afs_id = -1; break;
    }
    *id = afs_id;
    *pt = SD_PART_STAGE;
    return afs_id != -1;
}

/* the last stage */
// XBOX 0x00166c60 PC 0x0056ad00
static int sdMergeLS(int *pt, int *id, int no)
{
    int afs_id;

    switch (no) {
    case 10018: afs_id = 0; break;  case 10036: afs_id = 1; break;  case 20241: afs_id = 2; break;
    default: afs_id = -1; break;
    }
    *id = afs_id;
    *pt = SD_PART_STAGE;
    return afs_id != -1;
}

/* the tunnel */
// XBOX 0x00166cb0 PC 0x0056ad50
static int sdMergeGT(int *pt, int *id, int no)
{
    int afs_id;

    switch (no) {
    case 10028: afs_id = 0; break;
    default: afs_id = -1; break;
    }
    *id = afs_id;
    *pt = SD_PART_STAGE;
    return afs_id != -1;
}

/* the place of a file in its packed file; -1 here, see DataPathType */
// XBOX 0x00166ce0 PC 0x0056ad80
static int sdMergeGetFileInfo(int no)
{
    sfAlsTable *alsTbl;
    sfFileTbl *sfTbl;

    if (DataPathType()) return -1;
    sfTbl = sfFileGetTblDataFromID(no);
    if (!sfTbl) return -1;
    alsTbl = &sf_als_table[sfTbl->merge_index];
    if (!alsTbl) return -1;
    return alsTbl->afs_index;
}

/* the spiral stairs; these streams lie in the common file. XBOX: the numbers behind the files' names here and in sdMergeCommon are one higher
   than the PC's */
// XBOX 0x00166d20 PC 0x0056adc0
static int sdMergeST(int *pt, int *id, int no)
{
    int afs_id;

    switch (no) {
    case 10019: afs_id = sdMergeGetFileInfo(FILE_10019); break;  case 10012: afs_id = sdMergeGetFileInfo(FILE_10012); break;
    case 10045: afs_id = sdMergeGetFileInfo(FILE_10045); break;  case 30106: afs_id = sdMergeGetFileInfo(FILE_32042); break;
    case 30107: afs_id = sdMergeGetFileInfo(FILE_32043); break;  case 30108: afs_id = sdMergeGetFileInfo(FILE_32044); break;
    case 30109: afs_id = sdMergeGetFileInfo(FILE_32045); break;  case 30110: afs_id = sdMergeGetFileInfo(FILE_32046); break;
    case 30111: afs_id = sdMergeGetFileInfo(FILE_32047); break;
    default: afs_id = -1; break;
    }
    if (afs_id != -1) *pt = SD_PART_OTR;
    *id = afs_id;
    return afs_id != -1;
}

/* Always returns 1. If it does not know the number either, *id is -1 and *pt is what it was. */
// XBOX 0x00166e20 PC 0x0056aec0
static int sdMergeCommon(int *pt, int *id, int no)
{
    int afs_id;

    switch (no) {
    case 10058: afs_id = sdMergeGetFileInfo(FILE_13011); break;  case 10059: afs_id = sdMergeGetFileInfo(FILE_13012); break;
    case 10046: afs_id = sdMergeGetFileInfo(FILE_10046); break;  case 30064: afs_id = sdMergeGetFileInfo(FILE_32000); break;
    case 30065: afs_id = sdMergeGetFileInfo(FILE_32001); break;  case 30066: afs_id = sdMergeGetFileInfo(FILE_32002); break;
    case 30067: afs_id = sdMergeGetFileInfo(FILE_32003); break;  case 30068: afs_id = sdMergeGetFileInfo(FILE_32004); break;
    case 30069: afs_id = sdMergeGetFileInfo(FILE_32005); break;  case 30070: afs_id = sdMergeGetFileInfo(FILE_32006); break;
    case 30071: afs_id = sdMergeGetFileInfo(FILE_32007); break;  case 30072: afs_id = sdMergeGetFileInfo(FILE_32008); break;
    case 30073: afs_id = sdMergeGetFileInfo(FILE_32009); break;  case 30074: afs_id = sdMergeGetFileInfo(FILE_32010); break;
    case 30075: afs_id = sdMergeGetFileInfo(FILE_32011); break;  case 30076: afs_id = sdMergeGetFileInfo(FILE_32012); break;
    case 30077: afs_id = sdMergeGetFileInfo(FILE_32013); break;  case 30078: afs_id = sdMergeGetFileInfo(FILE_32014); break;
    case 30079: afs_id = sdMergeGetFileInfo(FILE_32015); break;  case 30080: afs_id = sdMergeGetFileInfo(FILE_32016); break;
    case 30167: afs_id = sdMergeGetFileInfo(FILE_32103); break;  case 30168: afs_id = sdMergeGetFileInfo(FILE_32104); break;
    case 30169: afs_id = sdMergeGetFileInfo(FILE_32105); break;  case 30170: afs_id = sdMergeGetFileInfo(FILE_32106); break;
    case 30171: afs_id = sdMergeGetFileInfo(FILE_32107); break;  case 30172: afs_id = sdMergeGetFileInfo(FILE_32108); break;
    case 30173: afs_id = sdMergeGetFileInfo(FILE_32109); break;  case 30174: afs_id = sdMergeGetFileInfo(FILE_32110); break;
    case 30175: afs_id = sdMergeGetFileInfo(FILE_32111); break;  case 30176: afs_id = sdMergeGetFileInfo(FILE_32112); break;
    case 30177: afs_id = sdMergeGetFileInfo(FILE_32113); break;  case 30178: afs_id = sdMergeGetFileInfo(FILE_32114); break;
    case 30179: afs_id = sdMergeGetFileInfo(FILE_32115); break;  case 30180: afs_id = sdMergeGetFileInfo(FILE_32116); break;
    case 30181: afs_id = sdMergeGetFileInfo(FILE_32117); break;  case 30182: afs_id = sdMergeGetFileInfo(FILE_32118); break;
    case 30183: afs_id = sdMergeGetFileInfo(FILE_32119); break;  case 30184: afs_id = sdMergeGetFileInfo(FILE_32120); break;
    case 30185: afs_id = sdMergeGetFileInfo(FILE_32121); break;  case 30186: afs_id = sdMergeGetFileInfo(FILE_32122); break;
    case 30187: afs_id = sdMergeGetFileInfo(FILE_32123); break;  case 30188: afs_id = sdMergeGetFileInfo(FILE_32124); break;
    case 30189: afs_id = sdMergeGetFileInfo(FILE_32125); break;
    default: afs_id = -1; break;
    }
    if (afs_id != -1) *pt = SD_PART_OTR;
    *id = afs_id;
    return 1;
}

/* Always returns 1, too. */
// XBOX 0x001671a0 PC 0x0056b240
int sdMergeGetAdxNoFromBgmNo(int *pt, int *id, int bgm_no)
{
    int (*mergeFunc)(int *, int *, int) = sd_merge_func[gamew.stage];

    if (mergeFunc) {
        if (!mergeFunc(pt, id, bgm_no)) sdMergeCommon(pt, id, bgm_no);
    } else {
        sdMergeCommon(pt, id, bgm_no);
    }
    return 1;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
