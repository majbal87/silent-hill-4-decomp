/* Fourteen rows of six numbers that nothing in the program uses. The names are ours. The first row is neutral: probably, for each stage,
   how much the picture is multiplied by and what is added to it. The program has this table several times, each time as a file's own variable;
   in some files it stands behind other variables, so it is included there further down, not at the top.
   Different from the PC in three rows (marked). The Xbox program has the table five times, at 0x269610, 0x2a3760, 0x2a38e0 (step.c), 0x2c10d8
   and 0x2e5298, and the five are equal byte for byte. */
static float stage_picture_adjust[14][6] = {
    { 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f },
    { 1.18f, 0.0f, 0.16f, 0.04f, 0.0f, 0.0f },
    { 1.05f, 0.0f, 0.1f, 0.0f, 0.0f, -0.06f },
    { 1.05f, 0.0f, 0.1f, 0.04f, 0.0f, 0.0f },
    { 1.02f, 0.0f, 0.1f, 0.02f, 0.0f, 0.0f },
    { 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f },             /* Xbox; the PC has 1.02, 0, 0.1, 0.02, 0, -0.04 */
    { 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f },             /* Xbox; the PC has 1.05, 0, 0.1, 0.04, 0, 0 */
    { 1.02f, 0.0f, 0.1f, 0.02f, 0.0f, 0.0f },
    { 1.04f, 0.0f, 0.16f, 0.04f, 0.0f, -0.08f },
    { 1.05f, 0.0f, 0.1f, 0.0f, 0.0f, 0.0f },            /* Xbox; the PC has 1.05, 0, 0.1, -0.16, 0, 0.04 */
    { 1.11f, -0.02f, 0.08f, 0.0f, 0.0f, 0.0f },
    { 1.11f, 0.0f, 0.1f, -0.16f, -0.2f, -0.24f },
    { 1.02f, 0.0f, 0.1f, 0.02f, 0.0f, 0.0f },
    { 1.2f, 0.0f, 0.1f, 0.02f, 0.0f, 0.0f },
};
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
