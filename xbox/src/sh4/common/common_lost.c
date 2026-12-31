/* sh4/common/common_lost.c (file and name ours): the file between sglib's last files and step.c.
   In the Xbox program it has variables: its three numbers of sh4.h stand at 0x2a3750, the last set in front of step.c's (0x2a38b0), and a
   copy of the picture table (stage_picture.h) fills the room between, from 0x2a3760. The functions that stand between sg_sotenv.c's and
   step.c's (0x33c40 to 0x34100: eleven getters of the options, DataPathType, SoftResetDisable, SoftResetEnable and five more, of which the
   last calls the first once and then two others in a loop without end) fit the prototype's sh4/main.c, which by its path belongs here. That
   they are this file's is likely, not proven; they are written, as far as they are, in xbox/src/pc/main.c, where the PC version has its
   main.c. */
#include "sh4.h"
#include "stage_picture.h"             /* 2a3760 */
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
