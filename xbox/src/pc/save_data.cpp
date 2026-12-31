/* pc/save_data.cpp: in the PC version, the saved games for the game's C code. In the Xbox tree the functions that the game calls are written in one file
   with the class that does the work (save_file.cpp), so this file has no function here. That is a choice: with the C functions here and
   XboxSave::close() defined in the class declaration the bytes come out the same (see the head of save_file.cpp).

   Not in the Xbox program (the PC source has them, src/pc/save_data.cpp): SaveFile::~SaveFile (PC 0x4081a0), saveFileMake (0x4081c0), saveFileIsUsed
   (0x4082a0), saveFileIsAnyUsed (0x408380), saveFileReadSystem (0x408460), saveFileWriteSystem (0x408540), saveFileReadGame (0x408640),
   saveFileWriteGame (0x408730) and saveFileDeleteGame (0x408840). They read and write the PC's one file save\sh4.sav through SaveFile, and the Xbox
   program has neither that class nor that file name: the functions of save_file.cpp fill the place from 0x15360 to 0x16223, up to the sound code. */

/* What the Xbox program has of this file: a second copy of the saved game's picture (0x2923d8, 0x1000 bytes), between save_file.cpp's two texts
   "GAME DATA" and the sound's file names (sound_pack.cpp, 0x2933d8). Nothing points at it. The picture is a static table of a header, so each
   file that includes the header has its own copy; that the second file is this one and not the first of the sound code is a guess: the PC
   program has this file between save_file.cpp and the sound, and it too is about saved games. */
#include "xbox_save_image.h"
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
