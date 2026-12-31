/* sh4/sys/apps/sf_gauge.c: the numbers behind a gauge. misc_gauge.c has two of them: the bar of Henry's health and the circle that fills while he
   gathers strength for an attack.

   When the value changes, cur_val has the new one at once, and only the difference to the old one shrinks away, within max_cnt frames: slowly at
   first, then faster. The caller draws it as a piece of another color at the end of the bar (sfGaugeGetDiffRate). sfGaugeUpdate moves it on
   by a frame. */
#include "sys_apps.h"
#include "sg_math.h"

/* ORDER: nothing uses this table, and that it belongs to this file is a guess (docs/evidence.md). Every number from 0 to 255 with its 8 bits in
   reverse order. */
static unsigned char bit_reverse[256] = {
    0x00, 0x80, 0x40, 0xc0, 0x20, 0xa0, 0x60, 0xe0, 0x10, 0x90, 0x50, 0xd0, 0x30, 0xb0, 0x70, 0xf0,
    0x08, 0x88, 0x48, 0xc8, 0x28, 0xa8, 0x68, 0xe8, 0x18, 0x98, 0x58, 0xd8, 0x38, 0xb8, 0x78, 0xf8,
    0x04, 0x84, 0x44, 0xc4, 0x24, 0xa4, 0x64, 0xe4, 0x14, 0x94, 0x54, 0xd4, 0x34, 0xb4, 0x74, 0xf4,
    0x0c, 0x8c, 0x4c, 0xcc, 0x2c, 0xac, 0x6c, 0xec, 0x1c, 0x9c, 0x5c, 0xdc, 0x3c, 0xbc, 0x7c, 0xfc,
    0x02, 0x82, 0x42, 0xc2, 0x22, 0xa2, 0x62, 0xe2, 0x12, 0x92, 0x52, 0xd2, 0x32, 0xb2, 0x72, 0xf2,
    0x0a, 0x8a, 0x4a, 0xca, 0x2a, 0xaa, 0x6a, 0xea, 0x1a, 0x9a, 0x5a, 0xda, 0x3a, 0xba, 0x7a, 0xfa,
    0x06, 0x86, 0x46, 0xc6, 0x26, 0xa6, 0x66, 0xe6, 0x16, 0x96, 0x56, 0xd6, 0x36, 0xb6, 0x76, 0xf6,
    0x0e, 0x8e, 0x4e, 0xce, 0x2e, 0xae, 0x6e, 0xee, 0x1e, 0x9e, 0x5e, 0xde, 0x3e, 0xbe, 0x7e, 0xfe,
    0x01, 0x81, 0x41, 0xc1, 0x21, 0xa1, 0x61, 0xe1, 0x11, 0x91, 0x51, 0xd1, 0x31, 0xb1, 0x71, 0xf1,
    0x09, 0x89, 0x49, 0xc9, 0x29, 0xa9, 0x69, 0xe9, 0x19, 0x99, 0x59, 0xd9, 0x39, 0xb9, 0x79, 0xf9,
    0x05, 0x85, 0x45, 0xc5, 0x25, 0xa5, 0x65, 0xe5, 0x15, 0x95, 0x55, 0xd5, 0x35, 0xb5, 0x75, 0xf5,
    0x0d, 0x8d, 0x4d, 0xcd, 0x2d, 0xad, 0x6d, 0xed, 0x1d, 0x9d, 0x5d, 0xdd, 0x3d, 0xbd, 0x7d, 0xfd,
    0x03, 0x83, 0x43, 0xc3, 0x23, 0xa3, 0x63, 0xe3, 0x13, 0x93, 0x53, 0xd3, 0x33, 0xb3, 0x73, 0xf3,
    0x0b, 0x8b, 0x4b, 0xcb, 0x2b, 0xab, 0x6b, 0xeb, 0x1b, 0x9b, 0x5b, 0xdb, 0x3b, 0xbb, 0x7b, 0xfb,
    0x07, 0x87, 0x47, 0xc7, 0x27, 0xa7, 0x67, 0xe7, 0x17, 0x97, 0x57, 0xd7, 0x37, 0xb7, 0x77, 0xf7,
    0x0f, 0x8f, 0x4f, 0xcf, 0x2f, 0xaf, 0x6f, 0xef, 0x1f, 0x9f, 0x5f, 0xdf, 0x3f, 0xbf, 0x7f, 0xff,
};

/* How far the change has come, 0 to 1: the square of the part of the time that is over.
   XBOX: not put into sfGaugeUpdate as on the PC; the linker made it one with get_ratio of misc_itembox.c (0x111130), which has the same code. */
static float get_rate(int cnt, int max_cnt)
{
    float rate;

    if (cnt < 0) return 0.0f;
    if (cnt > max_cnt) return 1.0f;
    rate = itof(cnt) / itof(max_cnt);
    return rate * rate;
}

/* stat is left as it is: the caller has cleared the memory. */
// XBOX 0x0014f440 PC 0x00551a10
void sfGaugeConstruct(sfGauge *gauge, float max_val, float cur_val)
{
    if (!gauge) return;
    gauge->max_val = max_val;
    gauge->cur_val = cur_val;
    gauge->prev_val = cur_val;
    gauge->d_val = 0;
    gauge->max_cnt = 16;
    gauge->cnt = 0;
}

/* The number of frames a change takes; 16 if this is not called. */
// XBOX 0x0014f480 PC 0x00551a40
void sfGaugeSetMaxCnt(sfGauge *gauge, int cnt) { if (gauge) gauge->max_cnt = cnt; }

/* Sets a new value, held between 0 and max_val. A change of less than 1 is ignored, and cur_val stays. If the last change is still being shown, it
   is dropped and the new one begins from where that one was going. */
// XBOX 0x0014f490 PC 0x00551a50
void sfGaugeSetCurVal(sfGauge *gauge, float val)
{
    if (!gauge) return;
    val = sgMathClampF(val, 0.0f, gauge->max_val);
    if (!(sgMathAbsF(gauge->cur_val - val) >= 1.0f)) return;
    gauge->cnt = 0;
    if (val < gauge->cur_val) {
        if (gauge->stat != SF_GAUGE_NORMAL) gauge->prev_val = gauge->cur_val;
        gauge->stat = SF_GAUGE_MINUS;
    } else if (val > gauge->cur_val) {
        if (gauge->stat != SF_GAUGE_NORMAL) gauge->prev_val = gauge->cur_val;
        gauge->stat = SF_GAUGE_PLUS;
    }
    gauge->cur_val = val;
}

// XBOX 0x0014f550 PC 0x00551b00
sfGaugeStat sfGaugeGetStat(sfGauge *gauge) { return gauge ? gauge->stat : SF_GAUGE_NORMAL; }

// XBOX 0x0014f560 PC 0x00551b10
void sfGaugeUpdate(sfGauge *gauge)
{
    float rate;

    if (!gauge) return;
    if (gauge->stat == SF_GAUGE_NORMAL) return;
    rate = 1.0f - get_rate(gauge->cnt, gauge->max_cnt);
    switch (gauge->stat) {
    case SF_GAUGE_MINUS: gauge->d_val = gauge->prev_val - gauge->cur_val; break;
    case SF_GAUGE_PLUS:  gauge->d_val = gauge->cur_val - gauge->prev_val; break;
    }
    gauge->d_val *= rate;
    gauge->cnt++;
    if (gauge->cnt > gauge->max_cnt) {
        gauge->cnt = 0;
        gauge->prev_val = gauge->cur_val;
        gauge->d_val = 0;
        gauge->stat = SF_GAUGE_NORMAL;
    }
}

/* Returns the value from before the change while the change is being shown, else the value itself. */
// XBOX 0x0014f5f0 PC 0x00551ba0
float sfGaugeGetPrevVal(sfGauge *gauge)
{
    if (gauge) return gauge->prev_val;
    return 0.0f;
}

/* Returns what is left of the difference, as a part of max_val. */
// XBOX 0x0014f610 PC 0x00551bc0
float sfGaugeGetDiffRate(sfGauge *gauge)
{
    if (gauge && gauge->max_val > 0.0f) return gauge->d_val / gauge->max_val;
    return 0.0f;
}

/* Returns the value as a part of max_val, 0 to 1. */
// XBOX 0x0014f640 PC 0x00551bf0
float sfGaugeGetCurRate(sfGauge *gauge)
{
    if (gauge && gauge->max_val > 0.0f) return gauge->cur_val / gauge->max_val;
    return 0.0f;
}

// XBOX 0x0014f670 PC 0x00551c20
int sfGaugeIsFull(sfGauge *gauge)
{
    if (gauge && sgMathAbsF(gauge->cur_val - gauge->max_val) < 1.0f) return 1;
    return 0;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
