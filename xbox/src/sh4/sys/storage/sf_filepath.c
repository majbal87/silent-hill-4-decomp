/* sh4/sys/storage/sf_filepath.c: where the files are. The PS2 version chose between the disc and the developers' computer; the Xbox version has
   fixed folders on the disc, drive d:. (The PC version has folders beside the program and looks for the SH4 disc for the films.) */
#include "sys_storage.h"

// XBOX 0x0016eec0 PC 0x00572ba0
char *sfFilePathData(void) { return "d:\\data\\"; }
// XBOX 0x0016eed0 PC 0x00572bb0
char *sfFilePathDemo(void) { return "d:\\demo\\"; }
// XBOX 0x0016eee0 PC 0x00572bc0
char *sfFilePathSoundData(void) { return "d:\\movie\\"; }         /* XBOX: the sound packs lie beside the films (the PC: .\\sound\\) */

/* XBOX: the PC's function looks for the SH4 disc in every drive (338 bytes, GetDriveTypeA and GetVolumeInformationA); nothing of that is in the Xbox
   program. There the film player asks the function at 0x16eee0 for its folder (moviePlay, at 0x1f089), which is the one that the sound code asks
   too. Whether Konami's Xbox source had two functions with the same text, which the linker made one, or only one, cannot be told. */
// XBOX 0x0016eee0 PC 0x00572bd0
char *sfFilePathMovie(void) { return "d:\\movie\\"; }
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
