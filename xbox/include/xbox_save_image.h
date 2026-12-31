/* The picture that the Xbox's own menu shows beside the saved game: the file saveimage.xbx as the game writes it into the folder of the saved game,
   0x1000 bytes. A header of 0x800 bytes (the mark "XPR0", the size of the file, the size of the header, a description of one texture, and filler
   0xad), then the pixels, 64 x 64 (DXT1). The Xbox program holds these bytes twice: at 0x2913b0 (0x281510 in the file default.xbe), in front of
   save_file.cpp's two texts "GAME DATA", and at 0x2923d8 (0x282538 in the file), straight in front of the names of the sound files ("seq0.xwb",
   0x2933d8). So another file, the first of the sound code or one before it, had the picture too; which one is not known. Our source takes
   save_data.cpp for it (see there).

   Only the mark stands here; behind it our table holds zeros. The picture is a part of the game and never source: tools/xbox/pictures.tsv names its two
   places, the judge (tools/xbox/match.py) leaves them out, and the whole file (tools/xbox/link/final.py) takes them from the owner's program.
   - A program made by tools/xbox/link/own.py has the picture, because that tool begins with the owner's file and puts in functions only. If it learns
     to put in tables too, it has to leave out what pictures.tsv names.
   - A game built from this source alone, for another computer, would write a saved game with an empty picture. It has to read the 0x1000 bytes from
     the player's own default.xbe (at 0x281510 there) into save_image before the first saving. The game itself never reads the picture. */
static unsigned char save_image[0x1000] = { 'X', 'P', 'R', '0' };
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
