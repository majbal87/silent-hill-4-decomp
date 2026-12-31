/* sh4/sys/storage/sf_file_systemload.c: the files the game loads once, at the start */
#define NO_PC_FLOATS            /* the game has init_files right behind save_main.c's variables, without the three numbers */
#include "sys_storage.h"

int init_files[2] = { FILE_SYSTEM_LOAD, 0 };

// XBOX 0x0016ee90 PC 0x00572b70
void sfFileSystemLoadWarmInit(void)
{
    int *ptr;
    for (ptr = init_files; *ptr; ptr++) sfFileLoad(*ptr);
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
