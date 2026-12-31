/* sh4/game/effect/electric_chair.c: Richard on the electric chair in the building world, demo 37: the sparks at the chair and the smoke of his
   body. The demo (demo_event_bd.c) calls each function when its time has come. The particle files do the work; here are only the places and
   the numbers. SparkSmoke and BodySmoke start effects that go on until the demo ends. */
#include "game_effect.h"
#include "camera_funcs.h"

typedef struct {
    float OrgPos[4];                            /* 00 the smoke rises from a line along z: its middle ... */
    float OrgZWidth;                            /* 10 ... and its length */
    float SmokeWidth;                           /* 14 a puff is about half as wide at first, and grows */
} RichardSmokeOrg;                              /* 0x18 bytes. XBOX: the PC's 0x20 came from aligning the vector, which the Xbox does not do */

static void ElectricChair_BodySmoke(int SmokeAlpahVal);

/* Called once, when the demo begins. Starts 26 effects, 13 at each of two places 56 cm apart; each makes a spark again and again, and the spark
   leaves a little smoke. The sparks do not fly: they appear on a small ring around the place, and Ang says where on the ring (0: at the top).
   At the first place that is one part of the ring, at the second there are two. */
// XBOX 0x00034610 PC 0x0042d1e0
void ElectricChair_SparkSmoke(void)
{
    /* Seconds between two sparks of an effect, times 0.8 to 1.6: 0.2 at the first place, 0.5 at the second. An effect has room for about ten, and the
       smoke of each stays for 3 to 4 seconds, so at the first place it comes to only one in 0.4 seconds. */
    static SparkSmokeWork ssWAry[4] = { { 0.2f }, { 0.5f }, { 0.2f }, { 0.5f } };
    static unsigned char SparkRgba[4] = { 0x46, 0x3e, 0x80, 0xbe };
    static sgVec4 CenterPosAry[2] = { { -495.3f, -147.0f, -14.6f, 1.0f }, { -475.3f, -149.0f, 96.0f, 1.0f } };
    static sgVec4 RadiusVec1 = { 0.0f, METER(-0.05f), 0.0f, 0.0f };
    static sgVec4 RadiusVec2 = { 0.0f, 0.0f, METER(0.038f), 0.0f };
    int No;
    float Ang;

    for (No = 0; No < 26; No++) {
        if (!(No & 1)) Ang = RAD(135.0f) + RAD(130.0f) * (0.5f - sgMathRandF());
        else if ((No >> 2) & 1) Ang = RAD(-145.0f) + RAD(90.0f) * (0.5f - sgMathRandF());
        else Ang = RAD(110.0f) + RAD(90.0f) * (0.5f - sgMathRandF());
        SparkSmokePartircle_Make(&ssWAry[No & 3], CenterPosAry[No & 1], RadiusVec1, RadiusVec2, SparkRgba, Ang, 5.0f, 4.0f, 1);
    }
}

/* A burst of sparks that fly off from one point and are gone within a second. The demo asks for it in two frames running. */
// XBOX 0x000346a0 PC 0x0042d270
void ElectricChair_LineSpark_FromHenry(void)
{
    static unsigned char SparkRgba[4] = { 0x78, 0x3c, 0x0a, 0x96 };
    sgVec4 GenPos = { -485.3f, -142.2f, 90.0f, 1.0f };
    sgVec4 GenSpdVec = { METER(2.0f), METER(-5.0f), 0.0f, 0.0f };
    float SpreadAng = RAD(70.0f);
    float SparkSpdVal = sgVector3Length(GenSpdVec);
    int No;

    for (No = 0; No < 3; No++) LineSparkPartircle_LineSparkMake(GenPos, SparkRgba, GenSpdVec, SpreadAng, SparkSpdVal * 0.00075f, 1);
}

// XBOX 0x000347a0 PC 0x0042d350
void ElectricChair_BodySmoke_Weak(void)
{
    ElectricChair_BodySmoke(18);
}

/* The weak smoke goes on beside this. */
// XBOX 0x000347b0 PC 0x0042d360
void ElectricChair_BodySmoke_Strong(void)
{
    ElectricChair_BodySmoke(25);
    ElectricChair_BodySmoke(25);
}

/* smoke from five places of the body. SmokeAlpahVal: how thick */
// XBOX 0x00034760 PC 0x0042d310
static void ElectricChair_BodySmoke(int SmokeAlpahVal)
{
    static RichardSmokeOrg OrgData[5] = {
        { { -530.0f, -142.0f, 35.0f, 1.0f }, 50.0f, METER(0.15f) },
        { { -450.0f, -202.0f, 45.0f, 1.0f }, 50.0f, 16.0f },
        { { -490.0f, -172.0f, 65.0f, 1.0f }, 50.0f, 20.0f },
        { { -500.0f, -132.0f, 95.0f, 1.0f }, 50.0f, 16.0f },
        { { -470.0f, -192.0f, 12.0f, 1.0f }, 50.0f, 16.0f }
    };
    int No;

    for (No = 0; No < sizeof(OrgData) / sizeof(OrgData[0]); No++) {
        SmokeRising_FromRichard_bd15(OrgData[No].OrgPos, OrgData[No].OrgZWidth, OrgData[No].SmokeWidth, SmokeAlpahVal, 1);
    }
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
