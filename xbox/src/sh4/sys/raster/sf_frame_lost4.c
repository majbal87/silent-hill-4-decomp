/* sh4/sys/raster/sf_frame_lost4.c (file and name ours; Xbox only): one more set of the three numbers of sh4.h than our files account for.
   Between the gray tables of sf_filter_grayclut.c (they end at 0x325c40) and adx_file.c's variables (0x325cd0) the Xbox program has the numbers
   twelve times. Eleven files of ours stand there (sf_filter_grayscale8.c to sf_frame_lost3.c). The PC program has twelve sets at this place
   too, and there the twelfth is sf_filter_grayclut.c's own, in front of its tables; in the Xbox program those tables begin straight behind
   sf_filter_focus.c's numbers (0x325434, which that file's code reads), so no set stands in front of them. Two readings fit the bytes: a
   twelfth file stood here, which is what this file says; or sf_filter_grayclut.c's numbers stand behind its two tables (then this file is
   not needed and that one would say PC_FLOATS_LATER). Which is true is not known, and where among the twelve this set stands is not either. */
#include "sh4.h"
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
