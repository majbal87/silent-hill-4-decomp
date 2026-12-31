/* Fourteen rows of six numbers that nothing in the program uses. Not in the PS2 prototype; the names are ours. The first row is neutral: probably,
   for each stage, how much the picture is multiplied by and what is added to it. The program has this table four times, each time as a file's own
   variable: in place_mark.c, step.c, game_stage.c and misc_option.c. Two of them have it behind other variables, so it is included there further
   down, not at the top. */
static float stage_picture_adjust[14][6] = {
    { 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f },
    { 1.18f, 0.0f, 0.16f, 0.04f, 0.0f, 0.0f },
    { 1.05f, 0.0f, 0.1f, 0.0f, 0.0f, -0.06f },
    { 1.05f, 0.0f, 0.1f, 0.04f, 0.0f, 0.0f },
    { 1.02f, 0.0f, 0.1f, 0.02f, 0.0f, 0.0f },
    { 1.02f, 0.0f, 0.1f, 0.02f, 0.0f, -0.04f },
    { 1.05f, 0.0f, 0.1f, 0.04f, 0.0f, 0.0f },
    { 1.02f, 0.0f, 0.1f, 0.02f, 0.0f, 0.0f },
    { 1.04f, 0.0f, 0.16f, 0.04f, 0.0f, -0.08f },
    { 1.05f, 0.0f, 0.1f, -0.16f, 0.0f, 0.04f },
    { 1.11f, -0.02f, 0.08f, 0.0f, 0.0f, 0.0f },
    { 1.11f, 0.0f, 0.1f, -0.16f, -0.2f, -0.24f },
    { 1.02f, 0.0f, 0.1f, 0.02f, 0.0f, 0.0f },
    { 1.2f, 0.0f, 0.1f, 0.02f, 0.0f, 0.0f },
};
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
