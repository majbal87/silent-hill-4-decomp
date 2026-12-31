/* pc/save_data.cpp: reads and writes the parts of the save file, for the game's code that on the PS2 talked
   to the memory cards. There is no prototype for this file. */
// FLAGS /GX
/* /GX: the game's functions have the frame that closes the file when an exception comes through. */
#include <string.h>
#include "pc_save.h"
extern "C" {
#include "sys_storage_mc.h"
}
extern "C" {
#include "game_misc.h"
}


// PC 0x004081a0
inline SaveFile::~SaveFile() { close(); }

/* Makes sure there is a file: if there is none that can be read, an empty one is made. That goes for a damaged file
   too: it is replaced, and all games saved in it are lost. */
// PC 0x004081c0
int saveFileMake(void)
{
    SaveFile file;
    SaveFileData data = { 0 };

    if (!file.read(&data)) {
        save_file_found = 0;
        if (!file.write(&data)) return 0;
    }
    return 1;
}

// PC 0x004082a0
int saveFileIsUsed(int no)
{
    SaveFile file;
    SaveFileData data = { 0 };
    if (no >= N_SAVES) return 0;
    if (!file.read(&data)) return 0;
    return data.used[no] != 0;
}

// PC 0x00408380
int saveFileIsAnyUsed(void)
{
    SaveFile file;
    SaveFileData data = { 0 };
    int i;

    if (!file.read(&data)) return 0;
    for (i = 0; i < N_SAVES; i++)
        if (data.used[i]) return 1;
    return 0;
}

// PC 0x00408460
int saveFileReadSystem(void *system, int size)
{
    SaveFile file;
    SaveFileData data = { 0 };

    if (size != sizeof data.system) return 0;
    if (!file.read(&data)) return 0;
    memcpy(system, data.system, sizeof data.system);
    return 1;
}

// PC 0x00408540
int saveFileWriteSystem(void *system, int size)
{
    SaveFile file;
    SaveFileData data = { 0 };

    if (size != sizeof data.system) return 0;
    if (!file.read(&data)) return 0;
    memcpy(data.system, system, sizeof data.system);
    if (!file.write(&data)) return 0;
    return 1;
}

// PC 0x00408640
int saveFileReadGame(int no, void *game, int size)
{
    SaveFile file;
    SaveFileData data = { 0 };

    if (no >= N_SAVES) return 0;
    if (size != sizeof data.game[0]) return 0;
    if (!file.read(&data)) return 0;
    memcpy(game, data.game[no], sizeof data.game[0]);
    return 1;
}

// PC 0x00408730
int saveFileWriteGame(int no, void *game, int size)
{
    SaveFile file;
    SaveFileData data = { 0 };

    if (no >= N_SAVES) return 0;
    if (size != sizeof data.game[0]) return 0;
    if (!file.read(&data)) return 0;
    data.used[no] = 1;
    memcpy(data.game[no], game, sizeof data.game[0]);
    if (!file.write(&data)) return 0;
    return 1;
}

/* Only the mark goes; the saved game itself stays in the file. */
// PC 0x00408840
int saveFileDeleteGame(int no)
{
    SaveFile file;
    SaveFileData data = { 0 };

    if (no >= N_SAVES) return 0;
    if (!file.read(&data)) return 0;
    data.used[no] = 0;
    if (!file.write(&data)) return 0;
    return 1;
}

/* The same for code in C. */
// PC 0x00408920
int saveRead(int kind, int no, void *data, int size)
{
    if (kind == SAVE_KIND_SYSTEM) return saveFileReadSystem(data, size);
    return saveFileReadGame(no, data, size);
}

// PC 0x00408960
int saveWrite(int kind, int no, void *data, int size)
{
    if (kind == SAVE_KIND_SYSTEM) return saveFileWriteSystem(data, size);
    return saveFileWriteGame(no, data, size);
}

// PC 0x004089a0
int saveDelete(int kind, int no) { return saveFileDeleteGame(no); }
// PC 0x004089b0
int saveIsUsed(int no) { return saveFileIsUsed(no); }
// PC 0x004089c0
int saveIsAnyUsed(void) { return saveFileIsAnyUsed(); }
// PC 0x004089d0
int saveMakeFile(void) { return saveFileMake(); }

/* What the memory card code (mc_sys.c, save_main.c) asks besides: left over from the Xbox version, it seems (sys_storage_mc.h). The linker
   merged all of them with equal functions, so that they stood in this file is a guess (docs/stand-ins.md). All names and parameter names
   ours. xbSaveMakeRoom, the sixth, is in pc/ps2_sys.c. */
extern "C" {
int xbSaveOpen(int drive, int no);
int xbSaveCheckDrive(int drive);
int xbSaveVerify(void);
int xbSaveHasDrive(void);
int xbSaveGetBlocks(int drive, int *a, int *b, unsigned int *free);
}
// PC 0x004089d0
int xbSaveOpen(int drive, int no) { return saveFileMake(); }
// PC 0x0044bdd0
int xbSaveCheckDrive(int drive) { return 1; }
// PC 0x0044bdd0
int xbSaveVerify(void) { return 1; }
// PC 0x0044bdd0
int xbSaveHasDrive(void) { return 1; }
// PC 0x0044bdd0
int xbSaveGetBlocks(int drive, int *a, int *b, unsigned int *free) { return 1; }
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
