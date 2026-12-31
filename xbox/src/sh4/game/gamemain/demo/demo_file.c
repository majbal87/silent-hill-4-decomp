/* sh4/game/gamemain/demo/demo_file.c: where the film of each demo lies on the disc, and its sound. */
#define NO_PC_FLOATS                    /* XBOX: this file's variables begin at 0x2e14a8, without the three numbers of sh4.h in front of them */
#include "game_demo.h"
#include <stdio.h>

/* the stages' files; numbers from the code, names ours after the texts it writes */
enum { DEMO_NONE, DEMO_RL, DEMO_SB, DEMO_FR, DEMO_MZ, DEMO_BD, DEMO_IE, DEMO_HS, DEMO_CM, DEMO_LS, DEMO_GT };

static struct {
    short demo_id;                              /* 0; 0 ends the list */
    short merge_index;                          /* 2 the demo's place in its stage's file; its sound comes just after it */
    char stage;                                 /* 4 DEMO_... */
} demo_file_table[] = {
    { 1, 31, DEMO_SB }, { 2, 33, DEMO_SB }, { 3, 35, DEMO_SB }, { 4, 37, DEMO_SB }, { 5, 39, DEMO_SB }, { 6, 41, DEMO_SB },
    { 7, 43, DEMO_SB }, { 8, 45, DEMO_SB }, { 9, 65, DEMO_FR }, { 10, 34, DEMO_MZ }, { 11, 67, DEMO_FR }, { 12, 69, DEMO_FR },
    { 13, 36, DEMO_MZ }, { 14, 47, DEMO_SB }, { 15, 38, DEMO_MZ }, { 16, 40, DEMO_MZ }, { 17, 71, DEMO_FR }, { 18, 73, DEMO_FR },
    { 19, 11, DEMO_IE }, { 20, 75, DEMO_FR }, { 21, 13, DEMO_IE }, { 22, 27, DEMO_CM }, { 23, 29, DEMO_CM }, { 24, 31, DEMO_CM },
    { 25, 33, DEMO_CM }, { 26, 35, DEMO_CM }, { 27, 37, DEMO_CM }, { 28, 39, DEMO_CM }, { 29, 41, DEMO_CM }, { 30, 42, DEMO_MZ },
    { 31, 3, DEMO_LS }, { 32, 44, DEMO_MZ }, { 33, 46, DEMO_MZ }, { 34, 41, DEMO_BD }, { 35, 43, DEMO_BD }, { 36, 45, DEMO_BD },
    { 37, 47, DEMO_BD }, { 38, 22, DEMO_HS }, { 39, 49, DEMO_BD }, { 40, 24, DEMO_HS }, { 41, 26, DEMO_HS }, { 42, 28, DEMO_HS },
    { 43, 30, DEMO_HS }, { 44, 32, DEMO_HS }, { 45, 28, DEMO_RL }, { 46, 30, DEMO_RL }, { 47, 32, DEMO_RL }, { 48, 34, DEMO_RL },
    { 49, 36, DEMO_RL }, { 50, 38, DEMO_RL }, { 51, 40, DEMO_RL }, { 52, 42, DEMO_RL }, { 53, 44, DEMO_RL }, { 54, 46, DEMO_RL },
    { 55, 48, DEMO_RL }, { 56, 50, DEMO_RL }, { 57, 52, DEMO_RL }, { 58, 54, DEMO_RL }, { 59, 56, DEMO_RL }, { 60, 58, DEMO_RL },
    { 61, 60, DEMO_RL }, { 62, 62, DEMO_RL }, { 63, 64, DEMO_RL }, { 64, 66, DEMO_RL }, { 65, 43, DEMO_CM }, { 66, 68, DEMO_RL },
    { 67, 48, DEMO_MZ }, { 68, 5, DEMO_LS }, { 69, 7, DEMO_LS }, { 70, 9, DEMO_LS }, { 71, 11, DEMO_LS }, { 72, 13, DEMO_LS },
    { 73, 15, DEMO_LS }, { 74, 70, DEMO_RL }, { 75, 72, DEMO_RL }, { 76, 17, DEMO_LS }, { 77, 19, DEMO_LS }, { 78, 74, DEMO_RL },
    { 79, 76, DEMO_RL }, { 83, 78, DEMO_RL }, { 85, 21, DEMO_LS }, { 86, 80, DEMO_RL }, { 87, 82, DEMO_RL }, { 88, 50, DEMO_MZ },
    { 101, 84, DEMO_RL }, { 102, 86, DEMO_RL }, { 103, 88, DEMO_RL }, { 104, 90, DEMO_RL }, { 105, 92, DEMO_RL }, { 107, 94, DEMO_RL },
    { 108, 96, DEMO_RL }, { 109, 98, DEMO_RL }, { 110, 100, DEMO_RL }, { 111, 102, DEMO_RL }, { 112, 104, DEMO_RL }, { 113, 106, DEMO_RL },
    { 114, 108, DEMO_RL }, { 115, 110, DEMO_RL }, { 116, 112, DEMO_RL }, { 117, 114, DEMO_RL }, { 118, 116, DEMO_RL },
    { 119, 118, DEMO_RL }, { 120, 120, DEMO_RL }, { 121, 122, DEMO_RL }, { 122, 124, DEMO_RL }, { 123, 126, DEMO_RL },
    { 124, 128, DEMO_RL }, { 125, 130, DEMO_RL }, { 126, 132, DEMO_RL }, { 127, 134, DEMO_RL }, { 128, 136, DEMO_RL },
    { 129, 138, DEMO_RL }, { 130, 140, DEMO_RL }, { 131, 142, DEMO_RL }, { 132, 144, DEMO_RL }, { 133, 146, DEMO_RL },
    { 134, 148, DEMO_RL }, { 135, 150, DEMO_RL }, { 136, 152, DEMO_RL }, { 137, 154, DEMO_RL }, { 138, 156, DEMO_RL },
    { 139, 158, DEMO_RL }, { 140, 160, DEMO_RL }, { 141, 162, DEMO_RL }, { 142, 164, DEMO_RL }, { 143, 166, DEMO_RL },
    { 144, 168, DEMO_RL }, { 145, 170, DEMO_RL }, { 146, 172, DEMO_RL }, { 147, 174, DEMO_RL }, { 148, 176, DEMO_RL },
    { 149, 178, DEMO_RL }, { 150, 180, DEMO_RL }, { 200, 1, DEMO_GT }, { 201, 3, DEMO_GT }, { 202, 5, DEMO_GT }, { 203, 7, DEMO_GT },
    { 204, 9, DEMO_GT }, { 205, 11, DEMO_GT }, { 206, 13, DEMO_GT }, { 207, 15, DEMO_GT }, { 208, 17, DEMO_GT }, { 209, 19, DEMO_GT },
    { 210, 21, DEMO_GT }, { 211, 23, DEMO_GT }, { 212, 25, DEMO_GT }, { 213, 27, DEMO_GT }, { 214, 29, DEMO_GT }, { 215, 31, DEMO_GT },
    { 216, 33, DEMO_GT }, { 217, 35, DEMO_GT }, { 218, 37, DEMO_GT }, { 219, 39, DEMO_GT }, { 220, 41, DEMO_GT }, { 221, 43, DEMO_GT },
    { 300, 49, DEMO_SB }, { 301, 51, DEMO_SB }, { 302, 53, DEMO_SB }, { 303, 77, DEMO_FR }, { 304, 79, DEMO_FR }, { 305, 81, DEMO_FR },
    { 306, 83, DEMO_FR }, { 307, 85, DEMO_FR }, { 308, 87, DEMO_FR }, { 309, 89, DEMO_FR }, { 310, 91, DEMO_FR }, { 311, 93, DEMO_FR },
    { 312, 95, DEMO_FR }, { 313, 97, DEMO_FR }, { 314, 99, DEMO_FR }, { 315, 101, DEMO_FR }, { 316, 103, DEMO_FR }, { 317, 105, DEMO_FR },
    { 318, 15, DEMO_IE }, { 319, 17, DEMO_IE }, { 320, 19, DEMO_IE }, { 321, 21, DEMO_IE }, { 323, 52, DEMO_MZ }, { 324, 54, DEMO_MZ },
    { 325, 107, DEMO_FR }, { 327, 23, DEMO_IE }, { 328, 45, DEMO_CM }, { 0, 0, DEMO_NONE }
};
/* the sounds of the demos in which the player can still act (half demos). The line of 315 is never used: it is played as a full demo */
static struct {
    short demo_id;                              /* 0; 0 ends the list */
    int bgm_id;                                 /* 4 */
} demo_adx_table[] = {
    { 300, 30205 }, { 301, 30206 }, { 302, 30207 }, { 304, 30191 }, { 305, 30192 }, { 306, 30193 }, { 308, 30195 }, { 309, 30196 },
    { 311, 30198 }, { 312, 30199 }, { 313, 30200 }, { 314, 30201 }, { 315, 30202 }, { 317, 30204 }, { 319, 30211 }, { 320, 30212 },
    { 323, 30208 }, { 324, 30209 }, { 327, 30258 }, { 328, 30258 }, { 0, 0 }
};

// XBOX 0x0010ab10 PC 0x00509670
void DemoGetFileName(int index, char *name)
{
    int i;

    for (i = 0; ; i++) {
        if (demo_file_table[i].demo_id == index) break;
        if (!demo_file_table[i].demo_id) return;
    }
    switch (demo_file_table[i].stage) {
    case DEMO_RL:
        sprintf(name, "rl");
        break;
    case DEMO_SB:
        sprintf(name, "sb");
        break;
    case DEMO_FR:
        sprintf(name, "fr");
        break;
    case DEMO_MZ:
        sprintf(name, "mz");
        break;
    case DEMO_BD:
        sprintf(name, "bd");
        break;
    case DEMO_IE:
        sprintf(name, "ie");
        break;
    case DEMO_HS:
        sprintf(name, "hs");
        break;
    case DEMO_CM:
        sprintf(name, "cm");
        break;
    case DEMO_LS:
        sprintf(name, "ls");
        break;
    case DEMO_GT:
        sprintf(name, "gt");
        break;
    }
}

// XBOX 0x0010ac60 PC 0x005097c0
int DemoGetFileNumber(int index)
{
    int number;
    int i;

    number = 0;
    for (i = 0; ; i++) {
        if (demo_file_table[i].demo_id == index) {
            number = demo_file_table[i].merge_index;
            break;
        }
        if (!demo_file_table[i].demo_id) break;
    }
    return number;
}

/* 0: it has none; among the demos of the table only half demos are without */
// XBOX 0x0010acb0 PC 0x00509810
int DemoGetADXNumber(int index)
{
    int number;
    int i;

    number = 0;
    if (DemoHalfDemo()) {
        for (i = 0; demo_adx_table[i].demo_id; i++) {
            if (demo_adx_table[i].demo_id == index) number = demo_adx_table[i].bgm_id;
        }
    } else {
        for (i = 0; ; i++) {
            if (demo_file_table[i].demo_id == index) {
                number = demo_file_table[i].merge_index + 1;
                break;
            }
            if (!demo_file_table[i].demo_id) break;
        }
    }
    return number;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
