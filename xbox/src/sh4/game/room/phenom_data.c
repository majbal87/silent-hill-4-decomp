/* sh4/game/room/phenom_data.c: the table of the haunted places of Henry's flat. Nothing reads the names, most of them Japanese
   (Shift-JIS). */
#define NO_PC_FLOATS                    /* XBOX: PhenomNullPos (0x322f88) and phenom_data (0x322f98) stand without sh4.h's three numbers before them */
#include "game_room.h"
#include "sys_storage_files.h"

sgVec4 PhenomNullPos = { 0.0f, 0.0f, 0.0f, 1.0f };

/* what makes it; where; the middle of its curse, where a candle works too; model, texture (read for the windows only); how far the curse reaches;
   scenes; how far the story must be; name */
PhenomData phenom_data[PHENOM_MAX] = {
    { PhenomCrackInit, { 1270.0f, -350.0f, -160.0f, 1.0f }, { 1270.0f, -50.0f, -160.0f, 1.0f },
      0, 0, 400, PHENOM_IN_LIVING_ROOM | PHENOM_IN_BEDROOM, PHENOM_FROM_FOREST,
      "\x95\xc7\x82\xcc\x83q\x83r" },                       /* crack in the wall */
    { PhenomWindowInit, { 900.8844f, -272.15735f, -900.8844f, 1.0f }, { 769.0f, -50.0f, -905.0f, 1.0f },
      PHENOM_FILE(19), PHENOM_FILE(1), 550, PHENOM_IN_LIVING_ROOM, PHENOM_FROM_BEGINNING, "Window" },
    { PhenomWindowInit, { 637.2107f, -285.54214f, -909.52515f, 1.0f }, { 0.0f, -50.0f, 0.0f, 1.0f },
      PHENOM_FILE(20), PHENOM_FILE(2), 500, 0, PHENOM_NEVER, "\x89\x45Window" },                  /* right window: made and moved with the left one */
    { PhenomPictInit, { -150.0f, -300.0f, -290.0f, 1.0f }, { -150.0f, -50.0f, -290.0f, 1.0f }, 0, 0, 350, PHENOM_IN_BEDROOM, PHENOM_AFTER_FOREST,
      "\x8aG" },                                            /* picture */
    { PhenomSofaInit, { 900.0f, -100.0f, -700.0f, 1.0f }, { 900.0f, -50.0f, -700.0f, 1.0f }, 0, 0, 400, PHENOM_IN_LIVING_ROOM, PHENOM_AFTER_FOREST,
      "\x83\x5c\x83t\x83@" },                               /* sofa */
    { PhenomEntInit, { 480.0f, -300.0f, 850.0f, 1.0f }, { 480.0f, -50.0f, 850.0f, 1.0f }, 0, 0, 400, PHENOM_IN_LIVING_ROOM, PHENOM_AFTER_FOREST,
      "\x8a\xc7\x97\x9d\x90l" },                            /* superintendent */
    { PhenomGhostInit, { 1270.0f, -400.0f, -610.0f, 1.0f }, { 1270.0f, -50.0f, -610.0f, 1.0f }, 0, 0, 600,
      PHENOM_IN_LIVING_ROOM | PHENOM_IN_BEDROOM | PHENOM_IN_BATHROOM | PHENOM_IN_STORE_ROOM, PHENOM_AFTER_FOREST,
      "\x83S\x81[\x83X\x83g" },               /* ghost */
    { PhenomPhoneInit, { 550.0f, -130.0f, -350.0f, 1.0f }, { 550.0f, -50.0f, -350.0f, 1.0f }, 0, 0, 300, PHENOM_IN_BEDROOM, PHENOM_FROM_FOREST,
      "\x93\x64\x98\x62" },                                 /* telephone */
    { PhenomDollInit, { 331.62598f, -299.09872f, -252.9558f, 1.0f }, { 331.62598f, -50.0f, -252.9558f, 1.0f },
      PHENOM_FILE(22), PHENOM_FILE(4), 400, PHENOM_IN_LIVING_ROOM, PHENOM_FROM_FOREST, "\x95\xc7\x90l\x8c`" },            /* dolls on the wall */
    { PhenomTvInit, { 450.0f, -200.0f, -440.0f, 1.0f }, { 450.0f, -50.0f, -440.0f, 1.0f }, 0, 0, 400, PHENOM_IN_LIVING_ROOM, PHENOM_FROM_FOREST,
      "\x82\xc4\x82\xea\x82\xd1" },                         /* television */
    { PhenomShadowInit, { 550.0f, -100.0f, 50.0f, 1.0f }, { 550.0f, -50.0f, 50.0f, 1.0f }, 0, 0, 600, PHENOM_IN_BEDROOM, PHENOM_FROM_BEGINNING,
      "\x90l\x89\x65" },                                    /* a person's shadow */
    { PhenomShoeInit, { 1040.0f, -10.0f, 410.0f, 1.0f }, { 1040.0f, -50.0f, 410.0f, 1.0f }, 0, 0, 300, PHENOM_IN_LIVING_ROOM, PHENOM_FROM_BEGINNING,
      "\x8c\x43" },                                         /* shoes */
    { PhenomClockInit, { 342.1472f, -344.0854f, -645.9249f, 1.0f }, { 342.1472f, -50.0f, -645.9249f, 1.0f },
      0, 0, 500, PHENOM_IN_LIVING_ROOM, PHENOM_FROM_BEGINNING,
      "\x8e\x9e\x8cv" },                                    /* clock */
    { PhenomFrigeInit, { 760.0f, -100.0f, 700.0f, 1.0f }, { 760.0f, -50.0f, 700.0f, 1.0f }, 0, 0, 300, PHENOM_IN_LIVING_ROOM, PHENOM_FROM_FOREST,
      "\x93\xf7\x89\xf2in\x97\xe2\x91\xa0\x8c\xc9" },       /* lump of flesh in the refrigerator */
    { PhenomSinkInit, { 997.73914f, -177.29683f, 820.7814f, 1.0f }, { 997.73914f, -50.0f, 820.7814f, 1.0f },
      0, 0, 400, PHENOM_IN_LIVING_ROOM, PHENOM_AFTER_FOREST,
      "\x8e\xd6\x8c\xfb\x8c\x8c" },                         /* blood from the tap */
};
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
