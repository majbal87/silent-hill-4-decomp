/* sh4/sys/storage/sf_filepath.c: where the files are. The PS2 version chose between the disc and the developers' computer; the PC version has
   fixed folders beside the program, and looks for the SH4 disc only for the films. Built with /O2 /GS. */
#include <windows.h>
#include <string.h>
#include "sys_storage.h"
#include "pc_settings.h"        /* movie_path */

// PC 0x00572ba0
char *sfFilePathData(void) { return ".\\data\\"; }
// PC 0x00572bb0
char *sfFilePathDemo(void) { return ".\\demo\\"; }
// PC 0x00572bc0
char *sfFilePathSoundData(void) { return ".\\sound\\"; }

// PC 0x00572bd0
char *sfFilePathMovie(void)
{
    static char path[256];
    char letters[27] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ";
    char root[256];
    char volume[256];
    int first;
    int i;

    if (path[0]) return path;
    if (movie_path[0]) {                                        /* the films were installed too */
        strcpy(path, ".\\movie\\");
        return path;
    }
    first = 0;
    for (i = 0; i < 26; i++) {
        root[0] = letters[i];
        root[1] = ':';
        root[2] = '\\';
        root[3] = 0;
        if (GetDriveTypeA(root) == DRIVE_CDROM) {
            if (first == 0) first = i;
            if (GetVolumeInformationA(root, volume, 255, 0, 0, 0, 0, 0) && !strcmp(volume, "SH4")) break;
        }
    }
    if (i == 26) {                                              /* no such disc: the first CD drive, or A: if there is none */
        root[0] = letters[first];
        root[1] = ':';
        root[2] = '\\';
        root[3] = 0;
    }
    strcat(root, "movie\\");
    strcpy(path, root);
    return path;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
