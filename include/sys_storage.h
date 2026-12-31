/* sh4/sys/storage: loading files. The game asks for a file by its number: sfFileLoad begins to read it, sfFileWait says when it is there, and
   sfFileArcGetAddress gives the address of a file inside an archive (ARC). The names behind the numbers are in sf_filetable.c, the reading itself
   is done by sh4/sys/sound/adx_file.c. Saved games: sys_storage_mc.h.
   Names are the developers' (from the prototype's debug data) unless docs/our-names.tsv lists them. */
#ifndef SYS_STORAGE_H
#define SYS_STORAGE_H
#include "sh4.h"
#include "sys_storage_files.h"                  /* ARC, and FILE_x: a name for each file's number */

/* ---------------------------------------------------------------- sf_filepath.c: the folders */

char *sfFilePathData(void);
char *sfFilePathDemo(void);      /* not in the PS2 prototype */
char *sfFilePathSoundData(void);
char *sfFilePathMovie(void);     /* not in the PS2 prototype */

/* ---------------------------------------------------------------- sf_file_systemload.c */

void sfFileSystemLoadWarmInit(void);

/* ---------------------------------------------------------------- sf_fileread.c, sf_filetable.c. A file's number: 0xf000f000 + its place in
   sf_file_table; bits 16 to 26 can name a part of it, see sfFileArcGetAddress */

typedef struct { char *name; int size; int merge_index; } sfFileTbl;     /* merge_index: its place in sf_als_table; without effect on the PC */
extern sfFileTbl sf_file_table[];
/* the packed files of the PS2's disc, x...sh4. The PC's folder demo\ has them without the x, but no st.sh4 and otr.sh4 */
enum { AFS_XRL, AFS_XSB, AFS_XFR, AFS_XMZ, AFS_XBD, AFS_XIE, AFS_XHS, AFS_XCM, AFS_XST, AFS_XGT, AFS_XLS, AFS_OTR };
typedef struct { short afs_id; short afs_index; } sfAlsTable;
extern sfAlsTable sf_als_table[];                       /* never read on the PC */
void *GetBucketValue(int key);                          /* where the file is in memory, or 0. key: its number */
void sfFileInit(void);
void sfFileLoadSetPath(char *path);
int sfFileWait(int mode);                               /* 1: all files are there. mode 0 waits for them, 1 only asks */
sfFileTbl *sfFileGetTblDataFromID(int id);
int sfFileLoad(int id);                                 /* 0: loaded or being loaded, 1: failed, 2: no memory */
int sfFileLoadToAddr(int id, void *addr);               /* a file that is in memory already and was not moved stays there: nothing comes to addr */
void sfFileDelete(void *from, void *to);                /* these three: what becomes of the memory in which files lie (sf_memorystack.c) */
void sfFileFlush(void *from);
void sfFileMove(void *from, void *to, int move_offset);
int sfFileFree(int id);                                 /* on the PC it only returns its argument */
void *sfFileArcGetAddress(int id);
int sfFileArcCheck(int id);                             /* 1: the archive was not in memory, and its loading has begun */
int sfDebugRead(char *name, void *addr, unsigned int size);

/* ---------------------------------------------------------------- sf_overlay.c: on the PS2 a stage's part of the program was a file. On the PC
   the first two always give 1, the last 0 */

int sfOverlayLoadStart(char *name, void *addr);
int sfOverlayLoadWait(void);
void *sfOverlayGetGroupAddress(unsigned int index);
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
