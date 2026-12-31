/* sh4/sys/sound/sf_sound_sh3.c (name of the file and of everything in it ours; its place, between sf_sound_data.c and sound.c, is the game's):
   four tables that nothing in the program uses and the prototype does not have. The places are those of Silent Hill 3: mall, subway, sewer,
   building, hospital, amusement park, church. So this was probably part of that game's sound code; what the numbers mean is not known, and the
   division into rows is a reading of ours. */
#include "sh4.h"

char sh3_place_files[40][24] = {
    "NULL", "mr/mall_f_1f", "mr/mall_f_2f", "mu/mall_b_1f", "mu/mall_b_2f", "mu/mall_b_3f",
    "tr/subway_s", "tr/subway_p", "tr/subway_train", "us/sewer_u", "us/sewer_l", "bc/build_const",
    "br/build_f_2f", "br/build_f_3f", "br/build_f_5f", "bu/build_b_1f", "bu/build_b_2f", "bu/build_b_4f",
    "bu/build_b_5f", "NULL", "NULL", "NULL", "NULL", "cc/town",
    "NULL", "hp/hospital_f_1f", "hp/hospital_f_2f", "hp/hospital_f_3f", "hp/hospital_f_bf", "hc/hospital_turn",
    "hu/hospital_b_1f", "hu/hospital_b_2f", "hu/hospital_b_3f", "tp/amuse_w", "tp/amuse_e", "tp/amuse_s",
    "NULL", "cu/church_u", "cu/church_l", "NULL",
};
int sh3_place_numbers[40][2] = {
    { 2, 50 }, { 1, 12 }, { 1, 12 }, { 1, 12 }, { 1, 12 }, { 1, 12 }, { 2, 30 }, { 2, 30 }, { 1, 10 }, { 2, 50 },
    { 2, 50 }, { 1, 10 }, { 1, 10 }, { 1, 10 }, { 1, 10 }, { 1, 10 }, { 1, 10 }, { 1, 10 }, { 1, 10 }, { 1, 10 },
    { 1, 10 }, { 1, 10 }, { 1, 10 }, { 1, 10 }, { 1, 10 }, { 1, 10 }, { 1, 10 }, { 1, 10 }, { 1, 10 }, { 1, 50 },
    { 1, 10 }, { 1, 10 }, { 1, 10 }, { 1, 10 }, { 1, 12 }, { 1, 10 }, { 1, 10 }, { 1, 10 }, { 1, 10 }, { 1, 50 },
};
int sh3_place_banks[45][4] = {               /* perhaps places in the table below; 0: none */
    { 0, 0, 0, 0 }, { 4, 1, 0, 0 }, { 4, 2, 1, 0 }, { 4, 1, 0, 0 }, { 4, 2, 9, 0 }, { 4, 1, 0, 0 },
    { 4, 1, 8, 0 }, { 1, 0, 0, 0 }, { 2, 3, 8, 0 }, { 2, 3, 9, 0 }, { 2, 3, 9, 0 }, { 8, 9, 0, 0 },
    { 2, 8, 1, 0 }, { 2, 8, 1, 0 }, { 2, 8, 1, 0 }, { 8, 1, 14, 0 }, { 8, 1, 14, 0 }, { 8, 1, 14, 0 },
    { 8, 1, 14, 0 }, { 0, 0, 0, 0 }, { 16, 0, 0, 0 }, { 0, 0, 0, 0 }, { 0, 0, 0, 0 }, { 9, 1, 0, 0 },
    { 0, 0, 0, 0 }, { 6, 0, 0, 0 }, { 6, 0, 0, 0 }, { 6, 0, 0, 0 }, { 4, 0, 0, 0 }, { 18, 0, 0, 0 },
    { 6, 14, 0, 0 }, { 6, 14, 0, 0 }, { 6, 14, 0, 0 }, { 4, 9, 1, 0 }, { 4, 9, 1, 0 }, { 4, 9, 1, 0 },
    { 0, 0, 0, 0 }, { 5, 8, 0, 0 }, { 9, 10, 0, 0 }, { 19, 0, 0, 0 }, { 15, 0, 0, 0 }, { 20, 0, 0, 0 },
    { 14, 10, 8, 0 }, { 5, 8, 0, 0 }, { 2, 9, 1, 0 },
};
char sh3_bank_names[21][8] = {
    "null", "c_one", "c_ckn", "c_big", "c_aid", "c_ai2", "c_nse", "c_ns2", "c_deb", "c_fly",
    "c_ap2", "c_one", "c_one", "c_one", "c_lie", "c_smb", "c_apb", "c_one", "c_hpb", "c_shb",
    "c_bhr",
};
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
